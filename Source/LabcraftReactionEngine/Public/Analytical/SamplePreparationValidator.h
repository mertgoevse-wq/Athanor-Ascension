// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Analytical/AnalyticalInstrumentTypes.h"

/**
 * Validates sample physical preparation constraints, container compatibility,
 * deuterated solvent requirements for NMR, and minimum volume limits.
 */
class LABCRAFTREACTIONENGINE_API FSamplePreparationValidator
{
public:
	/**
	 * Full validation suite against instrument physics. Returns EMatrixCompatibility code
	 * and human-readable diagnostic message.
	 */
	static EMatrixCompatibility ValidateSample(
		const FAnalyticalSample& Sample,
		EInstrumentFamily Family,
		FString& OutErrorMessage);

	/**
	 * Checks if a solvent string designates a deuterated NMR solvent (e.g. CDCl3, DMSO-d6).
	 */
	static bool IsSolventDeuterated(const FString& Solvent);

	/**
	 * Returns true if the physical container matches the instrument sample chamber design.
	 */
	static bool IsContainerCompatible(EContainerType Container, EInstrumentFamily Family);

	/**
	 * Returns the minimum required volume (mL) for an instrument family.
	 */
	static double GetMinimumVolumeMl(EInstrumentFamily Family);

	/**
	 * Checks if solvent possesses an optical cutoff below the probe wavelength.
	 */
	static bool IsSolventOpticallyTransparent(const FString& Solvent, double WavelengthNm = 254.0);
};
