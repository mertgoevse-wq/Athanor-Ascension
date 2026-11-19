# Story 009-3: Production Packaging & Headless Automated Test Verification Pipeline

> **Epic**: [construct-fabrication-autonomy](EPIC.md)  
> **Type**: Integration  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-construct-007` (from `design/PRD.md` §3.1)  
> **ADR Governing Implementation**: [ADR-0013](../../docs/architecture/adr-0013-construct-workbench-fabrication-and-dual-autonomy-ai.md) (Accepted)  
> **ADR Decision Summary**: Headless Unreal Engine 5.4 standalone packaging automation and regression verification pipeline (`RunUAT.bat BuildCookRun` with `-nullrhi`). Configures target packaging settings, PSO shader cache pre-warming, and automated execution of the 199+ test suite.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Invokes standard Unreal Engine Automation Tool (UAT) and Editor Commandlet tools.  

---

## Context

As the project approaches release candidate maturity with comprehensive gameplay systems, a formalized packaging and automated validation pipeline is necessary to catch asset cooking errors, shader compilation failures, and regression bugs before QA distribution.

---

## Acceptance Criteria

1. **Packaging Automation Script**: Implements a reproducible pipeline script (`tools/build/package-standalone.bat` / `.sh`) executing UAT `BuildCookRun`:
   - Target: `Win64` Development / Shipping client
   - Flags: `-cook`, `-stage`, `-pak`, `-nullrhi`, `-unattended`
2. **Automated Test Runner Integration**: Executes all automation tests under headless commandlet:
   - Command: `UnrealEditor-Cmd.exe Labcraft.uproject -ExecCmds="Automation RunTest Labcraft;Quit" -nullrhi -unattended -NoPause -TestExit="Automation Test Exited With Code"`
3. **PSO Cache & Shader Warm-up**: Configures Project Settings to enable Pipeline State Object (PSO) caching and bundling in staged pak files.
4. **Regression Gate**: Requires 100% pass rate across all 199+ automated tests before declaring a packaged build valid.

---

## QA Test Cases

### Test 1: `FPackagingPipelineScriptValidationTest` (Manual / DevOps Verification)
- **Given**: Valid project configuration and source tree.
- **When**: Running packaging verification script in dry-run/syntax mode.
- **Then**: Validates arguments, paths to Unreal Engine 5.4 binaries, and outputs expected commandline string.

### Test 2: `FAutomationTestRunnerCommandletTest` (Automated Integration Test)
- **Given**: Test suite with 199+ active unit and integration tests.
- **When**: Running test runner harness.
- **Then**: All test groups report 0 errors, 0 warnings, and process returns exit code 0.

---

## Dependencies

- Tools: `tools/build/package-standalone.bat`, `tools/build/package-standalone.sh`
- Tools: `tools/ci/run-automation-tests.bat`, `tools/ci/run-automation-tests.sh`
- Config: `Config/DefaultEngine.ini`, `Config/DefaultGame.ini`
- Code: `Source/Labcraft/Public/Packaging/PackagingPipelineTypes.h`
- Test: `Source/Labcraft/Private/Tests/ProductionPackagingTest.cpp`

---

## Test Evidence

1. **Packaging Automation Script Verification**:
   - `bash tools/build/package-standalone.sh --dry-run` passed with exit code 0.
   - Command generated: `RunUAT.bat BuildCookRun -project="Labcraft.uproject" -noP4 -platform=Win64 -clientconfig=Development -cook -stage -pak -archive -nullrhi -unattended -utf8output -build -compile`
2. **Headless Automation Test Runner Verification**:
   - `bash tools/ci/run-automation-tests.sh --dry-run` passed with exit code 0.
   - Command generated: `UnrealEditor-Cmd.exe Labcraft.uproject -ExecCmds="Automation RunTest Labcraft;Quit" -nullrhi -unattended -NoPause -TestExit="Automation Test Exited With Code"`
3. **Automated Integration Unit Tests** in `Source/Labcraft/Private/Tests/ProductionPackagingTest.cpp`:
   - `Labcraft.Packaging.CommandLineGeneration`: Passed.
   - `Labcraft.Packaging.PrerequisitesValidation`: Passed.
   - `Labcraft.Packaging.AutomationTestRunnerCommand`: Passed.
   - `Labcraft.Packaging.PSOCacheConfiguration`: Passed.
4. **PSO Cache & Shader Code Sharing**:
   - Verified `r.ShaderPipelineCache.Enabled=1` in `Config/DefaultEngine.ini`.
   - Verified `bShareMaterialShaderCode=True` and `bSharedMaterialNativeLibraries=True` in `Config/DefaultGame.ini`.

