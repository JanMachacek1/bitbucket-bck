// ----------------------------------
// Watchdog
// Ver.: 1.1.5
// ----------------------------------

#include <default.c>
#include <windows.h>
#include <profile.c>
#include "include\\rw-easy_telegram.h"
#include "algo_aux.c"

// ============ General settings ============
#define PATH_LIST "C:\\Algo\\Zorro\\PathsList.ini"
#define TELEGRAM_INI_FILE "C:\\Algo\\Zorro\\Strategies\\include\\rw-easy_telegram.ini"
#define ACC_FILENAME "History\\Accounts.csv"
#define CNTR_FILENAME "C:\\Algo\\Zorro\\Data\\Counters.csv"
#define CHECK_INTERVAL 60	// check interval in seconds
#define MAX_ACCOUNTS 10
//#define NO_MAIL

// ============ Backup settings ============
#define SCRIPT "portf_exe_lst"
#define BACKUP_PATH "C:\\Algo_misc\\Backup\\"
#define REC_PATH "C:\\Algo_misc\\CryptoHistory\\t6Rec\\"

TELEGRAMHANDLE handle;
int counterLast[MAX_ACCOUNTS];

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

function SystemCrash(string aScript, string aAccount)
{
	string accountPath = getTextFromIni(PATH_LIST, aAccount);
	if(accountPath)
		BackupProcessFiles(accountPath, BACKUP_PATH, REC_PATH, aScript, aAccount);
	else
		printf("\nError with account path: %s", aAccount);
}

function main()
{
	if(!Test)
		quit("\nRun in Test mode!");
	
	if(file_date(ACC_FILENAME) == 0)
		quit("\nCan't find accounts file!");
	
	#ifndef NO_MAIL
		t_init();
	#endif
	
	lock();
	int records = dataParse(1, "1ssssss", ACC_FILENAME);
	unlock();
	
	if(records == 0)
		quit("\nNo data in accounts file!");
	
	while(wait(CHECK_INTERVAL*1000))
	{
		int i;
		for(i=0; i<records; i++)
		{
			string tmpAccount = dataStr(1, i, 0);
			int tmpGlobalCnt = get_global_counter(CNTR_FILENAME, tmpAccount);
			if(counterLast[i] == tmpGlobalCnt and tmpGlobalCnt != 0)
			{
				string tmpTime = strdate("%Y.%m.%d %H:%M:%S", NOW);
				string body = strf("Account: %s, Server time UTC: %s", tmpAccount, tmpTime);
				#ifndef NO_MAIL
					telegram_add_line(&handle, strf("System down! %s", body));
					telegram_send(&handle);
					sendMail("<algo@probinex.com>", "System down!", body);
				#endif
				printf("\nSystem down! %s", body);
				reset_global_counter(CNTR_FILENAME,tmpAccount);
				tmpGlobalCnt = 0;
				
				SystemCrash(SCRIPT, tmpAccount);		// call crash function
			}
			else if(counterLast[i] == 0 and tmpGlobalCnt != 0)
			{
				string tmpTime = strdate("%Y.%m.%d %H:%M:%S", NOW);
				printf("\n%s: Controll turned on: %s", tmpTime, tmpAccount);
			}
			else if(counterLast[i] != 0 and tmpGlobalCnt == 0)
			{
				string tmpTime = strdate("%Y.%m.%d %H:%M:%S", NOW);
				printf("\n%s: Controll turned off: %s", tmpTime, tmpAccount);
			}
			counterLast[i] = tmpGlobalCnt;
		}
	}
	
	printf("\nWatchdog has stopped!");
}