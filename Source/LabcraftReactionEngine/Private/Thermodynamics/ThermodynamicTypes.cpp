// Copyright Epic Games, Inc. All Rights Reserved.

#include "Thermodynamics/ThermodynamicTypes.h"
#include "Thermodynamics/AnalyticalTypes.h"

FBlueprintChemicalSpectrumData FChemicalSpectrumData::ToBlueprintType() const
{
	return FBlueprintChemicalSpectrumData(*this);
}