@echo off
setlocal
rem %1 Source file
set srcfile="%~1"

rem %2 Target exe
set tgtfile="%~2"

rem Check if SDL is used
if not exist "%~dp2\sdl.dll" goto DoCheck
call :DoCheck %srcfile% %~dp2\SDL.dll
goto :Fin

:DoCheck

rem Check if target EXE uses DirectInput8
set dllname=dinput8.dll
find /I "%dllname%" %tgtfile%>NUL
if "%ERRORLEVEL%" == "0" goto DoCopy

rem Check if target EXE uses DirectInput7 or older
set dllname=dinput.dll
find /I "%dllname%" %tgtfile%>NUL
if "%ERRORLEVEL%" == "0" goto DoCopy

:NoSupported
echo Target EXE does not support dinput or dinput8
goto Fin

:DoCopy
echo Copying "%dllname%" for target %tgtfile%
copy %srcfile% "%~dp2%dllname%"

:Fin
endlocal
goto :eof