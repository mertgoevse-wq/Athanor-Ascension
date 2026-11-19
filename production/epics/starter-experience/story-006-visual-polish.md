# Story 006: Starter Lab Visual Polish

> **Epic**: Starter Experience
> **Type**: Visual/Feel
> **Status**: Complete
> **ADR**: ADR-0004, ADR-0005
> **ADR Version**: 2026-11-18 (ADR-0004), 2026-11-19 (ADR-0005)
> **Engine Risk**: MEDIUM (ADR-0004)
> **Estimate**: S (1.0 days)
> **Owner**: art-director
> **Dependencies**: Story 001 (Level), Story 004 (Workbench/Glassware)
> **Files**: Source/Labcraft/Public/Environment/LabcraftWorkbenchActor.h, Source/Labcraft/Private/Environment/LabcraftWorkbenchActor.cpp, Source/Labcraft/Public/Glassware/GlasswareItemActor.h, Source/Labcraft/Private/Glassware/GlasswareItemActor.cpp, Source/LabcraftEditor/Private/Commandlets/LabcraftCreateStarterLabCommandlet.cpp, Source/Labcraft/Private/Tests/Integration/StarterLab_VisualPolishTest.cpp
> **Test**: production/qa/evidence/starter-experience-visual.md (retained screenshot + sign-off)

## Requirement

TR-glassware-004 (Borosilicate Optics), TR-glassware-005 (Young-Dupré Meniscus), TR-glassware-006 (Frosted Joint Scattering)

## Acceptance Criteria

1. Workbench surface material: realistic lab bench texture (stainless/chemical-resistant)
2. Lighting: Lumen global illumination, area lights over workbench, no baked lighting
3. Glassware (beaker) uses `M_LabcraftGlass` material: Cauchy dispersion, Fresnel reflection, Young-Dupré meniscus normal perturbation (ADR-0004)
4. TranslucencySortPriority: liquid mesh = 10, glassware = 5 (ADR-0004)
5. Post-process: subtle bloom, color grading for lab aesthetic
6. Retained screenshot + lead sign-off in `production/qa/evidence/starter-experience-visual.md`

## Implementation Notes

- `M_LabcraftWorkbench`: Metallic/Roughness workflow, albedo from reference photo
- Lighting: Two `RectLight` actors over workbench, `Movable`, Lumen GI enabled
- `M_LabcraftGlass`: Custom HLSL via `Custom` material node → `#include "/Project/LabcraftGlassShading.usf"` (ADR-0004)
  - Cauchy: `n(λ) = A + B/λ²` with borosilicate coefficients (A=1.47, B=0.0037)
  - Fresnel: `R₀ = ((n-1)/(n+1))² ≈ 0.0366`
  - Meniscus: normal perturbation with capillary length `λ_c ≈ 2.7mm`
- Translucency: Liquid material `TranslucencySortPriority = 10`, Glass material `= 5`
- Post-process volume: unbound, priority 10, bloom intensity 0.15, color grading LUT

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

## Test Evidence

Retained screenshot + lead sign-off in `production/qa/evidence/starter-experience-visual.md`

## QA Gaps

Per QL-STORY-READY: Criteria 1, 2, 3, 5 need measurable benchmarks / reference images:
- Criterion 1: No material spec (roughness/metallic/albedo ΔE target)
- Criterion 2: No light specs (lux/K/size)
- Criterion 3: No glass IOR/dispersion/meniscus parameter values
- Criterion 5: No bloom/LUT values
Marked for refinement during implementation.