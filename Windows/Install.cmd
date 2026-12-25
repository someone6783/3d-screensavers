@echo off
rem Installs the fish screensavers into Windows and opens Screen Saver Settings.
rem Screensavers live in the System32 folder, so Windows asks for permission.
net session >nul 2>&1
if errorlevel 1 (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
set "target=%SystemRoot%\System32"
if exist "%SystemRoot%\Sysnative" set "target=%SystemRoot%\Sysnative"
copy /y "%~dp0*.scr" "%target%\" >nul
if errorlevel 1 (
    echo The screensavers could not be copied into %target%.
    pause
    exit /b 1
)
start "" control desk.cpl,,@screensaver
