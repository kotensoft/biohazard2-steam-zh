@echo off
setlocal
"%~dp0python\python.exe" -I -B "%~dp0python\setup.py" install
set "rc=%errorlevel%"
pause
exit /b %rc%
