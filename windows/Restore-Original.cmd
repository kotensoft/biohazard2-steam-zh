@echo off
setlocal
"%~dp0python\python.exe" -I -B "%~dp0python\setup.py" restore
set "rc=%errorlevel%"
pause
exit /b %rc%
