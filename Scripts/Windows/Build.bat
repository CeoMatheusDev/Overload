@echo off
setlocal
for %%I in ("%~dp0..\..") do set "ROOT=%%~fI"
set "CONFIG=%~1"
if not defined CONFIG set "CONFIG=Debug"
if /i "%CONFIG%"=="Debug" (set "CONFIG=Debug" & set "LOWER=debug") else if /i "%CONFIG%"=="Release" (set "CONFIG=Release" & set "LOWER=release") else if /i "%CONFIG%"=="Publish" (set "CONFIG=Publish" & set "LOWER=publish") else (echo Use Debug, Release, or Publish. & exit /b 2)
call "%~dp0GenerateProjects.bat" "%CONFIG%"
if errorlevel 1 exit /b 1
meson compile -C "%ROOT%\Build\meson-%LOWER%"
if errorlevel 1 exit /b 1
meson install -C "%ROOT%\Build\meson-%LOWER%" --no-rebuild
if errorlevel 1 exit /b 1
if not exist "%ROOT%\Build\%CONFIG%\Config\layout-v2.ini" copy /y "%ROOT%\Build\%CONFIG%\Config\layout.default.ini" "%ROOT%\Build\%CONFIG%\Config\layout-v2.ini" >nul
if errorlevel 1 exit /b 1
for %%E in (Debug Release Publish) do if exist "%ROOT%\Build\%%E\OvEditor.exe" (
  for %%G in (Debug Release Publish) do if exist "%ROOT%\Build\%%G\Builder\%%G\OvGame.exe" if not "%%E"=="%%G" (
    if not exist "%ROOT%\Build\%%E\Builder\%%G" mkdir "%ROOT%\Build\%%E\Builder\%%G"
    copy /y "%ROOT%\Build\%%G\Builder\%%G\OvGame.exe" "%ROOT%\Build\%%E\Builder\%%G\OvGame.exe" >nul || exit /b 1
  )
)
exit /b 0
