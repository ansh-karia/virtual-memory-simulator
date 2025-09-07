@echo off
REM Virtual Memory Simulator Automated Benchmarking Script for Windows
REM =================================================================

echo ================================================================================
echo VIRTUAL MEMORY SIMULATOR AUTOMATED BENCHMARKING
echo ================================================================================

REM Check if Python is available
python --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: Python is not installed or not in PATH
    echo Please install Python 3.6+ and try again
    pause
    exit /b 1
)

REM Check if g++ is available
g++ --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: g++ compiler is not installed or not in PATH
    echo Please install MinGW-w64 or similar C++ compiler
    pause
    exit /b 1
)

REM Install required Python packages if needed
echo Installing required Python packages...
pip install pandas matplotlib seaborn numpy >nul 2>&1

REM Run the Python benchmark script
echo.
echo Starting automated benchmarking...
python run_benchmark.py %*

echo.
echo Benchmarking complete!
pause
