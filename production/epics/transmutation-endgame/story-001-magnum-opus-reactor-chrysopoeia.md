# Story 008-1: Magnum Opus Transmutation Reactor & Alkahest Containment

> **Epic**: [transmutation-endgame](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 3.0 days  
> **Requirement**: `TR-transmute-001`, `TR-transmute-002` (from `design/PRD.md` §2.14)  
> **ADR Governing Implementation**: [ADR-0012](../../docs/architecture/adr-0012-transmutation-endgame-and-celestial-astrolabe.md) (Accepted)  
> **ADR Decision Summary**: High-energy transmutation reactor subsystem (`UTransmutationReactorSubsystem`) executing Chrysopoeia (lead-to-gold conversion) and Alkahest universal solvent synthesis. Adheres strictly to molar mass conservation, thermal power thresholds, and active magnetic containment field stability.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Pure C++ state machine and stoichiometric structs. Headless verification under `-nullrhi`.  

---

## Context

The Magnum Opus represents the ultimate achievement of the alchemist-chemist: manipulating nuclear and elemental configurations through intense thermal, spagyric, and catalytic excitation. The Transmutation Reactor accepts purified lead (Pb, $M = 207.2\,\text{g/mol}$) and elemental primes, executing stoichiometric conversion to alchemical gold (Au, $M = 196.9665\,\text{g/mol}$) while requiring active field stabilization against the destructive corrosion of universal Alkahest solvents.

---

## Acceptance Criteria

1. **Chrysopoeia Stoichiometric Conversion**: Converts input Lead into Gold governed by:
   $$\Delta m_{\text{Au}} = \eta_{\text{base}} \cdot \left(\frac{M_{\text{Au}}}{M_{\text{Pb}}}\right) \cdot m_{\text{Pb}} \cdot \Psi_{\text{astral}} \cdot \Phi_{\text{alkahest}}$$
   Yielding accurate mass conservation with slag byproduct accounting ($m_{\text{Au}} + m_{\text{slag}} = m_{\text{Pb}}$).
2. **Alkahest Containment Kinetics**: Solvents degrade vessel wall thickness at rate $\frac{d(d_{\text{wall}})}{dt} = -k_{\text{dissolve}} \cdot (1.0 - \chi_{\text{containment}})$. Complete degradation ($d_{\text{wall}} \le 0$) triggers a catastrophic containment breach.
3. **Reactor State Machine**: Operates deterministically through states: `Idle`, `Preheating`, `AstralTuning`, `AlkahestInjection`, `Transmuting`, `Quenching`, `Success`, and `ContainmentBreach`.
4. **Energy & Temperature Gates**: Reaction requires temperature $T \ge 1337.0\,\text{K}$ (Lead melting point + plasma excitation) and minimum Anima power input $P_{\text{anima}} \ge 500.0\,\text{kJ}$.
5. **Headless Verification**: Decoupled in `FTransmutationRecipe`, `FAlkahestVesselState`, and `FTransmutationReactorState` with automated unit tests.

---

## QA Test Cases

### Test 1: `FChrysopoeiaStoichiometricConversionTest` (Automated Unit Test)
- **Given**: 1000.0 g of pure Lead input, base efficiency $\eta = 0.45$, astral multiplier $\Psi = 1.0$, alkahest purity $\Phi = 1.0$.
- **When**: Running full transmutation cycle to completion.
- **Then**: Produces $427.73 \pm 0.1\,\text{g}$ of Gold and $572.27 \pm 0.1\,\text{g}$ of slag precipitate. Total mass balance equals exactly $1000.0\,\text{g}$.

### Test 2: `FAlkahestContainmentBreachTest` (Automated Integration Test)
- **Given**: Vessel wall thickness $10.0\,\text{mm}$, dissolution rate $k = 2.0\,\text{mm/s}$, containment field set to $0.0$ (unshielded).
- **When**: Ticking reactor state for $5.5\,\text{seconds}$.
- **Then**: Wall thickness drops to $0.0$ at $t = 5.0\,\text{s}$, and reactor transitions immediately to `ETransmutationState::ContainmentBreach`.
