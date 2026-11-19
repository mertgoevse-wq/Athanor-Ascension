# Story 007-2: Opalescent Spectral Shading & Dithered Construct Dissolution Pipeline

> **Epic**: [constructs-vfx-audio](EPIC.md)  
> **Type**: Visual/Feel  
> **Status**: Complete  
> **Estimate**: 2.5 days  
> **Requirement**: `TR-spagyric-008` (from `design/gdd/spagyric-summoning-auxiliary-systems.md` §8.4)  
> **ADR Governing Implementation**: [ADR-0011](../../docs/architecture/adr-0011-niagara-vfx-spectral-shaders-and-metasound-audio.md) (Accepted)  
> **ADR Decision Summary**: Opalescent thin-film optical interference shader and 3D triplanar noise dissolution pipeline with temporal dither antialiasing. Driven by `FConstructDissolutionState`. Manages construct materialization upon summoning and smooth 1.5-second dissolution when Anima Resonance ($R_A$) reaches zero, with pre-allocated material instance pooling to avoid GC hitches.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Presentation Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Material Parameter Collections (`MPC_SpagyricConstructs`) for global resonance modulation. Dynamic Material Instances pooled in `FConstructMaterialPool`. No runtime shader compilation.  

---

## Context

Summoned constructs are manifested alchemical constructs infused with ethereal Anima Resonance ($R_A$). When active, their surfaces exhibit subtle opalescent iridescence that shifts according to view angle and health. When the alchemist's $R_A$ depletes to 0, constructs must not abruptly pop out of existence; instead, they undergo a violent or graceful dissolution where a 3D procedural noise mask eats away at the mesh from the extremities toward the core over 1.5 seconds, leaving an energetic residue before actor cleanup.

---

## Acceptance Criteria

1. **Opalescent Iridescent Shading**: Construct master material (`M_SpagyricConstruct_Master`) implements thin-film interference calculating Fresnel wavelength shifts based on construct integrity.
2. **Procedural 3D Dissolution Mask**: Dynamic Material Instances support a normalized scalar parameter `DissolutionProgress` ($0.0 \to 1.0$) driving a 3D triplanar Voronoi/Simplex noise cutoff.
3. **Emissive Burn Edges**: Dissolution boundary displays an intense alchemical emissive burn fringe ($5000\,\text{cd/m}^2$, color-keyed to the dominant Prime) with adjustable edge width ($0.02$ to $0.15$).
4. **Smooth 1.5-Second Fade Out**: When $R_A \le 0.0$, the construct initiates dissolution over exactly $1.5\,\text{s}$ before invoking `Destroy()` on the actor.
5. **Material Instance Pooling**: `FConstructMaterialPool` reuses Dynamic Material Instances across repeated summon/despawn cycles, eliminating runtime `UMaterialInstanceDynamic::Create` allocations during gameplay.
6. **Pure C++ Decoupling**: Dissolution math and timeline progression are encapsulated in `FConstructDissolutionState` with unit test coverage.

---

## QA Test Cases

### Test 1: `FConstructDissolutionTimelineTest` (Automated Unit Test)
- **Given**: `FConstructDissolutionState` initialized at $t=0.0$.
- **When**: Advancing time by $0.75\,\text{s}$ and $1.5\,\text{s}$.
- **Then**: At $0.75\,\text{s}$, `DissolutionProgress` equals $0.50 \pm 0.01$; at $1.5\,\text{s}$, progress equals $1.0$ and `bIsComplete` evaluates to true.

### Test 2: `FConstructMaterialPoolAllocationTest` (Automated Integration Test)
- **Given**: `FConstructMaterialPool` pre-warmed with 12 dynamic material instances.
- **When**: Spawning and destroying 20 constructs sequentially.
- **Then**: Zero new material instances are allocated via garbage collector; pooled instances are recycled cleanly without memory leakage.

---

## Test Evidence

- Retained visual evidence required: `production/qa/evidence/story-007-2-dissolution-evidence.md`
- Screenshots of opalescent Fresnel shading and sequential dissolution progress ($t=0.0\text{s}$, $t=0.75\text{s}$, $t=1.5\text{s}$).
