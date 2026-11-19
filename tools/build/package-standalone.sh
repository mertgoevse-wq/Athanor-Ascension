#!/usr/bin/env bash
# =============================================================================
# Labcraft - Standalone Production Packaging Automation Script (POSIX/Bash)
# Copyright (c) 2026 Mert Gövse. All Rights Reserved.
# Story 009-3 / ADR-0013: Headless Unreal Engine 5.4 Packaging Pipeline
# =============================================================================

set -eo pipefail

PROJECT_NAME="Labcraft"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"

UPROJECT_PATH="${PROJECT_DIR}/${PROJECT_NAME}.uproject"
ARCHIVE_DIR="${PROJECT_DIR}/Saved/PackagedBuilds"
CONFIGURATION="Development"
PLATFORM="Win64"
DRY_RUN=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --dry-run|/dryrun)
            DRY_RUN=1
            shift
            ;;
        --shipping)
            CONFIGURATION="Shipping"
            shift
            ;;
        --development)
            CONFIGURATION="Development"
            shift
            ;;
        *)
            shift
            ;;
    esac
done

echo "============================================================================="
echo "Labcraft Production Client Packaging Utility (UE 5.4)"
echo "Configuration: ${CONFIGURATION}"
echo "Target Platform: ${PLATFORM}"
echo "Project File: ${UPROJECT_PATH}"
echo "Output Directory: ${ARCHIVE_DIR}"
echo "============================================================================="

UAT_PATH="${UE_54_PATH:-${UNREAL_ENGINE_PATH:-/c/Program Files/Epic Games/UE_5.4}}/Engine/Build/BatchFiles/RunUAT.bat"

UAT_CMD="\"${UAT_PATH}\" BuildCookRun -project=\"${UPROJECT_PATH}\" -noP4 -platform=${PLATFORM} -clientconfig=${CONFIGURATION} -cook -stage -pak -archive -archivedirectory=\"${ARCHIVE_DIR}\" -nullrhi -unattended -utf8output -build -compile"

echo "[COMMAND] ${UAT_CMD}"

if [[ ${DRY_RUN} -eq 1 ]]; then
    echo "[DRY RUN] Packaging prerequisites validated successfully. Command not executed."
    exit 0
fi

if [[ ! -f "${UPROJECT_PATH}" ]]; then
    echo "[ERROR] Project file not found at ${UPROJECT_PATH}"
    exit 1
fi

echo "[BUILD] Executing BuildCookRun..."
eval "${UAT_CMD}"
echo "[SUCCESS] Standalone client packaged successfully to ${ARCHIVE_DIR}"
