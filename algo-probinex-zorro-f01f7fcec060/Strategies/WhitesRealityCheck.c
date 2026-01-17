#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

#include "Algo_crypto.c"	// crypto aglo lib

// ---- basic settings -----
#define LEVERAGE 5
#define COMBINATIONS 7
#define PARAMS
//#define TRADE_WEEKENDS
#define SAMPLES 10
#define WRC_ONLY

void _plotHistogram(string Name,var Value,var Step,int Color)
{
  var Bucket = floor(Value/Step);
  plotBar(Name,Bucket,Step*Bucket,1,SUM+BARS+LBL2,Color);
}

typedef struct curve
{
  string Name;
  int Length;
  var *Values;
} curve;

curve Curve[100];
var Daily[3000];

void WRC()
{
	byte *Content = file_content("Log\\WhitesRealityCheck.curves");
	int i,j,N = 0;
	int MaxN = 0;
	var MaxPerf = 0.0;

	while(N<10 && *Content)
	{
		// extract the next curve from the file
		string Name = Content;
		Content += strlen(Name)+1;
		int Size = *((int*)Content);
		int Length = Size/sizeof(var); // number of values
		Content += 4;
		var *Values = Content;
		Content += Size;

		// store and plot the curve		
		Curve[N].Name = Name;
		Curve[N].Length = Length;
		Curve[N].Values = Values;
		var Performance = 1.0/ProfitFactor(Values,Length);
		printf("\n%s: %.2f",Name,Performance);
		_plotHistogram("Profit",Performance,0.005,RED);

		// find the best curve		
		if(MaxPerf < Performance)
		{
			MaxN = N; MaxPerf = Performance;
		}
		N++;
	}
	printf("\n\nBenchmark: %s, %.2f",Curve[MaxN].Name,MaxPerf); 

	plotBar("Benchmark",MaxPerf/0.005,MaxPerf,50,BARS+LBL2,BLUE);	
	printf("\nBootstrap - please wait");
	int Worse = 0, Better = 0;
	for(i=0; i<1000; i++)
	{
	  var MaxBootstrapPerf = 0;
	  for(j=0; j<N; j++)
	  {
			randomize(BOOTSTRAP|DETREND,Daily,Curve[j].Values,Curve[j].Length);
			var Performance = 1.0/ProfitFactor(Daily,Curve[j].Length);
			MaxBootstrapPerf = max(MaxBootstrapPerf,Performance);
	  }
	  if(MaxPerf > MaxBootstrapPerf)
			Better++;
	  else
			Worse++;
	  _plotHistogram("Profit",MaxBootstrapPerf,0.005,RED);
	  progress(100*i/SAMPLES,0);
	}
	printf("\nBenchmark beats %.0f%% of samples!",
	  (var)Better*100./(Better+Worse));
}

#ifdef WRC_ONLY
function main()
{
	WRC();
}
#else
function run()
{
	set(NFA,PLOTNOW,LOGFILE,PARAMETERS,TESTNOW);
	setf(PlotMode, PL_ALL | PL_FINE);
	//Script = "WhitesRealityCheck";
	Curves = "Log\\WhitesRealityCheck.curves";
	#ifdef TRADE_WEEKENDS
		resf(BarMode, BR_WEEKEND);  // trade weekends
	#endif
	StartMarket = EndMarket = 0;		// trade whole day
	BarPeriod = 60;
	LookBack = 1000;
	Detrend = TRADES;   // detrend trade results
	
	//NumTrainCycles = 2;
	
	// Assets init
	if(is(INITRUN))
		for(listed_assets)
			asset(Asset);
	
	// Capital management
	Capital = slider(1,0,0,100000,"Capital","");
	var baseCap = Capital;
	var invest = baseCap/COMBINATIONS;
	
	// cycle through all listed assets
	while(asset(loop(Assets)))
	{
		Spread = Commission = RollLong = RollShort = Slippage = 0;
		// recount MM
		Leverage = LEVERAGE;
		MarginCost = priceClose()*LotAmount/Leverage;
		//Margin = OptimalF*invest;
		Lots = invest/MarginCost;
		
		// algo execution
		algo_microBreakout(true);
	}
	
	/*if(is(EXITRUN))
		WRC();*/
}
#endif