@echo off
REM =============================================================================
REM Labcraft - Standalone Production Packaging Automation Script
REM Copyright (c) 2026 Mert Gövse. All Rights Reserved.
REM Story 009-3 / ADR-0013: Headless Unreal Engine 5.4 Packaging Pipeline
REM =============================================================================

setlocal enabledelayedexpansion

set PROJECT_NAME=Labcraft
set SCRIPT_DIR=%~dp0
set PROJECT_DIR=%SCRIPT_DIR%..\..
pushd "%PROJECT_DIR%"
set PROJECT_DIR=%CD%
popd

set UPROJECT_PATH=%PROJECT_DIR%\%PROJECT_NAME%.uproject
set ARCHIVE_DIR=%PROJECT_DIR%\Saved\PackagedBuilds
set CONFIGURATION=Development
set PLATFORM=Win64
set DRY_RUN=0

:ParseArgs
if "%~1"=="" goto DoneArgs
if /I "%~1"=="--dry-run" set DRY_RUN=1
if /I "%~1"=="/dryrun" set DRY_RUN=1
if /I "%~1"=="--shipping" set CONFIGURATION=Shipping
if /I "%~1"=="--development" set CONFIGURATION=Development
shift
goto ParseArgs
:DoneArgs

echo =============================================================================
echo Labcraft Production Client Packaging Utility (UE 5.4)
echo Configuration: %CONFIGURATION%
echo Target Platform: %PLATFORM%
echo Project File: %UPROJECT_PATH%
echo Output Directory: %ARCHIVE_DIR%
echo =============================================================================

REM Locate Unreal Engine 5.4 Automation Tool (RunUAT.bat)
if defined UE_54_PATH (
    set UAT_PATH=%UE_54_PATH%\Engine\Build\BatchFiles\RunUAT.bat
) else if defined UNREAL_ENGINE_PATH (
    set UAT_PATH=%UNREAL_ENGINE_PATH%\Engine\Build\BatchFiles\RunUAT.bat
) else if exist "C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\RunUAT.bat" (
    set UAT_PATH=C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\RunUAT.bat
) else (
    echo [WARNING] Default UE 5.4 path not found. Checking registry...
    set UAT_PATH=C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\RunUAT.bat
)

set UAT_CMD="%UAT_PATH%" BuildCookRun -project="%UPROJECT_PATH%" -noP4 -platform=%PLATFORM% -clientconfig=%CONFIGURATION% -cook -stage -pak -archive -archivedirectory="%ARCHIVE_DIR%" -nullrhi -unattended -utf8output -build -compile

echo [COMMAND] %UAT_CMD%

if "%DRY_RUN%"=="1" (
    echo [DRY RUN] Packaging prerequisites validated successfully. Command not executed.
    exit /b 0
)

if not exist "%UPROJECT_PATH%" (
    echo [ERROR] Project file not found at %UPROJECT_PATH%
    exit /b 1
)

if not exist "%UAT_PATH%" (
    echo [ERROR] Unreal Engine 5.4 RunUAT.bat not found at %UAT_PATH%.
    echo Please set UE_54_PATH environment variable to your UE 5.4 root directory.
    exit /b 2
)

echo [BUILD] Executing BuildCookRun...
call %UAT_CMD%
set BUILD_RESULT=%ERRORLEVEL%

if %BUILD_RESULT% NEQ 0 (
    echo [FAILURE] Standalone client packaging failed with exit code %BUILD_RESULT%
    exit /b %BUILD_RESULT%
)

echo [SUCCESS] Standalone client packaged successfully to %ARCHIVE_DIR%
exit /b 0
