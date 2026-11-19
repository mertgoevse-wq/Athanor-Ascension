# Story 008-3: Principal Investigator Academic Accreditation Jury Defense

> **Epic**: [transmutation-endgame](EPIC.md)  
> **Type**: Integration  
> **Status**: Complete  
> **Estimate**: 2.5 days  
> **Requirement**: `TR-transmute-004` (from `design/PRD.md` §1.4, `storyline-quests.md`)  
> **ADR Governing Implementation**: [ADR-0012](../../docs/architecture/adr-0012-transmutation-endgame-and-celestial-astrolabe.md) (Accepted)  
> **ADR Decision Summary**: Capstone accreditation defense subsystem (`UPIDefenseSubsystem`) simulating the player's formal academic and regulatory evaluation before the Royal Alchemical & Scientific Council. Evaluates mastery across 14 disciplines, analytical spectral proof portfolios, historical safety incident records, and physical transmutation products.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Pure C++ evaluation model with full deterministic scorecards.  

---

## Context

The culmination of *Athanor Ascension: Labcraft* is earning the rank of Principal Investigator (PI). Rather than a simple combat boss, the endgame encounter is a rigorous intellectual and ethical defense before a tripartite jury representing Academic Rigor (Dean of Chemistry), Environmental Safety (Regulatory Inspector), and Industrial Integrity (Guild Master). The player presents experimental proof, analytical spectra, and transmutation results while answering dynamic peer-review challenges.

---

## Acceptance Criteria

1. **Tripartite Jury Evaluation**: Scores candidate across 3 independent jury pillars:
   - *Academic Rigor Score* ($S_{\text{academic}} \in [0, 100]$): Mastered disciplines ($\ge 10$), peer-reviewed spectral datasets (FTIR, NMR, HRMS).
   - *Safety & Regulatory Score* ($S_{\text{safety}} \in [0, 100]$): Decontamination records, PPE barrier maintenance, zero unmitigated toxic spills.
   - *Transmutation & Mastery Score* ($S_{\text{mastery}} \in [0, 100]$): Physical gold transmutation yield, alkahest stability, construct Anima management.
2. **Composite Scorecard & Distinction Levels**:
   $$S_{\text{total}} = 0.40 \cdot S_{\text{academic}} + 0.30 \cdot S_{\text{safety}} + 0.30 \cdot S_{\text{mastery}}$$
   - $S < 70$: Provisional Fellowship (Requires remediation).
   - $70 \le S < 90$: Certified Principal Investigator (Standard Pass).
   - $S \ge 90$: Grandmaster Principal Investigator with High Distinction.
3. **Evidence Submission Validation**: Verifies digital hash and provenance of submitted JCAMP-DX and mzML spectral records, rejecting fraudulent or uncalibrated data.
4. **Jury Challenge Rebuttals**: Supports deterministic resolution of challenge events (Rival Allegations, Contamination Audit, Yield Reproducibility).
5. **Headless Verification**: Fully encapsulated in `FPIDefenseCandidatePortfolio` and `FPIDefenseScorecard` with automated integration tests.

---

## QA Test Cases

### Test 1: `FPIDefenseScorecardEvaluationTest` (Automated Unit Test)
- **Given**: Candidate with 14 mastered disciplines, 3 pure verified spectra, 100% safety remediation, and 500g transmuted gold submission.
- **When**: Evaluating `EvaluateDefenseScorecard()`.
- **Then**: Scores: $S_{\text{academic}} \ge 95$, $S_{\text{safety}} \ge 95$, $S_{\text{mastery}} \ge 95$. Composite score $\ge 95.0$, awarding `EPIDefenseResult::PassWithHighDistinction`.

### Test 2: `FPIDefenseSafetyDeficiencyRejectionTest` (Automated Unit Test)
- **Given**: Candidate with high academic scores but multiple uncontained toxic chemical spills ($S_{\text{safety}} = 30.0$).
- **When**: Evaluating composite score.
- **Then**: Total score is penalized ($S_{\text{total}} < 70.0$), yielding `EPIDefenseResult::ProvisionalRemediation`.
