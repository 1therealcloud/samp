@echo off
cd /d "%~dp0"
set SEED=
set /p SEED=<seed.txt
if not exist build mkdir build

echo CREATING ARCHIVE...
echo.
.\arctool -s %SEED% -c filelist.txt build\samp.saa
if errorlevel 1 goto end
echo.
echo VERIFYING ARCHIVE...
echo.
.\arctool -v filelist.txt build\samp.saa

:end
echo.
pause
