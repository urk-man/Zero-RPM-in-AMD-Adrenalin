@echo off
schtasks /Delete /TN "ZeroRpmOff" /F >nul 2>&1
rmdir /S /Q "%LOCALAPPDATA%\ZeroRpmOff" >nul 2>&1
echo Removed. Zero RPM is no longer changed automatically.
pause
