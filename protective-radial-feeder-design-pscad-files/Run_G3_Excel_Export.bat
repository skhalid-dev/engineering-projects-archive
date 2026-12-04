@echo off
setlocal
cd /d "%~dp0"
echo === G3 PSCAD export to Excel - PATH FIX ===
echo Output folder: "%CD%"
echo.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%CD%\Export_G3_Results_Corrected.ps1" -ProjectRoot "%CD%" > "%CD%\G3_Export_Log.txt" 2>&1
set "RET=%ERRORLEVEL%"
type "%CD%\G3_Export_Log.txt"
echo.
if "%RET%"=="0" (echo SUCCESS. Check G3_PSCAD_Automatic_Results.xlsx) else (echo Export error, code %RET%. Review G3_Export_Log.txt)
echo.
pause
