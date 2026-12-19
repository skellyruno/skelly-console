@echo off
setlocal
set DLL_PATH=%~dp0..\build\Release\SkellyASIO64.dll
echo Unregistering Skelly Console Virtual ASIO Driver (requires Administrator)...
regsvr32 /u "%DLL_PATH%"
endlocal
