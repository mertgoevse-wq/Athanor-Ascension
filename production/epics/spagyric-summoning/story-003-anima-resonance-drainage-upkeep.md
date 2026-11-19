# Story 003: Anima Resonance ($R_A$) Dissipation & Upkeep Physics

> **Epic**: Spagyric Summoning & Auxiliary Systems
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/spagyric-summoning-auxiliary-systems.md`
**Requirement**: §4.2 (Anima-Resonanz Upkeep ($R_A$)), §4.3 (Konstrukt-Auflösung & Notfall-Kondensation)

**ADR Governing Implementation**: ADR-0008: Spagyric Anima Summoning, Five Alchemical Primes & Auxiliary Construct Architecture
**ADR Decision Summary**: Implement the continuous ODE dissipation solver for Anima Resonance ($R_A$), skill-level decay reduction, titration replenishment mechanics, and graceful entity dissolution upon energy exhaustion.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Integrated into `USpagyricSummoningSubsystem::Tick()`; delta-time scaled continuous floating-point evaluation.

**Control Manifest Rules (this layer)**:
- Required: Strict deterministic dissipation; level scaling reduces decay rate; $R_A = 0$ triggers clean dissolution.
- Forbidden: Negative resonance values; runaway decay spikes on frame rate drops.
- Guardrail: Upkeep evaluation for up to 6 entities < 0.02 ms per tick.

---

## Acceptance Criteria

*From GDD `design/gdd/spagyric-summoning-auxiliary-systems.md` §4.2, §4.3:*

- [ ] **AC-1 (Continuous Resonance Dissipation)**: $R_A$ decays continuously according to $\frac{d R_A}{dt} = - \mu_{class} \cdot \left(1.0 - \frac{L_{Spagyrik}}{200.0}\right)$, where $\mu_{class} \in [0.5, 3.5]\,\text{s}^{-1}$.
- [ ] **AC-2 (Player Skill Mitigation)**: A Level 99 Spagyric master experiences exactly $1.0 - \frac{99}{200} = 50.5\%$ of the base resonance decay rate compared to a Level 1 novice.
- [ ] **AC-3 (In-Field Titration Recharging)**: Applying distilled Red Mercury or Azoth elixirs to an active construct restores $R_A$ proportionally to elixir volume and chemical purity.
- [ ] **AC-4 (Resonance Exhaustion Dissolution)**: When $R_A$ reaches 0.0, the construct safely dissolves into an inert mineral precipitate without damaging surrounding glassware or players.

---

## Test Evidence

Automated unit tests located in `Source/Labcraft/Private/Tests/SpagyricResonanceUpkeepTest.cpp`.
