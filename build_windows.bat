@echo off
REM ==========================================================
REM  IRBlend Studio - Windows Build (VST3 fuer Reaper 7)
REM  Voraussetzungen: Visual Studio 2022 (C++ Desktop), CMake, Git
REM ==========================================================
setlocal
cd /d "%~dp0"

cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :err

cmake --build build --config Release --target IRBlendStudio_VST3
if errorlevel 1 goto :err

set "SRC=build\IRBlendStudio_artefacts\Release\VST3\IRBlend Studio.vst3"
set "DST=%CommonProgramFiles%\VST3"
echo.
echo Build fertig: %SRC%
echo.
echo Kopiere nach %DST% (Adminrechte noetig) ...
xcopy /E /I /Y "%SRC%" "%DST%\IRBlend Studio.vst3" >nul 2>&1
if errorlevel 1 (
  echo Kopieren fehlgeschlagen - bitte als Administrator ausfuehren
  echo oder den Ordner "%SRC%" manuell nach "%DST%" kopieren.
) else (
  echo Installiert. In Reaper: Options ^> Preferences ^> Plug-ins ^> VST ^> "Re-scan".
)
pause
exit /b 0

:err
echo.
echo *** Build fehlgeschlagen ***
pause
exit /b 1
