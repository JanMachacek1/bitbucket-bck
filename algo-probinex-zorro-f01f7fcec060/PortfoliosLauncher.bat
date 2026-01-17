TIMEOUT 5
start "" "C:\Users\Administrator\Zorro_watchdog\Zorro.exe" -run Watchdog
TIMEOUT 10
start "" "C:\Users\Administrator\Zorro_live_simplemoney\Zorro.exe" -trade portf_exe_lst -c BinFutSimpleMoney
TIMEOUT 10
start "" "C:\Users\Administrator\Zorro_live_machy\Zorro.exe" -trade portf_exe_lst -c BinFutMachy -w 340
TIMEOUT 10
start "" "C:\Users\Administrator\Zorro_live_zury\Zorro.exe" -trade portf_exe_lst -c BinFutZury -w 340
