#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

#define LEVERAGE 5
#define LastNumOpenLong AlgoVar[0]

function algo_secretIndi(int aPeriod)
{
	
	MaxLong = 6;
	MaxShort = 6;
	
	var refHigh = HH(aPeriod, 1);
	var refLow = LL(aPeriod, 1);
	
	//EntryTime = 3;
	
	plot("LastNumOpenLong", LastNumOpenLong, NEW, BLUE);
	
	//if(dow() == 6 or dow() == 7)
		//exitLong();
	if(NumOpenLong == 0 and LastNumOpenLong == 0){
		enterLong(Lots/6, refHigh, refHigh * 0.9, refHigh * 1.005);
		enterLong(Lots/6, refHigh, refHigh * 0.9, refHigh * 1.01);
		enterLong(Lots/6, refHigh, refHigh * 0.9, refHigh * 1.02);
		enterLong(Lots/6, refHigh, refHigh * 0.9, refHigh * 1.03);
		enterLong(Lots/6, refHigh, refHigh * 0.9, refHigh * 1.09);
		enterLong(Lots/6, refHigh, refHigh * 0.9, refHigh * 1.16);
	}

	LastNumOpenLong = NumOpenLong;
	
	plot("refHighs", refHigh, MAIN, BLUE);
	plot("refLows", refLow, MAIN, RED);
	
	plot("NumOpenLong", NumOpenLong, NEW, RED);
	//plot("LastNumOpenLong", LastNumOpenLong, NEW, BLUE);
		
}

function run() 
{
	set(NFA,PLOTNOW,TESTNOW,LOGFILE,NOLOCK,TICKS);
	assetList("C:\\Algo\\Zorro\\Lists\\AssetsBF.csv");
	History = "C:\\Algo_misc\\CryptoHistory\\t6Spot\\*.t6";
	StartMarket = EndMarket = 0;		// trade whole day
	//resf(BarMode, BR_WEEKEND);
	BarPeriod = 240;
	LookBack = 800;
	Capital = 100000;
	setf(PlotMode, PL_FINE | PL_DIFF);
	TradesPerBar = 40;
	Fill = 0;
	Slippage = 0;
	// Global Money Management
	//Capital = slider(1,0,0,1000000,"Capital","");
	var risk = slider(2, 50, 0, 100, "%Risk");
	
	var quantity;
	var initialCapital = Capital;
	var investFixed = (risk * 0.01 * initialCapital) / NumAssetsListed;
	
	// Loop through assets
	for(listed_assets)
	//asset("BTCUSDT");
	{
		asset(Asset);
		Leverage = LEVERAGE;
		MarginCost = priceClose() * LotAmount / Leverage;
		Lots = investFixed / MarginCost;
		
		// Run algo main logic
		algo("SI_def");
		algo_secretIndi(200);
	}
	
	
	// 45m TF
	/*TimeFrame = 3;
	algo("SI45");
	algo_secretIndi();
	TimeFrame = 1;
	*/
	// 4h TF
	/*TimeFrame = 16;
	algo("SI240");
	algo_secretIndi();
	TimeFrame = 1;
	*/
}