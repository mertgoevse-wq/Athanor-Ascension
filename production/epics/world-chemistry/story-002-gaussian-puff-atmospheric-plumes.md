# Story 002: Volumetric 3D Gaussian Puff Atmospheric Plume Dispersion

> **Epic**: World Chemistry & Environmental Reactions
> **Type**: Integration
> **Status**: Complete
> **Estimate**: 2.0 days
> **ADR**: ADR-0006

## Context

Toxic vapors ($NO_2, Cl_2, NH_3, SO_2$) released from runaway reactions or boiling vessels must disperse volumetrically through the air, advecting along indoor draft corridors and diluting via laboratory HVAC scrubbers.

## Acceptance Criteria

1. `UEnvironmentalPlumeManager` world subsystem tracks multiple concurrent toxic gas puffs (`FAtmosphericGasPuff`).
2. Dispersion follows 3D Gaussian puff kernel: $C(r, t) = \frac{Q}{(2\pi)^{1.5} \sigma^3} \exp\left(-\frac{r^2}{2\sigma^2}\right)$ with time-dependent eddy diffusion $\sigma(t) = \sqrt{\sigma_0^2 + 2 D t}$.
3. Ambient HVAC ventilation dilutes active puffs exponentially according to $\exp(-\lambda_{hvac} \Delta t)$ where $\lambda_{hvac} = \text{ACH} / 3600$.
4. `SampleConcentrationPPM` converts molar density ($\text{mol/m}^3$) to parts-per-million at $298.15\,\text{K}$ and triggers `OnToxicThresholdExceeded` for toxic concentrations ($> 5.0\,\text{PPM}$).
5. Expired or fully dissipated puffs ($M < 10^{-4}\,\text{mol}$) are purged automatically.

## Test Evidence

Automated integration test suite in `Source/Labcraft/Private/Tests/EnvironmentalPlumeDispersionTest.cpp`:
- `FEnvironmentalPlumeReleaseAndDispersionTest`
- `FEnvironmentalPlumeAdvectionAndHVACTest`
- `FEnvironmentalPlumeClearTest`
