// Binance futures test

function run() 
{
	set(NFA,LOGFILE,NOLOCK);
	StartMarket = EndMarket = 0;		// trade whole day
	BarPeriod = 60;
	LookBack = 0;
	Verbose = 7;
	History = "C:\\Algo_misc\\t6TestDownload\\*.t6";
	
	asset("BTCUSDT");
	
	if(Init)
		assetHistory("BTCUSDT",1);
	//setf(TradeMode, TR_BSTOP);
	/*
	if(is(INITRUN))
		for(listed_assets)
			asset(Asset);*/
	
	
	/*
	if(once(!is(LOOKBACK)))
	{
		brokerCommand(SET_ORDERTYPE, 8);
		//OrderLimit = priceClose()-5;
		StopFactor = -1.5;
		Stop = priceClose()-500;
		Lots = 1;
		enterLong();
	}*/
}