@echo off
setlocal
set CSC=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe

if not exist "%CSC%" (
    echo [ERROR] .NET Framework 4.x compiler not found at %CSC%
    exit /b 1
)

if not exist "release" mkdir release

echo Building PulseSave.exe...
"%CSC%" /nologo /target:winexe /optimize+ /win32icon:src\PulseSave.ico /out:release\PulseSave.exe /reference:System.Windows.Forms.dll /reference:System.Drawing.dll src\AssemblyInfo.cs src\Program.cs src\ModernControls.cs src\CatalogFr.cs src\SaveCrypto.cs src\SaveFile.cs src\MainForm.cs

if errorlevel 1 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo [OK] Build succeeded: release\PulseSave.exe
endlocal
