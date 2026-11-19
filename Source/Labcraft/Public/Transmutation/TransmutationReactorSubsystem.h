// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Transmutation/TransmutationReactorTypes.h"
#include "TransmutationReactorSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTransmutationCompleted, float, GoldYieldGrams, float, SlagYieldGrams);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTransmutationBreached);

/**
 * GameInstance Subsystem managing high-energy elemental transmutation reactors.
 */
UCLASS()
class LABCRAFT_API UTransmutationReactorSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * Initiates a new transmutation cycle with the specified recipe and environmental multipliers.
	 */
	UFUNCTION(BlueprintCallable, Category = "Transmutation")
	bool InitiateTransmutation(
		const FTransmutationRecipe& Recipe,
		float AstralMultiplier = 1.0f,
		float AlkahestPurity = 1.0f);

	/**
	 * Ticks the internal thermal, kinetic, and containment processes.
	 */
	UFUNCTION(BlueprintCallable, Category = "Transmutation")
	void TickReactorSimulation(float DeltaTime);

	/**
	 * Sets the containment field strength on the active Alkahest vessel.
	 */
	UFUNCTION(BlueprintCallable, Category = "Transmutation")
	void SetContainmentField(float NewStrength);

	/**
	 * Supplies thermal heating power to the core.
	 */
	UFUNCTION(BlueprintCallable, Category = "Transmutation")
	void InjectThermalPower(float Kilowatts, float DeltaTime);

	/**
	 * Supplies raw distilled Anima energy to the reactor core.
	 */
	UFUNCTION(BlueprintCallable, Category = "Transmutation")
	void SupplyAnimaPower(float Kilojoules);

	/**
	 * Aborts or quenches an active cycle into cold safe shutdown.
	 */
	UFUNCTION(BlueprintCallable, Category = "Transmutation")
	void EmergencyQuench();

	UFUNCTION(BlueprintPure, Category = "Transmutation")
	FTransmutationReactorTelemetry GetTelemetry() const { return Telemetry; }

	UFUNCTION(BlueprintPure, Category = "Transmutation")
	FAlkahestVesselState GetVesselState() const { return VesselState; }

	UFUNCTION(BlueprintPure, Category = "Transmutation")
	float GetTotalTransmutedGoldGrams() const { return LifetimeTransmutedGoldGrams; }

	UPROPERTY(BlueprintAssignable, Category = "Transmutation")
	FOnTransmutationCompleted OnTransmutationCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Transmutation")
	FOnTransmutationBreached OnTransmutationBreached;

private:
	FTransmutationReactorTelemetry Telemetry;
	FTransmutationRecipe ActiveRecipe;
	FAlkahestVesselState VesselState;

	float CurrentAstralFactor = 1.0f;
	float CurrentAlkahestPurityFactor = 1.0f;
	float LifetimeTransmutedGoldGrams = 0.0f;
	float StateElapsedTime = 0.0f;
};
