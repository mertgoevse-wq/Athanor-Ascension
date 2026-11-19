# Story 002: Reaction Quality Evaluation Engine & Exponential XP Curves

> **Epic**: Skill Progression
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/skill-progression.md`
**Requirement**: `TR-skill-006` (§1.6 XP Sources and Weights formula), `TR-skill-001` (§1.1 Novice Tier XP), `TR-skill-002` (§1.2 Tier Advancement)

**ADR Governing Implementation**: ADR-0007: 14-Discipline Skill Progression, Reaction Quality Valuation & GAS Mastery Architecture
**ADR Decision Summary**: Implement the 5-factor Reaction Quality formula ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$), raw XP calculation ($X_{raw} = B \cdot (Q/100) \cdot D \cdot M$), difficulty weighting, and monotonic exponential tier threshold curves.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Pure C++ mathematical evaluation library in `Source/Labcraft/Public/Progression/ReactionQualityEvaluator.h`; zero dynamic allocation; deterministic floating-point arithmetic.

**Control Manifest Rules (this layer)**:
- Required: Exact 5-factor weights summing to 1.00 ($0.40 + 0.30 + 0.15 + 0.10 + 0.05$); $Q$ clamped to $[0.0, 100.0]$; monotonically increasing tier XP thresholds.
- Forbidden: Negative XP values; zero-quality reactions awarding non-zero quality multipliers.
- Guardrail: Quality evaluation computation runtime < 0.01 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/skill-progression.md` §1.6, Formulas:*

- [ ] **AC-1 (Exact Reaction Quality Calculation)**: Given yield $Y$, purity $P$, stability $S$, novelty $N$, and experimental rigor $E$ (all $\in [0, 100]$), `UReactionQualityEvaluator::ComputeQuality` returns $Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$ clamped to $[0.0, 100.0]$ within a numerical tolerance of $\pm 10^{-5}$.
- [ ] **AC-2 (Raw XP Calculation & Scaling)**: Given base XP $B$, reaction quality $Q$, difficulty weight $D \in [0.5, 2.0]$, and performance/time multiplier $M \in [0.5, 2.0]$, the awarded raw XP equals $X_{raw} = B \cdot \frac{Q}{100.0} \cdot D \cdot M$. A quality $Q = 0$ yields exactly 0.0 XP.
- [ ] **AC-3 (Monotonic Tier Thresholds)**: Tier XP thresholds follow an exponential progression ($T_1 = 1,000$, $T_2 = 5,000$, $T_3 = 25,000$, $T_4 = 100,000$, $T_5 = 500,000$). Accumulated XP strictly advances tiers when threshold is met or exceeded.
- [ ] **AC-4 (Performance Penalty and Novelty Bonus)**: Unstable reactions ($S < 20$) or impure mixtures ($P < 50$) depress $Q$ and proportionally reduce XP gains, while high-novelty syntheses ($N > 90$) provide measurable advancement boosts.
- [ ] **AC-5 (Clamped Extreme Handling)**: Inputs exceeding 100% or below 0% are clamped to $[0.0, 100.0]$ without causing assertion crashes or NaN/Inf propagation.

---

## Implementation Notes

*Derived from ADR-0007 Implementation Guidelines:*

- Author `Source/Labcraft/Public/Progression/ReactionQualityEvaluator.h` and `Source/Labcraft/Private/Progression/ReactionQualityEvaluator.cpp`.
- Provide static methods `ComputeQuality(const FReactionQualityParameters& Params)` and `CalculateEarnedXP(double BaseXP, double QualityScore, double DifficultyWeight, double TimeBonus)`.
- Author comprehensive unit tests asserting boundary and corner conditions.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Prerequisite credential verification (handled in Story 001).
- Gameplay Ability System attribute applications (handled in Story 003).
- Unbanked XP banking and clinic death penalties (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Progression/ReactionQualityEvaluator.h`
- `Source/Labcraft/Private/Progression/ReactionQualityEvaluator.cpp`
- `Source/Labcraft/Private/Tests/ReactionQualityXPCurveTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- `TC-SKILL-002-A`: Exact weight verification: $Y=100, P=0, S=0, N=0, E=0 \implies Q=40.0$.
- `TC-SKILL-002-B`: Perfect score evaluation: all parameters 100.0 $\implies Q=100.0$.
- `TC-SKILL-002-C`: XP calculation verification: $B=500, Q=80.0, D=1.5, M=1.0 \implies X_{raw}=600.0$.
- `TC-SKILL-002-D`: Zero quality verification: $Q=0.0 \implies X_{raw}=0.0$.
- `TC-SKILL-002-E`: Tier threshold advancement: XP passing 5,000 transitions Adept $\to$ Expert.

---

## Test Evidence

Automated unit tests located in `Source/Labcraft/Private/Tests/ReactionQualityXPCurveTest.cpp`.
