@echo off
setlocal
echo ============================================================================
echo  Skelly Console V6.0 — Blender Cycles Hardware Asset Renderer
echo ============================================================================
set "BLENDER_EXE="
for %%P in (
    "C:\Program Files\Blender Foundation\Blender 4.3\blender.exe"
    "C:\Program Files\Blender Foundation\Blender 4.2\blender.exe"
    "C:\Program Files\Blender Foundation\Blender 4.1\blender.exe"
    "C:\Program Files\Blender Foundation\Blender 4.0\blender.exe"
    "C:\Program Files\Blender Foundation\Blender 3.6\blender.exe"
) do (
    if exist %%~P set "BLENDER_EXE=%%~P"
)
if "%BLENDER_EXE%"=="" (
    where blender >nul 2>&1 && set "BLENDER_EXE=blender"
)
if "%BLENDER_EXE%"=="" (
    echo [ERROR] Blender not found. Install Blender 3.6+ or add blender.exe to PATH.
    pause
    exit /b 1
)
echo Using Blender: %BLENDER_EXE%
"%BLENDER_EXE%" --background --python "%~dp0..\tools\blender\generate_skelly_hardware.py"
echo.
echo [OK] Hardware PNG filmstrips generated in assets\hardware\
echo Rebuild SkellyConsole.exe or copy assets\hardware\ next to SkellyConsole.exe.
pause
