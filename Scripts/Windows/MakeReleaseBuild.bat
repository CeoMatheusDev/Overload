@echo off
setlocal
for %%I in ("%~dp0..\..") do set "ROOT=%%~fI"
for %%C in (Debug Release Publish) do (
  call "%~dp0Build.bat" %%C
  if errorlevel 1 exit /b 1
)
set /p "VERSION=" < "%ROOT%\VERSION.txt"
set "NAME=Overload-%VERSION%-windows_x64"
if not exist "%ROOT%\Releases" mkdir "%ROOT%\Releases"
if exist "%ROOT%\Releases\%NAME%" rmdir /s /q "%ROOT%\Releases\%NAME%"
xcopy "%ROOT%\Build\Publish" "%ROOT%\Releases\%NAME%\" /e /i /q /y >nul
if errorlevel 1 exit /b 1
powershell -NoProfile -Command "Compress-Archive -Path '%ROOT%\Releases\%NAME%' -DestinationPath '%ROOT%\Releases\%NAME%.zip' -Force"
if errorlevel 1 exit /b 1
rmdir /s /q "%ROOT%\Releases\%NAME%"
echo Archive created: Releases\%NAME%.zip
exit /b 0
