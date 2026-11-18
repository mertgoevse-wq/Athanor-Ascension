# Epic: Analytical Instruments

> **Layer**: Core
> **GDD**: design/gdd/analytical-instruments.md
> **Architecture Module**: Labcraft
> **Status**: Complete
> **Stories**: 4 stories

## Overview

Simulation and interactive visualization of chemical analytical instrumentation across spectroscopy, spectrometry, chromatography, and diffraction. Manages sample preparation, instrument parameter tuning, retention times, fragmentation patterns, and the interactive 2D data plotting canvas with ROI spectral zoom, integration curves, and accessible peak navigation.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| Control Manifest: Feature & Core Rules | Decoupled instrument physics and spectral heuristics from interactive 2D UMG/CommonUI plotting canvas (IP-05) | LOW |

## Scope

- Sample preparation protocols (aliquot extraction, dilution, deuterated solvent dissolution, matrix prep)
- 1D & 2D High-Field Nuclear Magnetic Resonance (1H, 13C, COSY, HSQC, HMBC) peak calculation and coupling constants
- Mass Spectrometry (GC-MS, LC-MS, HRMS) fragmentation patterns and retention time matching
- Optical Spectroscopy (FTIR vibrational stretches, UV-Vis absorbance, Raman scattering)
- Interactive 2D data visualizer canvas with inverted chemical shift mapping ($14 \to 0\,\text{ppm}$), peak picking, integration, and baseline correction (`IP-05`)
- Structure elucidation verification and purity calculation powering publication mechanics and RPG discipline milestones

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [Instrument State Machine, Calibration Drift & Sample Prep](story-001-instrument-state-calibration-prep.md) | Logic | Complete | Control Manifest: Core Rules |
| 002 | [High-Field NMR & Optical Spectroscopy Forward Simulation](story-002-nmr-optical-spectroscopy-physics.md) | Logic | Complete | Control Manifest: Core Rules |
| 003 | [Mass Spectrometry, Multi-Dimensional Chromatography & Thermal](story-003-mass-spec-chromatography-thermal.md) | Logic | Complete | Control Manifest: Core Rules |
| 004 | [Interactive 2D Spectral Plotting Canvas, Peak Ledger & Journal](story-004-spectral-umg-canvas-journal-binding.md) | UI | Complete | Control Manifest: Core Rules & IP-05 |

## Definition of Done

- Every story implemented, reviewed and closed with `/story-done`
- Every acceptance criterion of design/gdd/analytical-instruments.md verified
- Logic and Integration stories have passing tests in the test root (`Source/Labcraft/Private/Tests/`)
- Visual/Feel and UI stories have retained screenshots in `production/qa/evidence/`
