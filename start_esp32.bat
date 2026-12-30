@echo off
setlocal
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
  echo First run install.bat.
  pause
  exit /b 1
)
set "COM_PORT="
set /p "COM_PORT=Enter the ESP32 COM port, for example COM5: "
if not defined COM_PORT (
  echo No COM port entered.
  pause
  exit /b 1
)
".venv\Scripts\python.exe" "Windows\remote_pad.py" "%COM_PORT%" --screen
pause
