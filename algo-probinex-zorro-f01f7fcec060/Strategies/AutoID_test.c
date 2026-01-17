// Strategy template ///////////////////////
#include <profile.c>
#include <default.c> // default trading functions
#include <windows.h> // include the Windows API
#include <stdio.h>

function main() 
{
	printf("\nAccount: %s", Account);
	//mkdir(strf("%s%s","C:\\Algo_misc\\",Account));
	_mkdir(strf("%s%s","C:\\Algo_misc\\",Account));
}