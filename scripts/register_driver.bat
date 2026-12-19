@echo off
setlocal
set DLL_PATH=%~dp0..\build\Release\SkellyASIO64.dll
if not exist "%DLL_PATH%" (
    echo ERROR: SkellyASIO64.dll not found at "%DLL_PATH%". Build the project first.
    pause
    exit /b 1
)
echo Registering Skelly Console Virtual ASIO Driver (requires Administrator)...
regsvr32 "%DLL_PATH%"
endlocal
