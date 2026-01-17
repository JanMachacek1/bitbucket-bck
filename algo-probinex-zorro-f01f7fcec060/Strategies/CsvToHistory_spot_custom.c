////////////////////////////////////////////////
// Convert price history from .csv to .t6
// The Format string determines the CSV format (see examples)
////////////////////////////////////////////////

//#define FIX_ZONE	-1 // add a time zone difference, f.i. for converting CST -> EST

/* T6 Target format:
	DATE	time;	
	float fHigh, fLow;	// f1,f2
	float fOpen, fClose;	// f3,f4	
	float fVal, fVol;		// f5,f6
*/

// HISTDATA line format: "20100103 170000;1.430100;1.430400;1.430100;1.430400;0"
//string Format = "+%Y%m%d %H%M%S;f3;f1;f2;f4";

// YAHOO line format "2015-05-29,43.45,43.59,42.81,42.94,10901500,42.94"
//string Format = "%Y-%m-%d,f3,f1,f2,f4,f6,f5"; // unadjusted

// TRADESTATION line format "06/30/2016,17:00:00,2086.50,2086.50,2086.50,2086.50,319,0"
//string Format = "+%m/%d/%Y,%H:%M:%S,f3,f1,f2,f4,f6,f5";

// STK line format "12/23/2016,2300.00,SPY, 225.63, 225.68, 225.72, 225.62,1148991"
//string Format = "+-%m/%d/%Y,%H%M,,f3,f4,f1,f2,f6";

// CHRIS_ICE line format: Date,Open,High,Low,Settle,Change,Wave,Volume,...
// 2020-04-08,10.34,10.46,10.22,10.37,-0.01,10.32,54520.0,268936.0,4008.0,50.0,500.0
//string Format = "%Y-%m-%d,f3,f1,f2,f4,,,f6";

// MKTS Daily line format: Date,Open,High,Low,Close,Volume
// 02/28/2020,108.4,110,107.475,107.575,44239

//string Format = "+-%m/%d/%Y,f3,f1,f2,f4,f6";

string inputPath = "C:\\Algo_misc\\CryptoHistory\\csvSpot\\";
string outputCsvPath = "C:\\Algo_misc\\CryptoHistoryShared\\csvSpot\\";
string outputPath = "C:\\Algo_misc\\CryptoHistory\\t6Spot\\";
string outputPath2 = "C:\\Algo_misc\\CryptoHistoryShared\\t6Spot\\";

//string Format = "+%t,f3,f4,f1,f2,f6";		// f1..High, f2..Low, f3..Open, f4..Close
string Format = "+%t,f3,f1,f2,f4,f6";		//OHLC // f1..High, f2..Low, f3..Open, f4..Close

int onlyOnce = 0;

function main()
{
	int handle = 1;
	string tmpInputPath = strf("%s",inputPath);
	string fullName = strcat(tmpInputPath, "*.csv");
	string InName = file_next(fullName);
	
	while(InName)
	{
		/*if(strstr(InName, "SANDUSDT"))
			onlyOnce = 1;
		if(onlyOnce == 1)
		{*/
			tmpInputPath = strf("%s",inputPath);
			
			// copy csv files
			file_copy(strf("%s%s", outputCsvPath, InName),strf("%s%s", tmpInputPath, InName));
			
			fullName = strcat(tmpInputPath, InName);
			int Records = dataParse(handle,Format,fullName);
			printf("\n%s: %d lines read",InName, Records);
			
		#ifdef FIX_ZONE
			int i;
			for(i=0; i<Records; i++)
				dataSet(handle,i,0,dataVar(handle,i,0)+FIX_ZONE/24.);
		#endif
			
			string OutName = InName;
			
			// to upper case
			int c = 0;
			while(OutName[c] != '\0')
			{
				if (OutName[c] >= 'a' && OutName[c] <= 'z')
					OutName[c] = OutName[c] - 32;
				c++;
			}
			
			OutName = strx(InName,".CSV",".t6");
			
			string tmpOutputPath = strf("%s",outputPath);
			string tmpOutName = strcat(tmpOutputPath, OutName);
			if(Records) dataSave(handle,tmpOutName);
			
			if(outputPath2 != "")
			{
				string tmpOutputPath2 = strf("%s",outputPath2);
				string tmpOutName2 = strcat(tmpOutputPath2, OutName);
				if(Records) dataSave(handle,tmpOutName2);
			}
		//}
		InName = file_next(0);
		handle++;
	}
	printf("\nDone!");
}