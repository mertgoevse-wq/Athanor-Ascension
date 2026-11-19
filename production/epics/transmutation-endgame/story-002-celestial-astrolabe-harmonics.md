# Story 008-2: Celestial Astrolabe Orbital Mechanics & Planetary Influence Modifiers

> **Epic**: [transmutation-endgame](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 2.5 days  
> **Requirement**: `TR-transmute-003` (from `design/PRD.md` §2.14)  
> **ADR Governing Implementation**: [ADR-0012](../../docs/architecture/adr-0012-transmutation-endgame-and-celestial-astrolabe.md) (Accepted)  
> **ADR Decision Summary**: Celestial Astrolabe simulation (`UCelestialAstrolabeComponent`) tracking continuous orbital angles $\theta_i(t)$ of the 7 Classical Alchemical Bodies (Sun, Moon, Mercury, Venus, Mars, Jupiter, Saturn). Detects harmonic angular aspects (Conjunction, Trine, Opposition) and derives astral multipliers $\Psi_{\text{astral}}$ modulating transmutation reaction yields.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Pure C++ celestial calculation. Zero floating point drift over continuous gameplay time.  

---

## Context

In classical Hermetic alchemy, terrestrial reactions are in continuous resonance with celestial mechanics. The Celestial Astrolabe tracks orbital positions of the seven celestial bodies, evaluating their mutual geometric relationships to produce real-time catalytic multipliers for transmutation and spagyric construct summoning.

---

## Acceptance Criteria

1. **Seven Classical Alchemical Bodies**: Accurately tracks positions for `Sun`, `Moon`, `Mercury`, `Venus`, `Mars`, `Jupiter`, and `Saturn` with unique orbital angular velocities ($\omega_i$).
2. **Orbital Phase Wrap**: Computes continuous orbital angle $\theta_i(t) = (\theta_{0, i} + \omega_i \cdot t) \pmod{360.0^\circ}$ without cumulative precision loss.
3. **Harmonic Aspect Detection**: Detects angular aspects within tolerance windows ($\pm 5.0^\circ$):
   - *Conjunction* ($\Delta \theta \le 5.0^\circ$): Major harmonic convergence.
   - *Trine* ($\Delta \theta \approx 120.0^\circ$): Alchemical stability and crystallization purity boost.
   - *Opposition* ($\Delta \theta \approx 180.0^\circ$): Volatile reaction rate boost.
4. **Astral Multiplier $\Psi_{\text{astral}}$ Calculation**: Aggregates planetary aspects into a bounded scalar multiplier ($\Psi \in [0.5, 2.5]$, baseline $1.0$).
5. **Solar & Lunar Eclipses**: Detects Sun-Moon conjunctions at ascending/descending nodes, triggering the rare "Eclipse Apex" ($\Psi = 2.5$).

---

## QA Test Cases

### Test 1: `FAstrolabeOrbitalAngleCalculationTest` (Automated Unit Test)
- **Given**: Astrolabe initialized with Sun ($\omega = 1.0^\circ/\text{s}$) and Moon ($\omega = 13.0^\circ/\text{s}$) at $\theta_0 = 0.0^\circ$.
- **When**: Advancing simulation time by $180.0\,\text{seconds}$.
- **Then**: Sun angle equals exactly $180.0^\circ$; Moon angle equals $180.0 \times 13.0 \pmod{360.0} = 2340.0 \pmod{360.0} = 180.0^\circ$. A Sun-Moon Conjunction is detected.

### Test 2: `FAstrolabeHarmonicMultiplierScalingTest` (Automated Unit Test)
- **Given**: Astrolabe with multiple active planetary trines and conjunctions.
- **When**: Evaluating `CalculateAstralMultiplier()`.
- **Then**: Returns $\Psi \in [1.4, 2.5]$; with zero aspects active, returns neutral baseline $\Psi = 1.0$.
