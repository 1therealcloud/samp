@echo off
rem recompile one curl file with the vcproj flags and replace it in libcurl.lib: curlobj.cmd x509asn1
call "C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\Tools\vsvars32.bat" >nul
set "TMP=K:\sa-mp\work\cltmp"
set "TEMP=K:\sa-mp\work\cltmp"
set "W=K:\sa-mp\work\worktrees\matching"
cd /d %W%\third-party
cl /nologo /O2 /I "%W%\third-party\curl\include" /I "%W%\third-party\curl\lib" /I "%W%\third-party\zlib" /D "WIN32" /D "NDEBUG" /D "_LIB" /D "BUILDING_LIBCURL" /D "CURL_STATICLIB" /D "USE_WINDOWS_SSPI" /D "USE_SCHANNEL" /D "HTTP_ONLY" /D "HAVE_LIBZ" /D "HAVE_ZLIB_H" /FD /EHsc /MT /Zp8 /Fo%W%\build\intermediate\Release\curl\%1.obj /Fd%W%\build\intermediate\Release\curl\vc70.pdb /W0 /c /Zi /TC curl\lib\%1.c || exit /b 1
set "L=%W%\build\libraries\release\libcurl.lib"
rem drop every old copy first, lib.exe keeps the first definition
for /f "delims=" %%m in ('lib /nologo /list %L% ^| findstr /i /r /c:"[\\/]%1\.obj$" /c:"^%1\.obj$"') do lib /nologo /ignore:4006 /remove:"%%m" /OUT:%L% %L%
lib /nologo /ignore:4006 /OUT:%L% %L% %W%\build\intermediate\Release\curl\%1.obj
