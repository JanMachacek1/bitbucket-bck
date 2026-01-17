// Main library for Crypto algos

function algo_meanBreakout()
{
	// input params --------------------------
	int medianPeriod = optimize(50, 10, 80);
	var distMultiplier = optimize(1, 0.5, 10);
	var SL_multiplier = optimize(5, 2, 12);
	bool Plot = false;
	// ---------------------------------------
	
	MaxShort = MaxLong = 1;
	
	TimeFrame = frameSync(24);
	vars pricesD = series(priceClose());
	TimeFrame = 1;
	
	var atr = ATR(14);
	var dist = atr*distMultiplier;
	var med = Median(pricesD, medianPeriod);
	
	vars prices = series(priceClose());
	Stop = atr*SL_multiplier;
	if(crossUnder(prices, med-dist))
	{
		exitLong();
		enterShort();
	}
	if(crossOver(prices, med+dist))
	{
		exitShort();
		enterLong();
	}
	
	if(Plot)
		plot("med", med, 0, RED);
}

function algo_cgoContra()
{
	// input params ------------------
	int CgoPeriod = optimize(500, 200, 700);
	int MmiPeriod = optimize(300, 100, 500);
	var SL_multiplier = optimize(5, 2, 15);
	bool Plot = false;
	// -------------------------------
	
	MaxLong = MaxShort = 1;
	
	vars prices = series(priceClose());
	
	var cgo = CGOsc(prices, CgoPeriod);
	vars cgo_s = series(cgo);
	
	var mmi = MMI(prices, MmiPeriod);
	vars mmi_s = series(mmi);
	var lp_mmi = LowPass(mmi_s, 300);
	vars lp_mmi_s = series(lp_mmi);
	
	bool longCond = valley(cgo_s);
	bool shortCond = peak(cgo_s);
	
	Stop = ATR(14)*SL_multiplier;
	if(falling(lp_mmi_s))
	{
		if(longCond)
			enterLong();
		if(shortCond)
			enterShort();
	}
	
	if(shortCond)
		exitLong();

	if(longCond)
		exitShort();
	
	if(Plot)
		plot("cgo", cgo, NEW, RED);
}