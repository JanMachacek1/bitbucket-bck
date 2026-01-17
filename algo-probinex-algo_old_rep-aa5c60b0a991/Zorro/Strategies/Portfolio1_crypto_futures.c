// ----------------------------------
// Portfolio1 crypto futures executor
// ----------------------------------

#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

#include "Algo_crypto.c"	// crypto aglo lib

// ---- basic settings -----
//#define PHANTOM_MODE
#define LEVERAGE 5
#define ALGOS_NUMBER 2
#define ASSETS_NUMBER 4
#define PARAMS
//#define REINVEST
//#define TRADE_WEEKENDS


function run()
{
	set(NFA,PLOTNOW,LOGFILE,NOLOCK);
	#ifdef PARAMS
		set(PARAMETERS);
	#endif
	#ifdef PHANTOM_MODE
		setf(TradeMode,TR_PHANTOM);	// phantom trades are not executed on stock
	#endif
	#ifdef TRADE_WEEKENDS
		resf(BarMode, BR_WEEKEND);  // trade weekends
	#endif
	StartMarket = EndMarket = 0;		// trade whole day
	BarPeriod = 60;
	LookBack = 1000;
	NumTrainCycles = 2;
	
	//NumSampleCycles = 5;
	
	if(Test)
		StartDate = 2015101;
	if(Live)
		StartDate = NOW;
	if(Live)
		Verbose = 7;
	
	if(is(INITRUN))
		for(listed_assets)
			asset(Asset);
	
	//asset("BTCUSDT");
	
	Capital = slider(1,0,0,100000,"Capital","");
	var risk = slider(2, 0, 0, 100, "% Usage");
	
	var baseCap = Capital;
	#ifdef REINVEST
	baseCap = Capital + ProfitTotal;
	#endif
	
	var invest = risk*0.01*baseCap/(ALGOS_NUMBER*ASSETS_NUMBER*0.5);		// have enought capital for half of all combinations
	
	while(asset(loop(Assets)))
	{
		if(!is(LOOKBACK) and Live)
			printf("\n[Script]: Price: %f", priceClose());
		
		Leverage = LEVERAGE;
		MarginCost = priceClose()*LotAmount/Leverage;
		
		Lots = invest/MarginCost;
		
		while(algo(loop("cgoContra", "meanBreakout")))
		{
			// algos here --------------------
			if(Algo == "cgoContra")
				algo_cgoContra();
			else if(Algo == "meanBreakout")
				algo_meanBreakout();
			// -------------------------------
		}
	}
}