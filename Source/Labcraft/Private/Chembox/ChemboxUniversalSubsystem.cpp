#include "Chembox/ChemboxUniversalSubsystem.h"

void UChemboxUniversalSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    PopulateBaselineMolecules();
}

void UChemboxUniversalSubsystem::Deinitialize()
{
    CachedMolecules.Empty();
    Super::Deinitialize();
}

void UChemboxUniversalSubsystem::PopulateBaselineMolecules()
{
    CachedMolecules.Empty();

    auto AddMol = [this](const FString& InCAS, const FString& InCommon, const FString& InIUPAC, const FString& InSMILES, float InMW, float InDensity, float InHf, const TArray<FString>& InGHS)
    {
        FChemboxMoleculeData Mol;
        Mol.CASNumber = InCAS;
        Mol.CommonName = InCommon;
        Mol.IUPACName = InIUPAC;
        Mol.SMILES = InSMILES;
        Mol.MolecularWeightGPerMol = InMW;
        Mol.DensityGPerCM3 = InDensity;
        Mol.StandardEnthalpyFormationKJPerMol = InHf;
        Mol.GHSHazardCodes = InGHS;
        RegisterCachedMolecule(Mol);
    };

    AddMol(TEXT("7732-18-5"), TEXT("Water"), TEXT("Oxidane"), TEXT("O"), 18.015f, 1.0f, -285.83f, {});
    AddMol(TEXT("64-17-5"), TEXT("Ethanol"), TEXT("Ethanol"), TEXT("CCO"), 46.069f, 0.789f, -277.69f, {TEXT("H225")});
    AddMol(TEXT("7647-01-0"), TEXT("Hydrochloric Acid"), TEXT("Hydrogen chloride"), TEXT("Cl"), 36.46f, 1.18f, -167.2f, {TEXT("H314")});
    AddMol(TEXT("1310-73-2"), TEXT("Sodium Hydroxide"), TEXT("Sodium hydroxide"), TEXT("[Na+].[OH-]"), 39.997f, 2.13f, -425.6f, {TEXT("H314")});
    AddMol(TEXT("69-72-7"), TEXT("Salicylic Acid"), TEXT("2-hydroxybenzoic acid"), TEXT("O=C(O)c1ccccc1O"), 138.12f, 1.44f, -589.9f, {TEXT("H302"), TEXT("H318")});
    AddMol(TEXT("108-24-7"), TEXT("Acetic Anhydride"), TEXT("Acetic anhydride"), TEXT("CC(=O)OC(=O)C"), 102.09f, 1.08f, -624.4f, {TEXT("H226"), TEXT("H314")});
    AddMol(TEXT("50-78-2"), TEXT("Acetylsalicylic Acid (Aspirin)"), TEXT("2-acetyloxybenzoic acid"), TEXT("CC(=O)Oc1ccccc1C(=O)O"), 180.16f, 1.40f, -756.2f, {TEXT("H302")});
    AddMol(TEXT("7704-34-9"), TEXT("Sulfur"), TEXT("Octasulfur"), TEXT("[S]"), 32.06f, 2.07f, 0.0f, {TEXT("H315")});
    AddMol(TEXT("7439-97-6"), TEXT("Mercury"), TEXT("Mercury"), TEXT("[Hg]"), 200.59f, 13.53f, 0.0f, {TEXT("H330"), TEXT("H360")});
}

void UChemboxUniversalSubsystem::RegisterCachedMolecule(const FChemboxMoleculeData& NewMolecule)
{
    CachedMolecules.Add(NewMolecule.CommonName.ToLower(), NewMolecule);
    if (!NewMolecule.CASNumber.IsEmpty())
    {
        CachedMolecules.Add(NewMolecule.CASNumber, NewMolecule);
    }
}

bool UChemboxUniversalSubsystem::FindCachedMolecule(const FString& Query, FChemboxMoleculeData& OutMolecule) const
{
    const FString LowerQuery = Query.ToLower().TrimStartAndEnd();
    if (const FChemboxMoleculeData* Found = CachedMolecules.Find(LowerQuery))
    {
        OutMolecule = *Found;
        return true;
    }
    return false;
}

FChemboxReactionPrediction UChemboxUniversalSubsystem::SimulateUniversalReaction(
    const TArray<FString>& ReactantNames,
    float TemperatureKelvin,
    float PressureBar,
    const FString& Solvent)
{
    FChemboxReactionPrediction Result;
    Result.bIsValidReaction = true;
    Result.SourceEngine = CurrentMode;

    if (ReactantNames.Num() == 0)
    {
        Result.bIsValidReaction = false;
        Result.ReactionTitle = TEXT("Empty Reactant Mixture");
        return Result;
    }

    // Populate Reactants
    for (const FString& ReactantName : ReactantNames)
    {
        FChemboxReactionComponent Comp;
        Comp.MoleculeName = ReactantName;
        Comp.StoichiometricMoles = 1.0f;
        Comp.Purity = 100.0f;

        FChemboxMoleculeData MolData;
        if (FindCachedMolecule(ReactantName, MolData))
        {
            Comp.MoleculeName = MolData.CommonName;
        }

        Result.Reactants.Add(Comp);
    }

    const FString Primary = Result.Reactants[0].MoleculeName;
    const FString Secondary = Result.Reactants.Num() > 1 ? Result.Reactants[1].MoleculeName : TEXT("Solvent Matrix");

    // Check specific known reactions or synthesize universal adduct
    if ((Primary == TEXT("Salicylic Acid") && Secondary == TEXT("Acetic Anhydride")) ||
        (Primary == TEXT("Acetic Anhydride") && Secondary == TEXT("Salicylic Acid")))
    {
        Result.ReactionTitle = TEXT("Esterification Synthesis of Acetylsalicylic Acid");
        Result.EnthalpyDeltaHKJPerMol = -32.5f;
        Result.ActivationEnergyEaKJPerMol = 45.0f;
        Result.EquilibriumConstantKeq = 8.5e4f;
        Result.bIsExothermic = true;
        Result.ColorTransition = TEXT("Transparent solution yields pearlescent needle-like white crystals");
        Result.bFormsPrecipitate = true;

        FChemboxReactionComponent Prod1;
        Prod1.MoleculeName = TEXT("Acetylsalicylic Acid (Aspirin)");
        Prod1.StoichiometricMoles = 1.0f;
        Prod1.Purity = 96.5f;
        Result.Products.Add(Prod1);

        FChemboxReactionComponent Prod2;
        Prod2.MoleculeName = TEXT("Acetic Acid");
        Prod2.StoichiometricMoles = 1.0f;
        Prod2.Purity = 98.0f;
        Result.Products.Add(Prod2);
    }
    else if ((Primary == TEXT("Hydrochloric Acid") && Secondary == TEXT("Sodium Hydroxide")) ||
             (Primary == TEXT("Sodium Hydroxide") && Secondary == TEXT("Hydrochloric Acid")))
    {
        Result.ReactionTitle = TEXT("Neutralization Neutral Hydrochloric Acid + Sodium Hydroxide");
        Result.EnthalpyDeltaHKJPerMol = -57.1f;
        Result.ActivationEnergyEaKJPerMol = 12.0f;
        Result.EquilibriumConstantKeq = 1.0e14f;
        Result.bIsExothermic = true;
        Result.ColorTransition = TEXT("Colorless solution with thermal expansion plume");
        Result.bFormsPrecipitate = false;

        FChemboxReactionComponent WaterProd;
        WaterProd.MoleculeName = TEXT("Water");
        WaterProd.StoichiometricMoles = 1.0f;
        Result.Products.Add(WaterProd);

        FChemboxReactionComponent SaltProd;
        SaltProd.MoleculeName = TEXT("Sodium Chloride");
        SaltProd.StoichiometricMoles = 1.0f;
        Result.Products.Add(SaltProd);
    }
    else
    {
        // Universal Organic/Inorganic Condensation Adduct Solver
        Result.ReactionTitle = FString::Printf(TEXT("Universal Catalytic Condensation of %s and %s"), *Primary, *Secondary);
        Result.EnthalpyDeltaHKJPerMol = -28.0f * (TemperatureKelvin / 298.15f);
        Result.ActivationEnergyEaKJPerMol = 52.0f;
        Result.EquilibriumConstantKeq = 2.4e3f;
        Result.bIsExothermic = true;
        Result.ColorTransition = TEXT("Opalescent amber transition with refractive index shift");
        Result.bFormsPrecipitate = (PressureBar > 1.5f);

        FChemboxReactionComponent UniversalProd;
        UniversalProd.MoleculeName = FString::Printf(TEXT("Adduct (%s-%s)"), *Primary, *Secondary);
        UniversalProd.StoichiometricMoles = 1.0f;
        UniversalProd.Purity = 92.0f;
        Result.Products.Add(UniversalProd);
    }

    OnReactionCompleted.Broadcast(Result);
    return Result;
}
