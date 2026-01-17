#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

#define INVEST 10000
#define MAX_ASSETS 150

#define AssetStrength AssetVar[0]
#define AssetStrenRatio AssetVar[1]
#define AssetVolRatio AssetVar[2]

var strengths[MAX_ASSETS];
int *strenSorted;

bool assetsFilter(int *aSortedIdx, double *aStren, string aAsset, int aTop, var aTreshold)
{
	int i;
	for(i=0; i<aTop; i++)
	{
		if(aStren[aSortedIdx[i]] > aTreshold)		// check if data is valid and above treshold
			if(!strcmp(Assets[aSortedIdx[i]], aAsset))
				return true;
	}
	return false;
}

int trailStopLong()
{
	if(TradeIsOpen /*and TradeProfit > 0*/)
		//TradeStopLimit = max(TradeStopLimit, LL(3,0));
		TradeStopLimit = max(TradeStopLimit, priceLow(1));
		//TradeStopLimit = max(TradeStopLimit,max(priceLow(1), max(priceLow(2), priceLow(3))));
	return 0;
}


function run()
{
	set(NFA,PLOTNOW,LOGFILE,NOLOCK);
	assetList("C:\\Algo\\Zorro\\Lists\\allAssets.csv");
	History = "C:\\Algo_misc\\CryptoHistory\\t6Spot\\*.t6";
	StartMarket = EndMarket = 0;		// trade whole day
	resf(BarMode, BR_WEEKEND);
	BarPeriod = 1;
	LookBack = 80;
	//MaxLong = 1;
	StartDate = 20210601;
	Capital = 100000;
	setf(PlotMode, PL_FINE | PL_DIFF);
	MonteCarlo = 0;
	Fill = 0;
	TradesPerBar = 50;
	
	//var hhPer = 100;
	//var llPer = 100;
	//var threshold = 0.0; // The strength level
	var strengthPer = 1;
	//int topAssets = 5;
	
	int Period = 30;
	
	//for(listed_assets)
	//asset("ZRXUSDT");
	int i;
	for(i=0; i<60; i++)
	//for(listed_assets)
	{
		asset(Assets[i]);
		//asset(Asset);
		
		vars close_s = series(priceClose());
		vars atr_s = series(ATR(Period));
		vars marketVol_s = series(marketVol());
		vars avgMarVol_s = series(SMA(marketVol_s, Period));
		
		var barBody = priceClose(0) - priceClose(1);
		var barRange = priceHigh(0) - priceLow(0);
		
		AssetStrength = 100*barBody/priceClose();
		
		if(atr_s[1] != 0)
			AssetStrenRatio = barBody/atr_s[1];
		
		if(avgMarVol_s[1] != 0)
			AssetVolRatio = marketVol()/avgMarVol_s[1];
		
		int rocPer = 3;
		var roc = ROC(close_s, rocPer);
		
		//bool enterCond = AssetStrenRatio > 10 and AssetVolRatio > 10 and AssetStrength > 1 and barBody>0.7*barRange and dow() != 6 and dow() != 7;
		bool enterCond = AssetStrenRatio > 8 and barBody<0.9*barRange;
		if(enterCond and NumOpenLong == 0)
		{
			//Stop = LL(rocPer);
			//Stop = ATR(30)*2;
			//LifeTime = 1;
			//TakeProfit = Stop*2;
			
			var mc = priceClose()*LotAmount;
			Lots = INVEST/mc;
			//enterLong(trailStopLong);
			
			
			Stop = barBody*1;//priceHigh()+ATR(30)*1;
			TakeProfit = barBody;
			enterShort();
			
		}
		
		plot("AssetStrenRatio", AssetStrenRatio, NEW, RED);
		plot("AssetVolRatio", AssetVolRatio, NEW, RED);
	}
	
	/*
	strenSorted = sortIdx(strengths, -MAX_ASSETS);
	
	for(listed_assets)
	{
		asset(Asset);
		
		vars sma_s = series(SMA(series(priceClose()), 600));
		plot("sma", sma_s, MAIN, BLUE);
		
		bool filtered = assetsFilter(strenSorted, strengths, Asset, topAssets, threshold);
		
		if(filtered)
		{
			var hh = HH(hhPer, 1);
			if(priceClose() > hh and rising(sma_s))
			{
				var mc = priceClose()*LotAmount;
				Lots = INVEST/mc;
				enterLong();
			}
		}
	}*/
}







