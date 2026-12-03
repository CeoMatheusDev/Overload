@echo off
setlocal
set "CONFIG=%~1"
if not defined CONFIG set "CONFIG=Debug"
python "%~dp0..\..\build-aux\build.py" setup "%CONFIG%"
exit /b %errorlevel%
