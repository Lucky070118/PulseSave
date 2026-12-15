@echo off
setlocal
set BASH=C:\devkitPro\msys2\usr\bin\bash.exe

if not exist "%BASH%" (
    echo [ERROR] devkitPro MSYS2 not found at %BASH%
    exit /b 1
)

if not exist "release" mkdir release

echo Building PulseSave.nro (Nintendo Switch Homebrew)...
"%BASH%" -lc "export DEVKITPRO=/opt/devkitpro; export DEVKITA64=/opt/devkitpro/devkitA64; export PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitA64/bin:$PATH; cd '%CD%/switch' && make"

if errorlevel 1 (
    echo [ERROR] Switch build failed!
    exit /b 1
)

copy /Y switch\PulseSave.nro release\PulseSave.nro >nul
echo [OK] Build succeeded: release\PulseSave.nro
endlocal
