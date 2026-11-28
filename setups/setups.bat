@Echo OFF
setlocal DisableDelayedExpansion
set "SDLVERSION=%~1"
2>nul set SDLVERSION | "%SystemRoot%\System32\findstr.exe" /l /x /c:"SDLVERSION=2" /c:"SDLVERSION=3" >nul
if errorlevel 1 (
	echo ERROR: Pass SDL version 2 or 3 to setups.bat.
	exit /b 1
)
set "ISCC=C:\Program Files (x86)\Inno Setup 6\iscc.exe"

echo Generating SDL%SDLVERSION% setups...
if "%SDLVERSION%"=="2" goto :BuildSDL2Installers
if "%SDLVERSION%"=="3" goto :BuildSDL3Installers
exit /b 1

:BuildSDL2Installers
echo Atic Atac setup...
"%ISCC%" "%~dp0AticAtac\AticAtacSDL2.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo Sabrewulf setup...
"%ISCC%" "%~dp0SabreWulf\SabrewulfSDL2.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo 3inarow setup...
"%ISCC%" "%~dp03inarow\3inarowSDL2.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo DragonWindII setup...
"%ISCC%" "%~dp0DragonWindII\DragonWindIISDL2.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo BattleshipII setup...
"%ISCC%" "%~dp0BattleshipII\BattleshipIISDL2.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo PacManII setup...
"%ISCC%" "%~dp0PacManII\PacmanIISDL2.iss"
exit /b %ERRORLEVEL%

:BuildSDL3Installers
echo Atic Atac setup...
"%ISCC%" "%~dp0AticAtac\AticAtacSDL3.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo Sabrewulf setup...
"%ISCC%" "%~dp0SabreWulf\SabrewulfSDL3.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo 3inarow setup...
"%ISCC%" "%~dp03inarow\3inarowSDL3.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo DragonWindII setup...
"%ISCC%" "%~dp0DragonWindII\DragonWindIISDL3.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo BattleshipII setup...
"%ISCC%" "%~dp0BattleshipII\BattleshipIISDL3.iss"
if not "%ERRORLEVEL%"=="0" exit /b %ERRORLEVEL%
echo PacManII setup...
"%ISCC%" "%~dp0PacManII\PacmanIISDL3.iss"
exit /b %ERRORLEVEL%
