// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/MassSpectrometryModel.h"
#include "Misc/Char.h"

void FMassSpectrometryModel::ParseFormulaElements(const FString& Formula, TMap<FString, int32>& OutElementCounts)
{
	OutElementCounts.Empty();
	const int32 Length = Formula.Len();
	int32 Index = 0;

	while (Index < Length)
	{
		if (!FChar::IsUpper(Formula[Index]))
		{
			Index++;
			continue;
		}

		FString Element;
		Element.AppendChar(Formula[Index]);
		Index++;

		if (Index < Length && FChar::IsLower(Formula[Index]))
		{
			Element.AppendChar(Formula[Index]);
			Index++;
		}

		FString CountStr;
		while (Index < Length && FChar::IsDigit(Formula[Index]))
		{
			CountStr.AppendChar(Formula[Index]);
			Index++;
		}

		const int32 Count = CountStr.IsEmpty() ? 1 : FCString::Atoi(*CountStr);
		OutElementCounts.FindOrAdd(Element) += Count;
	}
}

double FMassSpectrometryModel::CalculateAccurateMonoisotopicMass(const FString& Formula, int32 AdductCharge, bool bIsRadicalCation)
{
	TMap<FString, int32> Elements;
	ParseFormulaElements(Formula, Elements);

	double NeutralMass = 0.0;
	for (const auto& Pair : Elements)
	{
		const FString& Symbol = Pair.Key;
		const int32 Count = Pair.Value;

		if (Symbol.Equals(TEXT("H"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_1H;
		}
		else if (Symbol.Equals(TEXT("C"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_12C;
		}
		else if (Symbol.Equals(TEXT("N"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_14N;
		}
		else if (Symbol.Equals(TEXT("O"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_16O;
		}
		else if (Symbol.Equals(TEXT("P"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_31P;
		}
		else if (Symbol.Equals(TEXT("S"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_32S;
		}
		else if (Symbol.Equals(TEXT("Cl"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_35CL;
		}
		else if (Symbol.Equals(TEXT("Br"), ESearchCase::IgnoreCase))
		{
			NeutralMass += Count * MASS_79BR;
		}
		else
		{
			// Generic fallback mass
			NeutralMass += Count * 12.0;
		}
	}

	if (bIsRadicalCation && AdductCharge == 1)
	{
		// [M]+. molecular radical cation (electron removed)
		return NeutralMass - MASS_ELECTRON;
	}

	if (AdductCharge == 1)
	{
		// [M+H]+ protonated ion: add proton (1H atom - electron)
		return NeutralMass + MASS_1H - MASS_ELECTRON;
	}
	else if (AdductCharge == -1)
	{
		// [M-H]- deprotonated ion: subtract proton
		return NeutralMass - MASS_1H + MASS_ELECTRON;
	}

	return NeutralMass;
}

double FMassSpectrometryModel::CalculatePpmError(double ObservedMass, double TheoreticalMass)
{
	if (TheoreticalMass <= 0.0)
	{
		return 0.0;
	}
	return (FMath::Abs(ObservedMass - TheoreticalMass) / TheoreticalMass) * 1.0e6;
}

bool FMassSpectrometryModel::IsAccurateMassMatch(double ObservedMass, double TheoreticalMass, double TolerancePpm)
{
	return CalculatePpmError(ObservedMass, TheoreticalMass) <= TolerancePpm;
}

FMassSpectrum FMassSpectrometryModel::SimulateEIMassSpectrum(const FString& CompoundId, double IonEnergyEv)
{
	FMassSpectrum Spectrum;
	Spectrum.CompoundId = CompoundId;
	Spectrum.IonizationMode = EIonizationMode::ElectronIonization_70eV;
	Spectrum.bIsHighResolution = false;
	Spectrum.MassResolution = 1500.0; // Standard unit-mass quadrupole

	TArray<FMassSpecPeak>& P = Spectrum.Peaks;

	if (CompoundId.Contains(TEXT("Ethyl Acetate")) || CompoundId.Contains(TEXT("C4H8O2")))
	{
		Spectrum.PrecursorMz = 88.05;
		Spectrum.BasePeakMz = 43.02;

		P.Add(FMassSpecPeak(88.05, 16.0, TEXT("[M]+."), 88.0524));
		P.Add(FMassSpecPeak(73.03, 12.0, TEXT("[M-CH3]+ (alpha-cleavage)"), 73.0290));
		P.Add(FMassSpecPeak(61.03, 8.0, TEXT("[CH3C(OH)2]+ (McLafferty)"), 61.0290));
		P.Add(FMassSpecPeak(45.03, 18.0, TEXT("[OCH2CH3]+"), 45.0340));
		P.Add(FMassSpecPeak(43.02, 100.0, TEXT("[CH3CO]+ (base peak)"), 43.0184));
		P.Add(FMassSpecPeak(29.04, 28.0, TEXT("[CH2CH3]+"), 29.0391));
		P.Add(FMassSpecPeak(15.02, 6.0, TEXT("[CH3]+"), 15.0235));
	}
	else if (CompoundId.Contains(TEXT("Aspirin")) || CompoundId.Contains(TEXT("Acetylsalicylic")) || CompoundId.Contains(TEXT("C9H8O4")))
	{
		Spectrum.PrecursorMz = 180.04;
		Spectrum.BasePeakMz = 120.02;

		P.Add(FMassSpecPeak(180.04, 2.0, TEXT("[M]+."), 180.0423));
		P.Add(FMassSpecPeak(163.04, 4.0, TEXT("[M-OH]+"), 163.0395));
		P.Add(FMassSpecPeak(138.03, 62.0, TEXT("[Salicylic Acid]+. (loss of ketene)"), 138.0317));
		P.Add(FMassSpecPeak(121.03, 45.0, TEXT("[C7H5O2]+"), 121.0290));
		P.Add(FMassSpecPeak(120.02, 100.0, TEXT("[C7H4O2]+. (base peak)"), 120.0211));
		P.Add(FMassSpecPeak(92.03, 30.0, TEXT("[C6H4O]+. (loss of CO)"), 92.0262));
		P.Add(FMassSpecPeak(77.04, 35.0, TEXT("[C6H5]+ phenyl"), 77.0391));
		P.Add(FMassSpecPeak(43.02, 42.0, TEXT("[CH3CO]+ acetyl"), 43.0184));
	}
	else if (CompoundId.Contains(TEXT("Toluene")) || CompoundId.Contains(TEXT("C7H8")))
	{
		Spectrum.PrecursorMz = 92.06;
		Spectrum.BasePeakMz = 91.05;

		P.Add(FMassSpecPeak(92.06, 75.0, TEXT("[M]+."), 92.0626));
		P.Add(FMassSpecPeak(91.05, 100.0, TEXT("[C7H7]+ Tropylium (base peak)"), 91.0548));
		P.Add(FMassSpecPeak(65.04, 15.0, TEXT("[C5H5]+ (loss of C2H2)"), 65.0391));
		P.Add(FMassSpecPeak(51.02, 8.0, TEXT("[C4H3]+"), 51.0235));
		P.Add(FMassSpecPeak(39.02, 16.0, TEXT("[C3H3]+"), 39.0235));
	}
	else
	{
		// Generic procedural fragmentation profile
		Spectrum.PrecursorMz = 100.0;
		Spectrum.BasePeakMz = 43.0;
		P.Add(FMassSpecPeak(100.0, 20.0, TEXT("[M]+.")));
		P.Add(FMassSpecPeak(85.0, 35.0, TEXT("[M-15]+")));
		P.Add(FMassSpecPeak(57.0, 60.0, TEXT("[C4H9]+")));
		P.Add(FMassSpecPeak(43.0, 100.0, TEXT("[C3H7]+ (base peak)")));
		P.Add(FMassSpecPeak(29.0, 45.0, TEXT("[C2H5]+")));
	}

	// Synthesize continuous Gaussian profile across m/z range
	Spectrum.MzMin = 10.0;
	Spectrum.MzMax = Spectrum.PrecursorMz + 20.0;
	const int32 NumPoints = 1000;
	Spectrum.ProfileIntensity.SetNumZeroed(NumPoints);

	const double Step = (Spectrum.MzMax - Spectrum.MzMin) / static_cast<double>(NumPoints - 1);
	const double PeakSigma = 0.25; // Quadrupole resolution FWHM ~ 0.6 Da

	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double CurrentMz = Spectrum.MzMin + (i * Step);
		double TotalIntensity = 0.0;

		for (const FMassSpecPeak& Peak : P)
		{
			const double Diff = (CurrentMz - Peak.MassToCharge) / PeakSigma;
			TotalIntensity += Peak.RelativeAbundance * FMath::Exp(-0.5 * Diff * Diff);
		}
		Spectrum.ProfileIntensity[i] = static_cast<float>(TotalIntensity);
	}

	return Spectrum;
}

FMassSpectrum FMassSpectrometryModel::SimulateOrbitrapHRMS(const FString& Formula, double ConcentrationM, double CalibrationDriftPpm)
{
	FMassSpectrum Spectrum;
	Spectrum.CompoundId = Formula;
	Spectrum.IonizationMode = EIonizationMode::Electrospray_Positive;
	Spectrum.bIsHighResolution = true;
	Spectrum.MassResolution = 100000.0; // Orbitrap resolution

	TMap<FString, int32> ElementCounts;
	ParseFormulaElements(Formula, ElementCounts);

	const int32 NumCarbons = ElementCounts.FindRef(TEXT("C"));
	const int32 NumSulfurs = ElementCounts.FindRef(TEXT("S"));
	const int32 NumChlorines = ElementCounts.FindRef(TEXT("Cl"));
	const int32 NumBromines = ElementCounts.FindRef(TEXT("Br"));

	const double TheoreticalM0 = CalculateAccurateMonoisotopicMass(Formula, 1, false);
	const double DriftFactor = 1.0 + (CalibrationDriftPpm * 1.0e-6);
	const double ObservedM0 = TheoreticalM0 * DriftFactor;

	Spectrum.PrecursorMz = ObservedM0;
	Spectrum.BasePeakMz = ObservedM0;

	// 1. Monoisotopic peak [M+H]+
	Spectrum.Peaks.Add(FMassSpecPeak(ObservedM0, 100.0, TEXT("[M+H]+"), TheoreticalM0));

	// 2. M+1 peak (primarily 13C: ~1.1% per carbon atom, plus 15N ~0.37% per nitrogen)
	const double M1Abundance = FMath::Clamp(NumCarbons * 1.08 + (ElementCounts.FindRef(TEXT("N")) * 0.37), 0.1, 95.0);
	const double M1Exact = TheoreticalM0 + (MASS_13C - MASS_12C);
	Spectrum.Peaks.Add(FMassSpecPeak(M1Exact * DriftFactor, M1Abundance, TEXT("[M+H+1]+ (13C)"), M1Exact));

	// 3. M+2 peak (34S ~4.4%, 37Cl ~32.5%, 81Br ~97%)
	double M2Abundance = (NumCarbons * (NumCarbons - 1) * 0.5 * 0.011 * 0.011) * 100.0;
	if (NumSulfurs > 0)
	{
		M2Abundance += NumSulfurs * 4.43;
	}
	if (NumChlorines > 0)
	{
		M2Abundance += NumChlorines * 32.5;
	}
	if (NumBromines > 0)
	{
		M2Abundance += NumBromines * 97.3;
	}

	if (M2Abundance > 0.1)
	{
		const double M2Exact = TheoreticalM0 + 2.004;
		Spectrum.Peaks.Add(FMassSpecPeak(M2Exact * DriftFactor, M2Abundance, TEXT("[M+H+2]+"), M2Exact));
	}

	// 4. Sodium adduct [M+Na]+ (~15% abundance in ESI)
	const double SodiumExact = CalculateAccurateMonoisotopicMass(Formula, 0, false) + 22.989769 - MASS_ELECTRON;
	Spectrum.Peaks.Add(FMassSpecPeak(SodiumExact * DriftFactor, 15.0, TEXT("[M+Na]+"), SodiumExact));

	// Generate narrow Orbitrap profile
	Spectrum.MzMin = ObservedM0 - 2.0;
	Spectrum.MzMax = ObservedM0 + 25.0;
	const int32 NumPoints = 800;
	Spectrum.ProfileIntensity.SetNumZeroed(NumPoints);

	const double Step = (Spectrum.MzMax - Spectrum.MzMin) / static_cast<double>(NumPoints - 1);
	const double OrbitrapSigma = ObservedM0 / (Spectrum.MassResolution * 2.355);

	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double CurrentMz = Spectrum.MzMin + (i * Step);
		double TotalIntensity = 0.0;

		for (const FMassSpecPeak& Peak : Spectrum.Peaks)
		{
			const double Diff = (CurrentMz - Peak.MassToCharge) / OrbitrapSigma;
			TotalIntensity += Peak.RelativeAbundance * FMath::Exp(-0.5 * Diff * Diff);
		}
		Spectrum.ProfileIntensity[i] = static_cast<float>(TotalIntensity);
	}

	return Spectrum;
}

TArray<FHRMSCandidate> FMassSpectrometryModel::IdentifyFormulaCandidates(double ObservedMz, double TolerancePpm)
{
	TArray<FHRMSCandidate> Candidates;

	// Candidate empirical formula database
	static const TArray<FString> KnownFormulas = {
		TEXT("C16H19N3O4S"), // Target pharmaceutical / penicillin analog
		TEXT("C16H21N3O3S"),
		TEXT("C15H17N3O5S"),
		TEXT("C17H23NO4"),
		TEXT("C9H8O4"),      // Aspirin
		TEXT("C4H8O2"),      // Ethyl acetate
		TEXT("C7H8")         // Toluene
	};

	for (const FString& Formula : KnownFormulas)
	{
		const double TheoreticalMz = CalculateAccurateMonoisotopicMass(Formula, 1, false);
		const double ErrorPpm = CalculatePpmError(ObservedMz, TheoreticalMz);

		if (ErrorPpm <= TolerancePpm)
		{
			FHRMSCandidate Candidate;
			Candidate.ChemicalFormula = Formula;
			Candidate.TheoreticalMass = TheoreticalMz;
			Candidate.ObservedMass = ObservedMz;
			Candidate.ErrorPpm = ErrorPpm;
			Candidate.Score = FMath::Clamp(100.0 - (ErrorPpm * 25.0), 10.0, 100.0);
			Candidates.Add(Candidate);
		}
	}

	Candidates.Sort([](const FHRMSCandidate& A, const FHRMSCandidate& B) {
		return A.ErrorPpm < B.ErrorPpm;
	});

	return Candidates;
}

FString FMassSpectrometryModel::SerializeToStandardFormat(const FMassSpectrum& Spectrum, const FString& InstrumentId, const FString& OperatorName)
{
	FString Json;
	Json += TEXT("{\n");
	Json += FString::Printf(TEXT("  \"instrument_id\": \"%s\",\n"), *InstrumentId);
	Json += FString::Printf(TEXT("  \"operator\": \"%s\",\n"), *OperatorName);
	Json += FString::Printf(TEXT("  \"compound\": \"%s\",\n"), *Spectrum.CompoundId);
	Json += FString::Printf(TEXT("  \"ionization\": \"%s\",\n"), Spectrum.IonizationMode == EIonizationMode::ElectronIonization_70eV ? TEXT("EI_70eV") : TEXT("ESI_Positive"));
	Json += FString::Printf(TEXT("  \"precursor_mz\": %.5f,\n"), Spectrum.PrecursorMz);
	Json += FString::Printf(TEXT("  \"base_peak_mz\": %.5f,\n"), Spectrum.BasePeakMz);
	Json += FString::Printf(TEXT("  \"is_high_resolution\": %s,\n"), Spectrum.bIsHighResolution ? TEXT("true") : TEXT("false"));
	Json += FString::Printf(TEXT("  \"mass_resolution\": %.1f,\n"), Spectrum.MassResolution);
	Json += TEXT("  \"peaks\": [\n");

	for (int32 i = 0; i < Spectrum.Peaks.Num(); ++i)
	{
		const FMassSpecPeak& P = Spectrum.Peaks[i];
		Json += FString::Printf(TEXT("    {\"mz\": %.5f, \"abundance\": %.2f, \"assignment\": \"%s\"}%s\n"),
			P.MassToCharge, P.RelativeAbundance, *P.IonAssignment, (i + 1 < Spectrum.Peaks.Num()) ? TEXT(",") : TEXT(""));
	}

	Json += TEXT("  ]\n}");
	return Json;
}
