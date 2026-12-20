@echo off
setlocal
title Early-Rust Installer

set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
if not exist "%PS%" set "PS=powershell.exe"

"%PS%" -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
set "RC=%ERRORLEVEL%"
echo.
if not "%RC%"=="0" (
  echo Early-Rust installer failed with exit code %RC%.
) else (
  echo Done.
)
if "%~1"=="" pause
exit /b %RC%
