@echo off
title New platform

echo Init new platform
set /p link=New platform location:
echo.

mklink %link%\ZorroFix.ini %cd%\ZorroFix.ini
mklink %link%\key8e.dta %cd%\key8e.dta

ren %link%\Data Data_old
mklink /D %link%\Data %cd%\Data

ren %link%\History History_old
mklink /D %link%\History %cd%\Lists

ren %link%\Strategy Strategy_old

pause