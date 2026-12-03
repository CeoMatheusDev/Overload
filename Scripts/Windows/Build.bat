@echo off
setlocal
set "CONFIG=%~1"
if not defined CONFIG set "CONFIG=Debug"
python "%~dp0..\..\build-aux\build.py" build "%CONFIG%"
exit /b %errorlevel%
