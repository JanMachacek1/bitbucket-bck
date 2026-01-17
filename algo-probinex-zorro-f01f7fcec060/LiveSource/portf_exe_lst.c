// ----------------------------------
// Portfolio1 crypto futures executor
// Ver.: 1.4.1
// ----------------------------------

#define PORTF_VER "1.4.1"

#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

#include "algo_crypto.c"
#include "algo_aux.c"

// ====== paths settings =======
#define BACKUP_PATH "C:\\Algo_misc\\Backup\\"
#define HIST_PATH "C:\\Algo_misc\\CryptoHistory\\"
#define REC_PATH "t6Rec"
#define FUT_PATH "t6Fut"
#define SPOT_PATH "t6Spot"
#define RECORD
#define BACKUP

// ======= basic settings =======
#define TRADE_ALGOS "meanBreakout","microBreakout","autoReverse","cgoContra","BTFD","dayHighBo"
//#define TRADE_ALGOS "cgoContra"
#define ALGOS_NUMBER 6
#define LEVERAGE 5
#define PARAMS
//#define PHANTOM_MODE
//#define TRADE_WEEKENDS

// ====== security settings ======
#define COUNTER_FILENAME "C:\\Algo\\Zorro\\Data\\Counters.csv"
#define ERROR_MAIL

// --- kill switch ----
#define KILL_SWITCH
#define NATR_TRESHOLD 6
#define NTR_TRESHOLD 25

// ===== test only settings ======
//#define OPENEND_END
#define HISTORY_SPOT
//#define HISTORY_RECORD
//#define REINVEST
//#define OOS 20190101
//#define START_DATE 20210901

char recPath[40];

#ifdef ERROR_MAIL
function error(string Message)
{
	if(Live and !is(LOOKBACK))
		sendMail("<algo@probinex.com>", strf("System error! Account: %s", Account), Message);
}
#endif

void click(int row,int col)
{
  PIN = atoi(panelGet(0,0));
}

function main()
{
	printf("\nPortfolio starting; version: %s", PORTF_VER);
	if(Live and !is(COMMAND))
	{
		enterPin();
		int pinRef = ymd(wdate(NOW));
		bool unlockCond = pinRef == PIN and PIN != 0;
		if(unlockCond)
			printf("\nUnlocked!");
		else
			quit("\nBad PIN");
	}
}

function tock()
{
	if(Live)
		increase_global_counter(COUNTER_FILENAME, Account);
}

function run()
{
	TockTime = 30000;		// run the tock every 30s
	set(NFA,PLOTNOW,LOGFILE,NOLOCK,PRELOAD);
	#ifdef OPENEND_END
		set(OPENEND);
	#endif
	setf(PlotMode, PL_FINE | PL_DIFF | PL_ALL);
	if(Live)
		setf(SaveMode,SV_STATS);
	#ifdef PARAMS
		set(PARAMETERS);
	#endif
	#ifdef PHANTOM_MODE
		if(Live)
			setf(TradeMode,TR_PHANTOM);	// phantom trades are not executed on exchange
	#endif
	#ifdef TRADE_WEEKENDS
		resf(BarMode, BR_WEEKEND);  // trade weekends
	#endif
	StartMarket = EndMarket = 0;		// trade whole day
	BarPeriod = 60;
	LookBack = 1000;
	TradesPerBar = 40;
	
	NumTrainCycles = 2;
	//NumSampleCycles = 5;
	
	#ifdef START_DATE
	if(Test)
		StartDate = START_DATE;
	#endif
	
	#ifdef OOS
	if(Train)
		EndDate = OOS;
	#endif
	
	if(Live)
		Verbose = 7;
	
	// Assets init, paths init
	if(is(INITRUN))
	{
		#ifdef BACKUP
		if(Live)
			PreBackupStrategy(BACKUP_PATH, Script, Account);
		#endif
		sprintf(recPath, "%s%s%s%s%s", HIST_PATH, REC_PATH, "\\", Account, "\\");
		
		History = strf("%s%s%s", HIST_PATH, FUT_PATH, "\\*.t6");
		if(!Live)	
		{
		#ifdef HISTORY_SPOT
			History = strf("%s%s%s", HIST_PATH, SPOT_PATH, "\\*.t6");
		#endif

		#ifdef HISTORY_RECORD
			History = strf("%s%s", recPath, "*.t6");
		#endif
		}
		for(listed_assets)
			asset(Asset);
	}
	
	// Capital management
	Capital = slider(1,ifelse(Test, 100000, 0),0,1000000,"Capital","");
	var risk = slider(2, ifelse(Test, 60, 0), 0, 100, "% Usage");
	var baseCap = Capital;
	#ifdef REINVEST
	if(Test)
		baseCap = Capital + ProfitTotal;
	#endif
	var invest = risk*0.01*baseCap/(ALGOS_NUMBER*NumAssetsListed);
	
	bool inOptimize = false;
	
	while(algo(loop(TRADE_ALGOS)))
	{
		var algoEquity = 0;
		asset("BTCUSDT");
		if(Algo == "meanBreakout")
			optimize_meanBreakout();
		else if(Algo == "autoReverse")
			optimize_autoReverse();
		else if(Algo == "BTFD")
			optimize_BTFD();
		
		// cycle through all listed assets
		int assetIdx;
		for(assetIdx=0; Assets[assetIdx]; assetIdx++)
		{
			asset(Assets[assetIdx]);
			
			// kill switch management
			var killSwitch = 1;
			#ifdef KILL_SWITCH
				var natr = NATR(5);
				if(natr > NATR_TRESHOLD)
					killSwitch = 0;
				
				var NTR = 100*TrueRange()/priceClose();
				if(NTR > NTR_TRESHOLD)
					killSwitch = 0;
			#endif
			
			// kill switch exception
			if(Algo == "BTFD")
				killSwitch = 1;
			
			// recount MM
			Leverage = LEVERAGE;
			MarginCost = priceClose()*LotAmount/Leverage;
			Lots = killSwitch*invest/MarginCost;
			
			// algos execution
			if(Algo == "meanBreakout")
				algo_meanBreakout(1, inOptimize, invest);
			else if(Algo == "cgoContra")
				algo_cgoContra(1, invest);
			else if(Algo == "microBreakout")
				algo_microBreakout(1, invest);
			else if(Algo == "autoReverse")
				algo_autoReverse(1, inOptimize, invest);
			else if(Algo == "BTFD")
				algo_BTFD(1, inOptimize, invest);
			else if(Algo == "dayHighBo")
				algo_dayHighBo(2, invest);
			
			algoEquity += EquityLong + EquityShort;
		}	// {end asset loop}
		
		// algo statistics
		plot(Algo, algoEquity, MAIN|AXIS2, color(Itor1*100/NumLoops1, YELLOW, GREEN, RED, BLUE));
	}	// {end algo loop}
	
	if(Test)
		countStats();
	
	#ifdef RECORD
	if(Live)
		for(used_assets)
		{
			asset(Asset);
			_mkdir(recPath);
			recordOHLC(strf("%s%s%s", recPath, Asset, ".t6"));
		}
	#endif
	
	checkTradesMatch();		// compare physical and virtual trades
}

function evaluate()
{
	if(Test)
		getStats();
}

function cleanup()
{
	if(!Live)
		return;
	
	#ifdef BACKUP
		BackupProcessFiles(ZorroFolder, BACKUP_PATH, strf("%s%s\\", HIST_PATH, REC_PATH), Script, Account);
	#endif
	
	// safe watchdog logoff (no warning mail)
	reset_global_counter(COUNTER_FILENAME, Account);
}