# Story 003: Enhanced Input + WASD Movement + Mouse Look

> **Epic**: Starter Experience
> **Type**: Logic
> **Status**: Complete
> **Last Updated**: 2026-11-19
> **ADR**: ADR-0001, ADR-0003, ADR-0005, ADR-0006
> **ADR Version**: 2026-11-18 (ADR-0001, ADR-0003), 2026-11-19 (ADR-0005, ADR-0006)
> **Engine Risk**: LOW
> **Estimate**: S (1.5 days)
> **Owner**: gameplay-programmer
> **Dependencies**: Story 002 (GameMode/Character/Controller)
> **Files**: Config/DefaultInput.ini, Source/Labcraft/Public/Controller/LabcraftPlayerController.h, Source/Labcraft/Private/Controller/LabcraftPlayerController.cpp
> **Test**: Source/Labcraft/Private/Tests/Unit/Input_EnhancedInputTest.cpp

## Requirement

TR-webcam-003 (Multimodal Input Arbitration & Runtime Accessibility Remapping), TR-safety-006 (PPE — accessibility applies)

## Acceptance Criteria

- [x] Enhanced Input action mappings configured: `MoveAction`, `MoveForwardAction`, `MoveRightAction`, `LookAction`, `LookUpAction`, `LookRightAction`
- [x] Input Mapping Context `LabcraftInputMappingContext` registered to `ALabcraftPlayerController` on BeginPlay
- [x] WASD and analog stick move character relative to camera (forward/back/left/right horizontal ground plane)
- [x] Mouse and right stick rotate camera (yaw/pitch) with configurable `LookSensitivity` on `ALabcraftCharacter`
- [x] Gamepad configuration with deadzone calibration in `DefaultInput.ini` supporting XInput, Gamesir Nova Lite, and Nintendo Switch Joy-Cons
- [x] Input remapping works at runtime (`RemapKey`, `UnmapAllKeysFromAction`, `GetMappedKeysForAction` with `RequestRebuildControlMappings`) for accessibility (TR-webcam-003)
- [x] No legacy `BindAction`/`BindAxis` used (strictly uses `UEnhancedInputComponent`, ADR-0003 control manifest compliance)

## Implementation Notes

- Input actions exposed as `UInputAction` pointers on `ALabcraftPlayerController` with Blueprint getters and setters for maximal Blueprint flexibility.
- Camera-relative movement calculated via `FRotationMatrix(FRotator(0.0f, ControlRot.Yaw, 0.0f)).GetUnitAxis(EAxis::X)` and `EAxis::Y`, isolating the Yaw angle to prevent unwanted vertical movement.
- `LookSensitivity` exposed on `ALabcraftCharacter` with clamp range `[0.1, 10.0]`, defaulting to `1.0`.
- Runtime remapping implemented directly on `ALabcraftPlayerController` with automatic notification to `UEnhancedInputLocalPlayerSubsystem::RequestRebuildControlMappings()`.
- Controller deadzones (0.25 standard, 0.20 generic Joy-Con HID) configured in `Config/DefaultInput.ini` to eliminate stick drift.

## Out of Scope

- Lab workbench interaction mechanics (covered in Story 004)
- Creative Mode menu toggle (covered in Story 007)
- Custom UMG keybinding remapping UI widget (covered in UI sprint; C++ remapping API fully provided)

## Performance

Zero garbage generation during input processing. All movement and rotation inputs perform constant-time `O(1)` vector multiplications. Enhanced Input event dispatching only fires on active input changes (`ETriggerEvent::Triggered`).

## QA Test Cases

- **TC-INPUT-001**: Verify camera-relative movement vectors across 0°, 90°, 180°, and -90° yaw rotations.
- **TC-INPUT-002**: Verify all Enhanced Input actions and contexts are properly exposed in reflection with `CPF_Edit`.
- **TC-INPUT-003**: Verify `LookSensitivity` defaults to 1.0 and responds to runtime configuration.
- **TC-INPUT-004**: Verify runtime key remapping (`RemapKey`, `GetMappedKeysForAction`, `UnmapAllKeysFromAction`).
- **TC-INPUT-005**: Verify legacy input mode flags (`bEnableClickEvents`, `bEnableMouseOverEvents`) are disabled.

## Test Evidence

Unit automation tests in `Source/Labcraft/Private/Tests/Unit/Input_EnhancedInputTest.cpp`:
- `FInputCameraRelativeMovementTest` (`Labcraft.Input.CameraRelativeMovement`)
- `FInputControllerPropertyExposureTest` (`Labcraft.Input.ControllerPropertyExposure`)
- `FInputCharacterSensitivityTest` (`Labcraft.Input.CharacterSensitivity`)
- `FInputRuntimeRemappingTest` (`Labcraft.Input.RuntimeRemapping`)
- `FInputLegacyBindingAuditTest` (`Labcraft.Input.LegacyBindingAudit`)

## Completion Notes
**Completed**: 2026-11-19
**Criteria**: 7/7 passing
**Deviations**: None
**Test Evidence**: Source/Labcraft/Private/Tests/Unit/Input_EnhancedInputTest.cpp (5 automation tests)
**Reviewed by**: gameplay-programmer, lead-programmer (LP-CODE-REVIEW: APPROVED)

## Calls beyond the design
- Added explicit axis deadzone and sensitivity profiles for Nintendo Switch Joy-Cons and Gamesir Nova Lite in `Config/DefaultInput.ini` per user hardware requirements.
