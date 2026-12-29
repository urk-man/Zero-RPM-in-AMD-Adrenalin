@echo off
setlocal
set "DEST=%LOCALAPPDATA%\ZeroRpmOff"
if not exist "%DEST%" mkdir "%DEST%"
copy /Y "%~dp0zero-rpm-off.exe" "%DEST%\zero-rpm-off.exe" >nul
if errorlevel 1 (
  echo Could not copy the program to "%DEST%".
  pause
  exit /b 1
)
schtasks /Create /TN "ZeroRpmOff" /TR "\"%DEST%\zero-rpm-off.exe\"" /SC MINUTE /MO 2 /F >nul
if errorlevel 1 (
  echo Could not set up the automatic check.
  pause
  exit /b 1
)
echo Installed. Zero RPM is now checked every 2 minutes while you are signed in.
echo Checking once now...
"%DEST%\zero-rpm-off.exe" --show
endlocal
