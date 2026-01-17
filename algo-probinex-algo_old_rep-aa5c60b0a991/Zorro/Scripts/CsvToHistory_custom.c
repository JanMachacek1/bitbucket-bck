////////////////////////////////////////////////
// Convert price history from .csv to .t6
// The Format string determines the CSV format (see examples)
////////////////////////////////////////////////

//#define SPLIT_YEARS	// split into separate years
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


string inputPath = "History\\cryptoData\\csv\\";
string outputPath = "History\\cryptoData\\";
//string Format = "+%t,f3,f4,f1,f2,f6";		// f1..High, f2..Low, f3..Open, f4..Close
string Format = "+%t,f3,f1,f2,f4,f6";		//OHLC // f1..High, f2..Low, f3..Open, f4..Close

function main()
{
	int handle = 1;
	string tmpInputPath = strf("%s",inputPath);
	string fullName = strcat(tmpInputPath, "*.csv");
	string InName = file_next(fullName);
	//printf("\n%s",InName);
	while(InName)
	{
		tmpInputPath = strf("%s",inputPath);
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
		OutName = strcat(tmpOutputPath, OutName);
		
	#ifndef SPLIT_YEARS
		if(Records) dataSave(handle,OutName);
		//printf("\n%s",OutName);		
	#else
		int i, Start = 0, Year, LastYear = 0;
		for(i=0; i<Records; i++) {
			Year = atoi(strdate("%Y",dataVar(handle,i,0)));
			if(!LastYear) LastYear = Year;
			if(i == Records-1) { // end of file
				LastYear = Year; Year = 0;
			}
			if(Year != LastYear) {
				string NewName = strf("%s_%4i.t6",strxc(OutName,'.',0),LastYear);
				printf("\n%s",NewName);		
				dataSave(handle,NewName,Start,i-Start);
				Start = i;
				LastYear = Year;
			}
		}
	#endif
		InName = file_next(0);
		handle++;
	}
}