#include <profile.c>

#define NN 10  // max number of assets
#define YEARS 3

function run()
{
	if(!Test)
		quit("\nRun in Test mode!");
	
	BarPeriod = 60;
	//NumYears = 10;
	StartDate = NOW;
	LookBack = (int)(YEARS*252*1440/BarPeriod);	// X years
	
	vars	Returns[NN];
	var	Correlations[NN][NN];
	
	if(is(FIRSTRUN))
		printf("\nCounting correlation matrix");
	
	int N=0;
	for(used_assets)
	{
		asset(Asset);
		if(is(FIRSTRUN))
		{
			printf("\n%d: %s", N+1, Asset);
		}
		Returns[N++] = series(RET(1));
	}
	
	int i,j;
	if(is(EXITRUN))
	{
		for(i=0; i<N; i++)
			for(j=0; j<N; j++)
				Correlations[N*i+j] = Correlation(Returns[i],Returns[j],LookBack);
	   plotHeatmap("Correlation",Correlations,N,N);
		printf("\nDone!");
	}
}