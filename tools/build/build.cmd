@echo off
rem build samp.dll with ninja: build.cmd [--pch] [ninja args...]
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\Tools\vsvars32.bat" >nul
set "PATH=C:\Users\cloud\AppData\Local\Programs\Python\Python315;%PATH%"
set "NINJA=K:\sa-mp\work\ninja\ninja.exe"
set "HERE=%~dp0"
set "SAMP_CVS=C:\sampcvs\main"
rem ttmath asserts put this path into the dll
if not exist "%SAMP_CVS%\ttmath" (mkdir "%SAMP_CVS%" & mklink /J "%SAMP_CVS%\ttmath" "%HERE%..\..\third-party\ttmath\ttmath")
rem the pdb path is written into the dll
set "SAMP_PDB=c:\sampcvs\main\saco\Release\samp.pdb"
if not exist "%SAMP_CVS%\saco\Release" mkdir "%SAMP_CVS%\saco\Release"
set "SAMP_TOOLCHAIN=K:\sa-mp\work\toolchain"
set "INCLUDE=%SAMP_TOOLCHAIN%\inc\atl;%SAMP_TOOLCHAIN%\inc\vc;%SAMP_TOOLCHAIN%\inc\psdk"
set "LIB=%SAMP_TOOLCHAIN%\lib\atl;%SAMP_TOOLCHAIN%\lib\vc;%SAMP_TOOLCHAIN%\lib\psdk"
set "TMP=K:\sa-mp\work\cltmp"
set "TEMP=K:\sa-mp\work\cltmp"
set "GEN="
:args
if "%~1"=="--pch" (set "GEN=%GEN% --pch" & shift & goto args)
if "%~1"=="--z7" (set "GEN=%GEN% --z7" & shift & goto args)
python "%HERE%ninja_gen.py" %GEN% || exit /b 1
"%NINJA%" -C "%HERE%..\..\source" -f ..\build\ninja\build.ninja %1 %2 %3 %4 %5
