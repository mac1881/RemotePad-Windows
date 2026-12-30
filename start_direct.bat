@echo off
setlocal
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
  echo First run install.bat.
  pause
  exit /b 1
)
set "LAN_HOST="
set /p "LAN_HOST=Enter the PC IPv4 address shown by ipconfig: "
if not defined LAN_HOST (
  echo No address entered.
  pause
  exit /b 1
)
".venv\Scripts\python.exe" "Windows\remote_pad.py" --lan-host "%LAN_HOST%" --screen
pause
