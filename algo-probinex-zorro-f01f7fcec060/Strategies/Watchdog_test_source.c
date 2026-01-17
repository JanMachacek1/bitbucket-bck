#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <profile.c>

#include "algo_aux.c"
#define INTERVAL 10

function main()
{
	printf("\nWatchdog test service running...");
	while(wait(INTERVAL*1000))
	{
		increase_global_counter("C:\\Algo\\Zorro\\Data\\Counters.csv","BinFutMachy");
		increase_global_counter("C:\\Algo\\Zorro\\Data\\Counters.csv","BinFutZury");	
		increase_global_counter("C:\\Algo\\Zorro\\Data\\Counters.csv","BinFutSimpleMoney");
		//printf("\nCounter: %d", get_global_counter("watchdog"));
	}
	printf("\nWatchdog test service exiting...");
	reset_global_counter("C:\\Algo\\Zorro\\Data\\Counters.csv","BinFutMachy");
	reset_global_counter("C:\\Algo\\Zorro\\Data\\Counters.csv","BinFutZury");
	reset_global_counter("C:\\Algo\\Zorro\\Data\\Counters.csv","BinFutSimpleMoney");
}