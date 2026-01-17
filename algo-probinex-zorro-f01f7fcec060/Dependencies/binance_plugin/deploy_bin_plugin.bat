@echo off
title Deploy binance plugin

echo Deploying binance plugin
@echo off
set platform_1=C:\Users\Administrator\Zorro_live_simplemoney
set platform_2=C:\Users\Administrator\Zorro_live_machy
set platform_3=C:\Users\Administrator\Zorro_live_zury

CALL :CopyFiles %platform_1%
CALL :CopyFiles %platform_2%
CALL :CopyFiles %platform_3%

pause
EXIT /B 0

:CopyFiles
xcopy /Y %cd%\libcrypto-1_1.dll %~1
xcopy /Y %cd%\fmt.dll %~1
xcopy /Y %cd%\libssl-1_1.dll %~1
xcopy /Y %cd%\BinanceFuturesPBX.dll %~1\Plugin
EXIT /B 0

