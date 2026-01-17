#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

#define INVEST 100

typedef struct {
	char newAssetName[15];
	char oldAssetName[15];
	var strength;
} ASSET_STRENGTH;

ASSET_STRENGTH bestAsset;
ASSET_STRENGTH worstAsset;

function run()
{
	set(NFA,PLOTNOW,LOGFILE,NOLOCK);
	assetList("C:\\Algo\\Zorro\\Lists\\allAssets.csv");
	History = "C:\\Algo_misc\\CryptoHistory\\t6Spot\\*.t6";
	StartMarket = EndMarket = 0;		// trade whole day
	resf(BarMode, BR_WEEKEND);
	BarPeriod = 60;
	//Lots = 80;
	
	var threshold = 40.0; // The shock level
	var strengthPer = 1;
	
	for(listed_assets)
	{
		asset(Asset);
		vars Prices = series(priceClose());
		
		var roc = ROC(Prices,strengthPer);
		plot("roc", roc, NEW, RED);
		if(roc > bestAsset.strength)		// find best asset
		{
			strcpy(bestAsset.newAssetName, Asset);
			bestAsset.strength = roc;
		}
		if(roc < worstAsset.strength or worstAsset.strength == 0)		// find worst asset
		{
			strcpy(worstAsset.newAssetName, Asset);
			worstAsset.strength = roc;
		}
	}
	
	// new strongest asset?
	if(bestAsset.oldAssetName and !strstr(bestAsset.newAssetName, bestAsset.oldAssetName))
	{
		asset(bestAsset.oldAssetName);
		exitLong();
		if(bestAsset.strength > threshold)
		{
			asset(bestAsset.newAssetName);
			var mc = priceClose()*LotAmount;
			Lots = INVEST/mc;
			enterLong();
		}
	}
	
	// new weakest asset?
	if(worstAsset.oldAssetName and !strstr(worstAsset.newAssetName, worstAsset.oldAssetName))
	{
		asset(worstAsset.oldAssetName);
		exitShort();
		if(worstAsset.strength < -threshold)
		{
			asset(worstAsset.newAssetName);
			var mc = priceClose()*LotAmount;
			Lots = INVEST/mc;
			enterShort();
		}
	}
	
	strcpy(bestAsset.oldAssetName, bestAsset.newAssetName);
	strcpy(worstAsset.oldAssetName, worstAsset.newAssetName);
	bestAsset.strength = worstAsset.strength = 0;
}












