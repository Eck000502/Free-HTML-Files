@echo off
REM ============================================================
REM  Build WHAT_Configurator.exe - the WHAT Configurator host as a
REM  single Windows program that needs no Python to run.
REM
REM  Double-click this file ONCE. It uses Python (needed only
REM  for the build) to package bridge_server.py together with
REM  the WHAT_Configurator.html page into dist\WHAT_Configurator.exe.
REM  After that, just run the .exe - Python is not needed again.
REM ============================================================

cd /d "%~dp0"

echo Checking for Python...
python --version >nul 2>&1
if errorlevel 1 (
    echo.
    echo Python was not found on this PC.
    echo Install it from https://www.python.org/downloads/
    echo IMPORTANT: tick "Add python.exe to PATH" during setup,
    echo then run this file again.
    echo.
    pause
    exit /b 1
)

echo Installing the build tools (pyinstaller, pyserial and segno)...
python -m pip install --upgrade pyinstaller pyserial segno
if errorlevel 1 (
    echo.
    echo Something went wrong installing the build tools.
    echo Check the messages above, then run this file again.
    echo.
    pause
    exit /b 1
)

echo Building WHAT_Configurator.exe (this can take a minute)...
python -m PyInstaller --onefile --name WHAT_Configurator --add-data "%~dp0WHAT_Configurator.html;." --distpath dist --workpath build --specpath build bridge_server.py
if errorlevel 1 (
    echo.
    echo The build failed - check the messages above.
    echo.
    pause
    exit /b 1
)

echo.
echo ============================================================
echo  Done! Your program is:
echo.
echo      dist\WHAT_Configurator.exe
echo.
echo  Copy it anywhere you like and double-click it to run.
echo  It takes the same options as the Python version, e.g.
echo      WHAT_Configurator.exe --port COM5
echo  To stop it, close its window.
echo ============================================================
echo.
pause
