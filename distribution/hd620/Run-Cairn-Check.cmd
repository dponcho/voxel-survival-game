@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || goto :folder
if not exist "Player\Cairn.exe" goto :folder
if not exist "Player\Cairn.pck" goto :folder
for /f "tokens=1 delims==" %%A in ("%~dp0") do if not "%%A"=="%~dp0" goto :folder
if exist "Cairn-Report.zip" goto :previous
if exist "Reports" goto :previous
mkdir "Reports" || goto :folder

echo Running one Cairn check. Leave the game in front until it closes.
echo The route takes 72 simulated seconds plus loading and cleanup.
"Player\Cairn.exe" -- --full-height-check --workers=1 --directional-preparation "--m1-report-root=%~dp0Reports" >nul
set "result=%ERRORLEVEL%"
> "Reports\exit-code.txt" echo %result%
echo Creating Cairn-Report.zip ...
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; Add-Type -AssemblyName System.IO.Compression.FileSystem; $root=(Get-Location).Path; [IO.Compression.ZipFile]::CreateFromDirectory([IO.Path]::Combine($root,'Reports'),[IO.Path]::Combine($root,'Cairn-Report.zip'))"
if errorlevel 1 goto :zipfailed
if not exist "Cairn-Report.zip" goto :zipfailed
if not "%result%"=="0" echo The run stopped early. Please keep the partial report.
echo Attach Cairn-Report.zip from this folder to the Cairn chat.
echo No files were uploaded.
pause
exit /b %result%

:previous
echo A previous run exists. Its files have been preserved.
echo Attach the existing Cairn-Report.zip or the Reports folder. Do not rerun.
pause
exit /b 2

:folder
echo Extract the entire download to a writable local folder without an equals sign.
pause
exit /b 3

:zipfailed
echo Automatic compression failed. Please zip and attach the Reports folder.
echo The original evidence is still there. Do not rerun.
pause
exit /b 4
