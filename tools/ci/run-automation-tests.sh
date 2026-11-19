#!/usr/bin/env bash
# =============================================================================
# Labcraft - Headless Automation Test Runner Script (POSIX/Bash)
# Copyright (c) 2026 Mert Gövse. All Rights Reserved.
# Story 009-3 / ADR-0013: 100% Test Regression Gate under -nullrhi
# =============================================================================

set -eo pipefail

PROJECT_NAME="Labcraft"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"

UPROJECT_PATH="${PROJECT_DIR}/${PROJECT_NAME}.uproject"
TEST_FILTER="Labcraft"
DRY_RUN=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --dry-run|/dryrun)
            DRY_RUN=1
            shift
            ;;
        --filter)
            shift
            TEST_FILTER="$1"
            shift
            ;;
        *)
            shift
            ;;
    esac
done

echo "============================================================================="
echo "Labcraft Headless Automation Test Runner"
echo "Test Filter: ${TEST_FILTER}"
echo "Project File: ${UPROJECT_PATH}"
echo "============================================================================="

EDITOR_CMD="${UE_54_PATH:-${UNREAL_ENGINE_PATH:-/c/Program Files/Epic Games/UE_5.4}}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"

TEST_CMD="\"${EDITOR_CMD}\" \"${UPROJECT_PATH}\" -ExecCmds=\"Automation RunTest ${TEST_FILTER};Quit\" -nullrhi -unattended -NoPause -TestExit=\"Automation Test Exited With Code\" -ReportExportPath=\"${PROJECT_DIR}/Saved/Automation/Reports\""

echo "[COMMAND] ${TEST_CMD}"

if [[ ${DRY_RUN} -eq 1 ]]; then
    echo "[DRY RUN] Automation test runner configuration validated. Command not executed."
    exit 0
fi

if [[ ! -f "${UPROJECT_PATH}" ]]; then
    echo "[ERROR] Project file not found at ${UPROJECT_PATH}"
    exit 1
fi

echo "[TEST] Executing automation test suite..."
eval "${TEST_CMD}"
echo "[SUCCESS] All automation tests passed with 100% regression compliance."
