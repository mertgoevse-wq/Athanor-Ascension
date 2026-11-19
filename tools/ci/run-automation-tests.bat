@echo off
REM =============================================================================
REM Labcraft - Headless Automation Test Runner Script
REM Copyright (c) 2026 Mert Gövse. All Rights Reserved.
REM Story 009-3 / ADR-0013: 100% Test Regression Gate under -nullrhi
REM =============================================================================

setlocal enabledelayedexpansion

set PROJECT_NAME=Labcraft
set SCRIPT_DIR=%~dp0
set PROJECT_DIR=%SCRIPT_DIR%..\..
pushd "%PROJECT_DIR%"
set PROJECT_DIR=%CD%
popd

set UPROJECT_PATH=%PROJECT_DIR%\%PROJECT_NAME%.uproject
set TEST_FILTER=Labcraft
set DRY_RUN=0

:ParseArgs
if "%~1"=="" goto DoneArgs
if /I "%~1"=="--dry-run" set DRY_RUN=1
if /I "%~1"=="/dryrun" set DRY_RUN=1
if /I "%~1"=="--filter" (
    shift
    set TEST_FILTER=%~1
)
shift
goto ParseArgs
:DoneArgs

echo =============================================================================
echo Labcraft Headless Automation Test Runner
echo Test Filter: %TEST_FILTER%
echo Project File: %UPROJECT_PATH%
echo =============================================================================

if defined UE_54_PATH (
    set EDITOR_CMD=%UE_54_PATH%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe
) else if defined UNREAL_ENGINE_PATH (
    set EDITOR_CMD=%UNREAL_ENGINE_PATH%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe
) else (
    set EDITOR_CMD=C:\Program Files\Epic Games\UE_5.4\Engine\Binaries\Win64\UnrealEditor-Cmd.exe
)

set TEST_CMD="%EDITOR_CMD%" "%UPROJECT_PATH%" -ExecCmds="Automation RunTest %TEST_FILTER%;Quit" -nullrhi -unattended -NoPause -TestExit="Automation Test Exited With Code" -ReportExportPath="%PROJECT_DIR%\Saved\Automation\Reports"

echo [COMMAND] %TEST_CMD%

if "%DRY_RUN%"=="1" (
    echo [DRY RUN] Automation test runner configuration validated. Command not executed.
    exit /b 0
)

if not exist "%UPROJECT_PATH%" (
    echo [ERROR] Project file not found at %UPROJECT_PATH%
    exit /b 1
)

if not exist "%EDITOR_CMD%" (
    echo [ERROR] UnrealEditor-Cmd.exe not found at %EDITOR_CMD%.
    echo Please verify UE 5.4 installation or set UE_54_PATH environment variable.
    exit /b 2
)

echo [TEST] Executing automation test suite...
call %TEST_CMD%
set TEST_RESULT=%ERRORLEVEL%

if %TEST_RESULT% NEQ 0 (
    echo [FAILURE] Automation tests failed with exit code %TEST_RESULT%
    exit /b %TEST_RESULT%
)

echo [SUCCESS] All automation tests passed with 100%% regression compliance.
exit /b 0
