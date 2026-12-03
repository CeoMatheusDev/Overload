@echo off
setlocal
for %%I in ("%~dp0..\..") do set "ROOT=%%~fI"
set "CONFIG=%~1"
if not defined CONFIG set "CONFIG=Debug"
if /i "%CONFIG%"=="Debug" (set "CONFIG=Debug" & set "LOWER=debug" & set "TYPE=debug" & set "PUBLISH=false") else if /i "%CONFIG%"=="Release" (set "CONFIG=Release" & set "LOWER=release" & set "TYPE=release" & set "PUBLISH=false") else if /i "%CONFIG%"=="Publish" (set "CONFIG=Publish" & set "LOWER=publish" & set "TYPE=release" & set "PUBLISH=true") else (echo Use Debug, Release, or Publish. & exit /b 2)
set "BUILDDIR=%ROOT%\Build\meson-%LOWER%"
if exist "%BUILDDIR%\meson-private\coredata.dat" (
  meson setup --reconfigure "%BUILDDIR%" "%ROOT%" --backend=ninja --prefix "%ROOT%\Build\%CONFIG%" --buildtype %TYPE% -Dpublish=%PUBLISH%
) else (
  meson setup "%BUILDDIR%" "%ROOT%" --backend=ninja --prefix "%ROOT%\Build\%CONFIG%" --buildtype %TYPE% -Dpublish=%PUBLISH%
)
exit /b %errorlevel%
