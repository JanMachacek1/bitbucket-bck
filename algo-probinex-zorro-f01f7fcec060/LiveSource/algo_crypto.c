// -----------------------------
// Main library for Crypto algos
// Ver.: 1.4.1
// -----------------------------

// ----- Auxilliary functions --------
bool checkParam(var aParam)
{
	if(aParam == 0)
		return true;
	return false;
}

var MaxStop(var aStop, var aMaxRisk)
{
	var maxStop = aMaxRisk * PIP / (Lots * PIPCost);
	return min(aStop, maxStop);
}

// ========================= Indicators ============================
var Quantile(vars Data, int Period, var Quant)
{
	vars sortedData = rev(Data, Period);
	sortData(sortedData, Period);
	var id = (Period - 1)*Quant;
	var lo = floor(id);
	var hi = ceil(id);
	var qs = sortedData[lo];
	var h = (id - lo);
	return (1.0 - h)*qs + h*sortedData[hi];
}


// =========================== Algos ===============================

// ------------- MeanBreakout --------------
int MB_medianPeriod;
var MB_distMultiplier, MB_SL_multiplier;

function optimize_meanBreakout()
{
	MB_medianPeriod = optimize(50, 10, 80);
	MB_distMultiplier = optimize(1, 0.5, 10);
	MB_SL_multiplier = optimize(5, 2, 12);
}

function algo_meanBreakout(var aLotsMult, bool aOptimize, var aMaxRisk)
{
	// input params --------------------------
	bool Plot = false;
	// ---------------------------------------
	
	if(aOptimize == true)
		optimize_meanBreakout();
	else if(checkParam(MB_medianPeriod) or
			  checkParam(MB_distMultiplier) or
			  checkParam(MB_SL_multiplier)) {quit("MeanBreakout params not trained!");}
	
	MaxShort = MaxLong = 1;
	
	TimeFrame = frameSync(24);
	vars pricesD = series(priceClose());
	TimeFrame = 1;
	
	var atr = ATR(14);
	var dist = atr*MB_distMultiplier;
	var med = Median(pricesD, MB_medianPeriod);
	
	vars prices = series(priceClose());
	Stop = MaxStop(atr*MB_SL_multiplier, aMaxRisk);
	if(crossUnder(prices, med-dist))
	{
		exitLong();
		enterShort(aLotsMult*Lots);
	}
	if(crossOver(prices, med+dist))
	{
		exitShort();
		enterLong(aLotsMult*Lots);
	}
	
	if(Plot)
		plot("med", med, 0, RED);
}

// ----------- CGO contra ------------------
function algo_cgoContra(var aLotsMult, aMaxRisk)
{
	// input params ------------------
	bool Plot = false;
	var CgoPeriod = 200;
	var MaxVolatility = 1.5;
	var SLmult = 3;
	// -------------------------------
	
	MaxLong = MaxShort = 1;
	
	vars prices = series(priceClose());
	var cgo = CGOsc(prices, CgoPeriod);
	vars cgo_s = series(cgo);
	vars cgoLp = series(LowPass(cgo_s, CgoPeriod*0.1));
	var natr = NATR(30);
	
	bool longCond = crossOver(cgo_s, cgoLp);
	bool shortCond = crossUnder(cgo_s, cgoLp);
	
	Stop = MaxStop(ATR(14)*SLmult, aMaxRisk);
	if(natr < MaxVolatility)
	{
		if(longCond)
			enterLong(aLotsMult*Lots);
		if(shortCond)
			enterShort(aLotsMult*Lots);
	}
	
	if(shortCond)
		exitLong();
	if(longCond)
		exitShort();
	
	if(Plot)
	{
		plot("cgo", cgo, NEW, RED);
		plot("cgoLp", cgoLp, 0, BLUE);
		plot("natr", natr, NEW, RED);
	}
}

// ----------- MicroBreakout --------------
function algo_microBreakout(var aLotsMult, var aMaxRisk)
{
	// input params ------------------
	var SLmult = 5;
	var PeriodHP = 180;
	var PeriodLP = 600;
	var VolTreshold = 1.5;
	bool Plot = false;
	// -------------------------------
	
	MaxLong = MaxShort = 1;
	
	vars prices = series(priceClose());
	
	// HP count
	var hp = HighPass(prices, PeriodHP);
	vars hp_s = series(hp);
	vars hpAbs_s = series(abs(hp));
	
	// envelope count
	var envH = LowPass(hpAbs_s, PeriodHP*0.1);
	var envL = -envH;
	vars envH_s = series(envH);
	vars envL_s = series(envL);
	
	// volatility filter
	bool volCond = NATR(30) < VolTreshold;
	
	// LP filter
	var lp = SMA(prices, PeriodLP);
	
	Stop = MaxStop(ATR(30)*SLmult, aMaxRisk);
	if(crossOver(hp_s, envH_s))
	{
		exitShort();
		if(volCond and priceClose() > lp)
			enterLong(aLotsMult*Lots);
	}
	if(crossUnder(hp_s, envL_s))
	{
		exitLong();
		if(volCond and priceClose() < lp)
			enterShort(aLotsMult*Lots);
	}
	
	if(Plot)
	{
		plot("LP", lp, MAIN, BLUE);
		plot("HP", hp, NEW, RED);
		plot("EnvH", envH, 0, BLUE);
		plot("EnvL", envL, 0, BLUE);
	}
}

// ------- Auto reverse -----------
int AR_PeriodSM;

function optimize_autoReverse()
{
	AR_PeriodSM = optimize(200,50,500);
}

function algo_autoReverse(var aLotsMult, bool aOptimize, var aMaxRisk)
{
	// input params ------------------
	var SLmult = 5;
	bool FilterEnable = false;
	bool Plot = false;
	// -------------------------------
	
	if(aOptimize == true)
		optimize_autoReverse();
	else if(checkParam(AR_PeriodSM))
	{quit("AutoReverse params not trained!");}
	
	MaxLong = MaxShort = 1;
	
	vars prices = series(priceClose());
	
	// correlation count
	var spearman = Spearman(prices, AR_PeriodSM);
	vars spearman_s = series(spearman);
	vars spAbs_s = series(abs(spearman));
	var lp_spAbs = SMA(spAbs_s, 10);

	vars envH_s = series(lp_spAbs);
	vars envL_s = series(-lp_spAbs);

	// filter
	vars lpPrice = series(LowPass(prices, 200));
	
	// execution
	Stop = MaxStop(ATR(14)*SLmult, aMaxRisk);
	
	if(crossOver(spearman_s, envH_s))
	{
		if(!FilterEnable || rising(lpPrice))	// filter
			enterLong(aLotsMult*Lots);
	}
	
	if(crossUnder(spearman_s, envL_s))
	{
		if(!FilterEnable || falling(lpPrice))	// filter
			enterShort(aLotsMult*Lots);
	}
	
	if(crossUnder(spearman_s, envH_s))
		exitLong();

	if(crossOver(spearman_s, envL_s))
		exitShort();
	
	if(Plot)
	{
		plot("spearman", spearman,NEW,RED);
		plot("envH", envH_s, 0,BLUE);
		plot("envL", envL_s, 0,BLUE);
	}
}

// ---------- BTFD -----------------
int BD_Period;
function optimize_BTFD()
{
	BD_Period = optimize(4,2,10,1);
}

int tmf_BTFD(var aMaxOpen)
{
	int numOpen=0;
	for(open_trades)
	{
		if(TradeAlgo == "BTFD" and TradeIsOpen)
			numOpen++;
	}
	if(TradeIsPending and numOpen >= aMaxOpen)
		return 1+16;	// cancel pending trade
	return 16;		// Execute the TMF only at trade events
}

function algo_BTFD(var aLotsMult, bool aOptimize, var aMaxRisk)
{
	// input params ------------------
	var MaxOpenPos = 10; 
	var Treshold1 = 20;
	var Treshold2 = 30;
	var Treshold3 = 45;
	var SLmult = 5;
	bool Plot = false;
	// -------------------------------
	
	var prevLots = Lots;
	Lots *= aLotsMult;
	
	if(aOptimize == true)
		optimize_BTFD();
	else if(checkParam(BD_Period)) quit("BTFD params not trained!");
	
	MaxLong = 3;
	
	var highest = HH(BD_Period, 0);
	var lowest = LL(BD_Period, 0);
	vars orderAllow = series();
	orderAllow[0] = orderAllow[1];
	
	var chan1 = highest*100 / (Treshold1+100);
	var chan2 = highest*100 / (Treshold2+100);
	var chan3 = highest*100 / (Treshold3+100);
	
	var rocBot = 100*(priceClose()-lowest)/priceClose();
	bool volatilityFilter = rocBot < 20;
	
	int prevVerbose = Verbose;
	Verbose = 1;
	
	if(priceHigh() >= highest)
	{
		exitLong();
		orderAllow[0] = 1;
	}
	
	if(volatilityFilter and orderAllow[0] == 1)
	{
		Stop = MaxStop(ATR(30)*SLmult, aMaxRisk);
		
		Entry = -chan1;
		if(NumOpenLong == 0)
			enterLong(tmf_BTFD, MaxOpenPos);
		
		Entry = -chan2;
		if(NumOpenLong <= 1)
			enterLong(tmf_BTFD, MaxOpenPos);
		
		Entry = -chan3;
		if(NumOpenLong <= 2)
			enterLong(tmf_BTFD, MaxOpenPos);
		
		Entry = 0;	// reset global entry var
	}
	
	if(priceLow() <= chan3)		// no more orders under lowest channel
		orderAllow[0] = 0;
	
	Verbose = prevVerbose;
	Lots = prevLots;
	
	if(Plot)
	{
		plot("chan1", chan1, 0, BLUE);
		plot("chan2", chan2, 0, ORANGE);
		plot("chan3", chan3, 0, RED);	
		plot("highest", highest, 0, GREEN);
	}
}

// ----------- dayHighBo ---------------
// notes: no optimize needed
function algo_dayHighBo(var aLotsMult, var aMaxRisk)
{
	// ---- input params ----
	var AtrMult = 0.3;
	bool Plot = false;
	// ----------------------
	
	MaxLong = 1;
	
	TimeFrame = frameSync(24);	// daily TF
	vars highD_s = series(priceHigh());
	vars lowD_s = series(priceLow());
	vars atrD_s = series(ATR(5));
	TimeFrame = 1;
	
	if(hour() == 0)
	{
		exitLong();
		Entry = highD_s[0]+AtrMult*atrD_s[0];
		Stop = MaxStop(AtrMult*atrD_s[0], aMaxRisk);
		EntryTime = 24;
		enterLong(aLotsMult*Lots);
	}
	
	if(Plot)
	{
		plot("highD_s", highD_s, MAIN, BLUE);
		plot("highAtr", highD_s[0]+AtrMult*atrD_s[0], MAIN, RED);
	}
}

// ------- quantBreakout -----------
int QB_QuantPeriod;

function optimize_quantBreakout()
{
	QB_QuantPeriod = optimize(50, 20, 200, 20);
}

function algo_quantBreakout(bool aOptimize)
{
	// input params ------------------
	var SLmult = 10;
	bool Plot = false;
	// -------------------------------
	
	if(aOptimize == true)
		optimize_quantBreakout();
	else if(checkParam(QB_QuantPeriod))
	{quit("QuantBreakout params not trained!");}
	
	MaxLong = MaxShort = 1;
	
	vars price_s = series(priceClose());
	
	vars quantHigh_s = series(Quantile(price_s, QB_QuantPeriod, 0.99));
	vars quantLow_s = series(Quantile(price_s, QB_QuantPeriod, 0.01));
	
	Stop = ATR(50)*SLmult;
	if(crossOver(price_s, quantHigh_s))
	{
		exitShort();
		enterLong();
	}
	if(crossUnder(price_s, quantLow_s))
	{
		exitLong();
		enterShort();
	}
	
	if(Plot)
	{
		plot("quantHight", quantHigh_s, MAIN, RED);
		plot("quantLow", quantLow_s, MAIN, BLUE);
	}
}

// ------ test algo ---------------
int T_perLP; 
var T_slMult;

function optimize_test()
{
	T_perLP = optimize(100,10,500,20);
	T_slMult = optimize(5, 2, 10);
}

function algo_test()
{
	vars prices = series(priceClose());
	
	vars lp_s = series(LowPass(prices, T_perLP));
	
	Stop = ATR(14)*T_slMult;
	if(valley(lp_s))
	{
		exitShort();
		enterLong();
	}
	if(peak(lp_s))
	{
		exitLong();
		enterShort();
	}
}

// ---------- TriangleBreakout ------------
function algo_triangleBreakout()
{
	// input params ------------
	static var Tri_Asym[54] = {3,5,7,9,11,13,15,17,19,21,23,25,27,25,23,20,18,16,13,11,8,6,4,5,7,9,12,14,16,18,20,18,16,14,12,9,7,5,3,3,5,7,9,11,13,14,13,11,9,7,5,3,1,0};
	
	var* pattern = Tri_Asym;
	var treshold = 30;
	var atrMultEntry = 1;
	var atrMultPatternSize = 5;
	// --------------------------
	
	MaxLong = MaxShort = 1;
	
	var signal1 = 0;
	vars signal1_s = series(signal1);
	var signal2 = 0;
	vars signal2_s = series(signal2);
	
	vars Price = series(priceClose());
	
	var tmpEntry = 0;
	int tmpEntryTime = 0;
	int tmpLifeTime = 0;
	var tmpStop = 0;
	
	// main cycle
	int i;
	for(i = 20; i <= 200; i += 20)
	//i = optimize(50, 20, 200, 10);
	{
		var maxPrice = MaxVal(Price,i);
		var minPrice = MinVal(Price,i);
		var range =  maxPrice - minPrice;
		var patternDir = frechet(Price, i, range, pattern);
		var patternInv = frechet(Price, i, -range, pattern);
		
		var atr = ATR(i);
		if(range > atrMultPatternSize*atr)
		{
			tmpStop = range/2;
			if(patternDir > treshold)
			{
				tmpEntry = atrMultEntry*atr;
				tmpEntryTime = 10;
				tmpLifeTime = i;
				signal1_s[0] = 1;
			}
			
			if(patternInv > treshold)
			{
				tmpEntry = atrMultEntry*atr;
				tmpEntryTime = 10;
				tmpLifeTime = i;
				signal2_s[0] = 1;
			}
		}
	}
	
	// execution
	Entry = tmpEntry;
	EntryTime = tmpEntryTime;
	LifeTime = tmpLifeTime;
	Stop = tmpStop;
	
	if(NumOpenShort == 0 and NumPendingShort == 0 and signal1_s[0] == 1 and signal1_s[1] == 0)
		enterShort();
	
	if(NumOpenLong == 0 and NumPendingLong == 0 and signal2_s[0] == 1 and signal2_s[1] == 0)
		enterLong();
	
}
