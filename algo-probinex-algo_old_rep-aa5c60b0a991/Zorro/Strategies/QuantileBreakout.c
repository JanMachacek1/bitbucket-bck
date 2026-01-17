#include <r.h>

#define USE_ASSETS_NUMBER 3
#define USE_ASSETS "BTCUSDT","ETHUSDT","LTCUSDT"

#define LEVERAGE 1
//#define REINVEST

//#define SYMETRIC

bool RCheck()
{
   if(!Rrun()) {
     quit("R session aborted!");
     return false;     
   }
   return true;
}

function run() 
{
	// init settings
	set(PLOTNOW,LOGFILE);
	BarPeriod = 60;
	StartDate = 2017;
	LookBack = 200;
	History = "History\\cryptoData\\*.t6";
	assetList("History\\cryptoData\\AssetsBinance_custom.csv");
	//MaxLong = 1;
	//MaxShort = 1;
	
	int quantilesPeriod = 100;
	
	Capital = slider(1,10000,0,100000,"Capital","");
	var usageCap = slider(2, 30, 0, 100, "% Usage");
	var baseCap = Capital;
	
	#ifdef REINVEST
	baseCap = Capital + ProfitTotal;
	#endif
	
	var invest = usageCap*0.01*baseCap/USE_ASSETS_NUMBER;
	
	// start R
	if(is(INITRUN))
	{
		if(!Rstart()) {
			printf("Error - R won't start!");
			return;
		}
		//Rx("library(TTR)");
		if(!RCheck()) return;
	}
	
	// multi-asset portfolio trading
	while(asset(loop(USE_ASSETS)))
	{
		Leverage = LEVERAGE;
		MarginCost = priceClose()*LotAmount/Leverage;
		Lots = invest/MarginCost;
		
		// count quantiles
		vars price_s = series(price());
		var quantHigh = 0;
		var quantLow = 0;
		Rset("Rin",price_s,quantilesPeriod);
		quantHigh = Rd("quantile(Rin, 0.99)");
		quantLow = Rd("quantile(Rin, 0.01)");
		
		// execution
		#ifdef SYMETRIC
		if(price() > quantHigh)
		{
			exitShort();
			enterLong();
		}
		
		if(price() < quantLow)
		{
			exitLong();
			enterShort();
		}
		
		#else
			
		if(price() > quantHigh)
			enterLong();
		
		if(price() < quantLow)
			exitLong();
		#endif
		
		
		// plotting
		plot("quanHight", quantHigh, 0, RED);
		plot("quantLow", quantLow, 0, BLUE);
	}
}