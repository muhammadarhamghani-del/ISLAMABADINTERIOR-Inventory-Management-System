@echo off
title ISLAMABADINTERIOR (I2) - Build and Run
echo ===============================================================
echo   ISLAMABADINTERIOR (I^2) - C++17 / Qt6 Build ^& Run Script
echo ===============================================================
echo.

REM Add MSYS2 UCRT64 to PATH if present
if exist "C:\msys64\ucrt64\bin" set "PATH=C:\msys64\ucrt64\bin;%PATH%"

where cmake >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake not found in PATH!
    echo Please install Qt 6 + CMake or MSYS2 UCRT64 as described in HOW_TO_RUN_THE_PROJECT.pdf
    pause
    exit /b 1
)

set "SCRIPT_DIR=%~dp0"
set "PROJECT_ROOT=%SCRIPT_DIR%.."
set "BUILD_DIR=%PROJECT_ROOT%\build_release"

echo [1/3] Configuring CMake project...
cmake -S "%PROJECT_ROOT%\Source_Code" -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [INFO] Ninja not available, retrying with MinGW Makefiles...
    cmake -S "%PROJECT_ROOT%\Source_Code" -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
    if %ERRORLEVEL% NEQ 0 (
        echo [ERROR] CMake configuration failed. See HOW_TO_RUN_THE_PROJECT.pdf for setup steps.
        pause
        exit /b 1
    )
)

echo [2/3] Building IslamabadInteriorIMS and ds_tests...
cmake --build "%BUILD_DIR%" --parallel
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    pause
    exit /b 1
)

echo [3/3] Launching ISLAMABADINTERIOR Inventory Management System...
if not exist "%BUILD_DIR%\Data" mkdir "%BUILD_DIR%\Data"
if exist "%PROJECT_ROOT%\Data\*.csv" copy /Y "%PROJECT_ROOT%\Data\*.csv" "%BUILD_DIR%\Data\" >nul

start "" "%BUILD_DIR%\IslamabadInteriorIMS.exe"
echo Application started successfully!
pause
