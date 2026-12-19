@echo off
setlocal
echo === Configuring Skelly Console (Windows x64) ===
if "%ASIO_SDK_DIR%"=="" (
    echo [Note] ASIO_SDK_DIR env var not set. Building with WASAPI + Simulated 8x8 Interface + SkellyASIO64.dll.
    echo        To enable hardware ASIO in JUCE, set ASIO_SDK_DIR=C:\SDKs\asiosdk and re-run.
    cmake -B build -G "Visual Studio 17 2022" -A x64
) else (
    echo [Info] Using Steinberg ASIO SDK at %ASIO_SDK_DIR%
    cmake -B build -G "Visual Studio 17 2022" -A x64 -DASIO_SDK_DIR="%ASIO_SDK_DIR%"
)
if errorlevel 1 exit /b 1

echo === Building Release x64 ===
cmake --build build --config Release --parallel
if errorlevel 1 exit /b 1

echo.
echo Build complete:
echo   App:    build\SkellyConsole_artefacts\Release\Skelly Console.exe
echo   Driver: build\Release\SkellyASIO64.dll
endlocal
