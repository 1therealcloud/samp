@echo off
cd /d "%~dp0"
echo This makes a new seed for the archive keys (seed.txt).
echo.
echo The keys are stored inside samp.saa, so samp.dll and arctool.exe don't have
echo to be rebuilt. Just run build.bat again after this.
echo.
echo The current seed will be copied to .\keybackup, the previous backup is lost.
echo.
echo Press CTRL+C to cancel, or if you want to continue
pause
echo.
copy /y seed.txt keybackup\seed.txt
.\arctool -gk
pause
