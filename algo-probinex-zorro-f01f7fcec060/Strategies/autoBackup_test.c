#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API

#include "algo_aux.c"

#define BACKUP_DIR "C:\\Users\\Administrator\\Desktop\\backup_test\\"

function main()
{
	BackupStrategy(BACKUP_DIR, Script);
	BackupData(BACKUP_DIR, Script);
	BackupLog(BACKUP_DIR, Script);
	BackupRec(BACKUP_DIR, "C:\\Algo_misc\\CryptoHistory\\t6Rec\\BinRecTest\\");
}



