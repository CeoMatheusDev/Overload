@echo off
python "%~dp0..\..\build-aux\build.py" release %*
exit /b %errorlevel%
