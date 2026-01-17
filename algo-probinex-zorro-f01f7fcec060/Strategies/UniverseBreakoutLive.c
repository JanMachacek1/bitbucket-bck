#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>
#include "include\\rw-easy_telegram.h"

#define TELEGRAM_INI_FILE "C:\\Users\\Administrator\\Zorro_live_screening\\Data\\rw-easy_telegram.ini"

#define LINK_BIN_FUT "binance.com/en/futures/"

#define INVEST 1000
#define MAX_ASSETS 150

#define AssetStrength AssetVar[0]
#define AssetStrenRatio AssetVar[1]
#define AssetVolRatio AssetVar[2]

TELEGRAMHANDLE handle;

var strengths[MAX_ASSETS];
int *strenSorted;

int t_init()
{
	if (telegram_initialize(&handle, TELEGRAM_INI_FILE) != 0) // initialize Telegram handle
	{
		printf("\nTelegram bot error while initializing with %s.", TELEGRAM_INI_FILE);
		return -1;
	}
	printf("\nTelegram bot initialized.");
	
	telegram_add_line(&handle, "Telegram watchdog initialized!");
	telegram_send(&handle);
	return 0;
}

function main()
{
	if(Live)
		t_init();
}

function run()
{
	if(!Live)
		return quit("Run in Live mode");
	
	set(NFA,PLOTNOW,LOGFILE,NOLOCK);
	assetList("C:\\Algo\\Zorro\\Lists\\allAssets.csv");
	History = "C:\\Algo_misc\\CryptoHistory\\t6Spot\\*.t6";
	StartMarket = EndMarket = 0;		// trade whole day
	resf(BarMode, BR_WEEKEND);
	BarPeriod = 1;
	LookBack = 80;
	
	setf(PlotMode, PL_FINE | PL_DIFF);
	MonteCarlo = 0;
	Fill = 0;
	
	var strengthPer = 1;
	int Period = 30;
	
	char assets[50];
	bool firstSym = true;
	
	int sigAssetIdx[50];
	int sigNum;
	
	int i;
	for(i=0; i<70; i++)
	//for(listed_assets)
	//asset("BTCUSDT");
	{
		asset(Assets[i]);
		//asset(Asset);
		
		string time;
		string message;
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
		
		bool enterCond = AssetStrenRatio > 10 /*and AssetVolRatio > 10*/ and barBody>0.7*barRange;
		if(enterCond and priceClose()>0.1)
		{
			sigAssetIdx[sigNum] = i;
			sigNum++;
			
			if(!sigNum)
			{
				time = strdate("%Y-%m-%d %H:%M",0);
				message = strf("Momentum signals at %s on symbols:", time);
				telegram_add_line(&handle, message);
			}
			
			message = strf("**%s** link: %s%s", Asset, LINK_BIN_FUT, Asset);
			telegram_add_line(&handle, message);
		}
		
		plot("AssetStrenRatio", AssetStrenRatio, NEW, RED);
		plot("AssetVolRatio", AssetVolRatio, NEW, RED);
	}
	
	if(sigNum)
		telegram_send(&handle);
}







