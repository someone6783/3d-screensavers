@echo off
rem Removes the fish screensavers from Windows.
net session >nul 2>&1
if errorlevel 1 (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
set "target=%SystemRoot%\System32"
if exist "%SystemRoot%\Sysnative" set "target=%SystemRoot%\Sysnative"
for %%f in (FishTank KoiPond Pondside Reef3D OpenOcean KelpForest DeepSea TroutStream Shipwreck MantaReef Mangrove FloodedForest Seamount Cenote GardenEels UnderIce CichlidLake SeagrassMeadow SunkenCity CoralWall Jetty) do (
    if exist "%target%\%%f.scr" del "%target%\%%f.scr"
)
reg delete "HKCU\Software\Fish Screensavers" /f >nul 2>&1
echo The fish screensavers have been removed.
pause
