// -------------------------------------------
// Main auxiliary library for crypto portfolio
// Ver.: 1.2.3
// -------------------------------------------

#ifndef algo_aux_c
#define algo_aux_c

#include <default.c>
#include <profile.c>
#include <stdio.h>

#define NN 30

typedef struct { 
  char account[40];
  char path[60];
  char script[40];
  int status;
} INSTANCE;

// ========================== Analysis =============================
int vYearStart = 2018;
int vMonthStart = 01;
int vDayStart = 01;
int dateStart;

int vYearEnd;
int vMonthEnd;
int vDayEnd;
bool initRun = true;

function fragmentalAnalysis(int aStepDays)
{
	set(NOFACTORS);
	MonteCarlo = 0;
	
	NumTotalCycles = 4*12*30/aStepDays;
	if(initRun)
	{
		vYearEnd = vYearStart;
		vMonthEnd = vMonthStart+3;
		vDayEnd = vDayStart;
		initRun = false;
	}
	
	if(Init)
	{
		dateStart = vYearStart*10000+vMonthStart*100+vDayStart;
		int dateEnd = vYearEnd*10000+vMonthEnd*100+vDayEnd;
		printf("\nStartDate: %s EndDate: %s", strdate("%Y-%m-%d", dmy(dateStart)), strdate("%Y-%m-%d", dmy(dateEnd)));
		
		vDayStart += aStepDays;
		vDayEnd += aStepDays;
		if(vDayStart >= 31)
		{
			vDayStart = 1;
			vMonthStart++;
		}
		if(vDayEnd >= 31)
		{
			vDayEnd = 1;
			vMonthEnd++;
		}
		if(vMonthStart >= 13)
		{
			vMonthStart = 1;
			vYearStart++;
		}
		if(vMonthEnd >= 13)
		{
			vMonthEnd = 1;
			vYearEnd++;
		}
		
		StartDate = dateStart;
		EndDate = dateEnd;
	}
}

var maxCapitalDD=0;
function countMaxCapitalDD()
{
	maxCapitalDD = max(maxCapitalDD, -(WinTotal-LossTotal));
}

var maxBalance;
var maxBalanceDD;
int barsDD;
var sumDD;

function countStats()
{
	var balance = WinTotal-LossTotal;
	maxBalance = max(maxBalance, balance);
	var balanceDD = maxBalance-balance;
	maxBalanceDD = max(maxBalanceDD, balanceDD);
	
	plot("Balance", balance, MAIN|AXIS2, BLACK);
	if(balanceDD>0)
	{
		plot("BalanceDD", -balanceDD, MAIN|AXIS2, RED);
		barsDD++;
		sumDD += balanceDD;
	}
}

function getStats()
{
	char str[200];
	int AR;
	var avgTrd;
	
	if(Test)
		strcat(str, "\n---------------------------------------------------------");
	strcat(str, strf("\nBDD: %d$ ", (int)round(maxBalanceDD)));
	if(Capital != 0)
	{
		var rounded = roundto(maxBalanceDD*100/Capital, 0.1);
		strcat(str, strf("(%.1f%%%%) ", rounded));
		if(barsDD != 0)
			strcat(str, strf("Avg BDD: %d$ ", (int)round(sumDD/(var)barsDD)));
		if(NumYears != 0)
			AR = (int)((WinTotal-LossTotal)*100*5760/(Capital*(Bar-StartBar)));
	}
	strcat(str, strf("\nAR: %d%%%% ", AR));
	if(NumWinTotal+NumLossTotal != 0)
		avgTrd = (WinTotal-LossTotal)/(NumWinTotal+NumLossTotal);
	strcat(str, strf("Avg trd: %.1f$ ", avgTrd));
	if(Test)
	{
		strcat(str, "\n---------------------------------------------------------");
		print(TO_INFO, "AR %d%% W/L %d/%d", AR, NumWinTotal, NumLossTotal);
	}
	
	print(TO_REPORT, str);
	print(TO_WINDOW, str);
}

vars Equities[NN];
vars Returns[NN];
function correlMatrix()
{
	int N=0;
	for(all_algos)
	{	
		asset(Asset);
		algo(Algo);
		
		if(Algo != "")
		{
			if(is(INITRUN))
				printf("\n%d: %s: %s", N+1, Asset, Algo);
				
			Equities[N] = series(EquityLong+EquityShort);
			Returns[N] = series();
			if((Equities[N])[1] != 0)
				(Returns[N])[0] = ((Equities[N])[0] - (Equities[N])[1]) / (Equities[N])[1];
			else
				(Returns[N])[0] = 0;
			N++;
		}
	}
	
	int period = LookBack;//22*24;
	
	int i,j;
	if(is(EXITRUN))
	{
		var Correlations[NN][NN];
		var Covariances[NN][NN];
		var Means[NN];
		int period = 22*24;
		
		for(i=0; i<N; i++)
		{
			Means[i] = Moment(Returns[i],period,1);
			for(j=0; j<N; j++)
			{
				Correlations[N*i+j] = Correlation(Returns[i],Returns[j],period);
				Covariances[N*i+j] =	Covariance(Returns[i],Returns[j],period);
			}
		}
	   //plotHeatmap("Correlation",Correlations,N,N);
	}
}

function RealityCheckEval()
{
	static var OriginalProfit, Probability;
	if(TotalCycle == 1) {
		OriginalProfit = Balance;
		Probability = 0;
	} else {
	plotHistogram("Random",Balance,10,1,RED);
	if(Balance > OriginalProfit)
		Probability += 100./NumTotalCycles;
	}
	if(TotalCycle == NumTotalCycles) {
		plotHistogram("Original",OriginalProfit,10,45,BLACK);
		printf("\n-------------------------------------------");
		printf("\nP-Value %.1f%%",Probability);
		if(Probability <= 1)
		printf("\nResult is significant");
		else if(Probability <= 5)
		printf("\nResult is possibly significant");
		else
		printf("\nResult is statistically insignificant");
		printf("\n-------------------------------------------");
	}
}

function RealityCheckRun()
{
	if(Test)
	{
		NumTotalCycles = 100;
		if(TotalCycle > 1)
		Detrend = SHUFFLE;
	}
}


// ========================== Recording ============================
int NumComponents = 0;
function saveEquities(string aFileName)
{
	if(!Init && is(LOOKBACK))
		return;
	
	// Count number of components
	if(Init)
		for(all_algos)
			if(Algo != "")
				NumComponents++;
	
	if(!Init)
	{
		dataAppendRow(1, NumComponents+1);
		dataSet(1, -1, 0, wdateBar(Bar));	// to last row first col save time
	}
	
	char filePathHdr[40];
	if(Init)
	{
		//filePathHdr = strf("%s%s%s", "Log\\", aFileName, "_hdr.csv");
		filePathHdr = sprintf(filePathHdr, "%s%s%s", "Log\\", aFileName, "_hdr.csv");
		file_delete(filePathHdr);
		file_write(filePathHdr, strf("%d",NumComponents), 0);
	}
	
	int i=1;
	for(all_algos)
	{
		if(Algo != "")
		{		
			asset(Asset);
			algo(Algo);
			
			plot(Algo, EquityLong+EquityShort, 0, 0);
			DATA* plData = plotData(Algo);
			var* realVal_s = plData->Data;
			
			if(!Init)
				dataSet(1, -1, i, realVal_s[plData->end]);
			
			if(Init)
				file_append(filePathHdr, strf("\n%s,%s",Asset,Algo), 0);
			
			i++;
		}
	}
	
	if(is(EXITRUN))
	{
		string filePath = strf("%s%s%s", "Log\\", aFileName,".crv");
		file_delete(filePath);
		dataSave(1,filePath);
	}
}

function recordOHLC(string aFileName)
{
	if(is(INITRUN))
		file_delete(aFileName);
	T6 candle;
	candle.time = wdate(0)-0.0000001;	// get close time of last bar
	candle.fHigh = priceHigh();
	candle.fLow = priceLow();
	candle.fOpen = priceOpen();
	candle.fClose = priceClose();
	file_appendfront(aFileName, &candle, sizeof(candle));
}


// ====================== Safety functions =========================
int PIN = 0;
void enterPin()
{
  panel(1,4,GREY,30);
  print(TO_PANEL,"Enter PIN");
  panelSet(0,0,"",0,1,2);
  panelMerge(0,0,1,3);
  panelSet(0,3,"Ok",ColorPanel[3],1,4);
  while(!PIN) wait(0);
  panel(0,0,0);
  printf("\nCode: %i",PIN);
}

function increase_global_counter(string aFilename, string aName)
{
  lock();
  int Counter = getvar(aFilename,aName)+1;
  if(Counter == 0)		// zero only for inactive accs
	  Counter = 1;
  putvar(aFilename,aName,Counter);
  unlock();
}

int get_global_counter(string aFilename, string aName)
{
  lock();
  int Counter = getvar(aFilename,aName);
  unlock();
  return Counter;
}

function reset_global_counter(string aFilename, string aName)
{
  lock();
  putvar(aFilename,aName,0);
  unlock();
}

// aReciever f.i.: "<algo@probinex.com>"
function sendMail(string aReciever, string aSubjcet, string aBody)
{
	string From = "<algopbx@gmail.com>";
	string Server = "smtps://smtp.gmail.com:465";
	string User = "algopbx@gmail.com";
	string Password = "9tuVc!MekeBv";
	email(aReciever,From,aSubjcet,aBody,Server,User,Password);
}

// checkTradesMatch - compares phyiscal and virtual positions
function checkTradesMatch()
{
	if(!Live or is(LOOKBACK))
		return;
	
	string prevAsset = Asset;
	int assetIdx;
	for(assetIdx=0; Assets[assetIdx]; assetIdx++)
	{
		var virtualPos = 0;
		string currAsset = Assets[assetIdx];
		var physicPos = brokerCommand(GET_POSITION, currAsset);
		
		for(open_trades)
			if(TradeAsset == currAsset and TradeIsOpen)
			{
				asset(TradeAsset);
				if(TradeIsLong)
					virtualPos += TradeLots*LotAmount;
				else if(TradeIsShort)
					virtualPos -= TradeLots*LotAmount;
			}
		
		if(abs(virtualPos-physicPos) > 0.000001)		// arent same?
			printf("\nWarning! Position does not match on: %s, V: %f, P: %f", currAsset, virtualPos, physicPos);
	}
	asset(prevAsset);
}

// =================== Auto backup functions =======================

string getTextFromIni(string aPathList, string aAccount)
{
	string content = file_content(aPathList);
	if(!content) return NULL;
	
	string path_raw = strtext(content, aAccount, "");
	if(path_raw == "") return NULL;
	
	string path_norm = strx(path_raw, "\\\\", "\\");	// normalize
	//string path = strx(path_norm, "\\", "\\\\");		// double backslash
	//return path;
	return path_norm;
}

function BackupStrategy(string aBackupPath, string aBackupFolder, string aScript, string aAccount)
{
	_mkdir(aBackupFolder);
	string tmpStartPath = strf("%s%s_tmp\\", aBackupPath, aAccount);
	string tmpStrategyTemp = strf("%s%s.c", tmpStartPath, aScript);
	if(file_date(tmpStrategyTemp) == 0)
	{
		printf("\nError! Can't find temporary strategy file for backup");
		return;
	}
	file_copy(aBackupFolder, tmpStrategyTemp);	// move previous saved script
	file_delete(tmpStrategyTemp);
	_rmdir(tmpStartPath);
}

function PreBackupStrategy(string aBackupPath, string aScript, string aAccount)
{
	string tmpBackupFolder = strf("%s%s_tmp\\", aBackupPath, aAccount);	
	_mkdir(tmpBackupFolder);
	string ini = file_content("ZorroFix.ini");
	string strategyFolder = strtext(ini,"StrategyFolder","");
	file_copy(tmpBackupFolder, strf("%s\\%s.c", strategyFolder, aScript));
}

function BackupData(string aAccountPath, string aBackupFolder, string aScript)
{
	_mkdir(aBackupFolder);
	string tmpPathDst = strf("%s%s", aBackupFolder, "Data\\");
	_mkdir(tmpPathDst);
	string tmpPathSrc = strf("%sData\\%s", aAccountPath, aScript);
	file_copy(tmpPathDst, strf("%s.par", tmpPathSrc));
	file_copy(tmpPathDst, strf("%s.trd", tmpPathSrc));
	if(file_date(strf("%s.trd.bak", tmpPathSrc)) != 0)		// check if .trd.bak exists
		file_copy(tmpPathDst, strf("%s.trd.bak", tmpPathSrc));
	if(file_date(strf("%s_pnl.dbl", tmpPathSrc)) != 0)		// check if .dlb exists
		file_copy(tmpPathDst, strf("%s_pnl.dbl", tmpPathSrc));
}

function BackupLog(string aAccountPath, string aBackupFolder, string aScript)
{
	_mkdir(aBackupFolder);
	string tmpPathDst = strf("%s%s", aBackupFolder, "Log\\");
	_mkdir(tmpPathDst);
	string tmpPathSrc = strf("%sLog\\%s", aAccountPath, aScript);
	
	file_copy(tmpPathDst, strf("%s_real.log", tmpPathSrc));
	file_copy(tmpPathDst, strf("%sLog\\trades.csv", aAccountPath));
	
	if(file_date(strf("%s.txt", tmpPathSrc)) != 0)
		file_copy(tmpPathDst, strf("%s.txt", tmpPathSrc));
	if(file_date(strf("%s.png", tmpPathSrc)) != 0)		// check if .png exists
		file_copy(tmpPathDst, strf("%s.png", tmpPathSrc));
}

function BackupRec(string aBackupFolder, string aRecFolder)
{
	_mkdir(aBackupFolder);
	string tmpPathDst = strf("%s%s", aBackupFolder, "t6Rec\\");
	_mkdir(tmpPathDst);
	string tmpFile = file_next(strf("%s%s", aRecFolder, "*.t6"));
	while(tmpFile)
	{
		file_copy(tmpPathDst, strf("%s%s", aRecFolder, tmpFile));
		tmpFile = file_next(0);
	}
}

function BackupProcessFiles(string aAccountPath, string aBackupPath, string aRecPath, string aScript, string aAccount)
{
	string tmpTime = strdate("%Y%m%d_%H-%M-%S", NOW);
	string tmpBackupFolder = strf("%s%s_%s\\", aBackupPath, aAccount, tmpTime);
	
	BackupStrategy(aBackupPath, tmpBackupFolder, aScript, aAccount);
	BackupData(aAccountPath, tmpBackupFolder, aScript);
	BackupLog(aAccountPath, tmpBackupFolder, aScript);
	
	string tmpRecFolder = strf("%s%s\\", aRecPath, aAccount);
	BackupRec(tmpBackupFolder, tmpRecFolder);
}

#endif