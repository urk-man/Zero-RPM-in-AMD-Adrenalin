@echo off
if exist "%LOCALAPPDATA%\ZeroRpmOff\zero-rpm-off.exe" (
  "%LOCALAPPDATA%\ZeroRpmOff\zero-rpm-off.exe" --show
) else (
  "%~dp0zero-rpm-off.exe" --show
)
