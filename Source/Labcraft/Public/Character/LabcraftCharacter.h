// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "LabcraftCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class ULabcraftCharacterAttributes;
class ULabcraftInventoryComponent;
class UAbilitySystemComponent;

/**
 * ALabcraftCharacter - Player character for Labcraft
 * Third-person character with GAS attributes and inventory component
 * Implements IAbilitySystemInterface for Gameplay Ability System integration
 */
UCLASS()
class LABCRAFT_API ALabcraftCharacter : public ACharacter, public IAbilitySystemInterface
{
    GENERATED_BODY()

public:
    ALabcraftCharacter();

    /** Ability System Component for GAS */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|GAS", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

    /** GAS AttributeSet component for RPG progression */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|Attributes", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<ULabcraftCharacterAttributes> CharacterAttributes;

    /** Inventory component for equipment and chemical management */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|Inventory", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<ULabcraftInventoryComponent> InventoryComponent;

    /** Spring arm for third-person camera */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USpringArmComponent> CameraSpringArm;

    /** Camera component */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UCameraComponent> FollowCamera;

    /** Mouse look sensitivity */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (ClampMin = "0.1", ClampMax = "10.0"))
    float LookSensitivity;

    // Movement configuration (data-driven per coding standards)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "2000.0"))
    float BaseMaxWalkSpeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "2000.0"))
    float BaseJumpZVelocity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float BaseAirControl;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float BaseMinAnalogWalkSpeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "5000.0"))
    float BaseBrakingDecelerationWalking;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "5000.0"))
    float BaseBrakingDecelerationFalling;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "1000.0"))
    float BaseRotationRateYaw;

protected:
    virtual void BeginPlay() override;

public:
    // IAbilitySystemInterface implementation
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    /** Get the spring arm component */
    FORCEINLINE USpringArmComponent* GetCameraSpringArm() const { return CameraSpringArm; }

    /** Get the camera component */
    FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }

    /** Get the character attributes component */
    FORCEINLINE ULabcraftCharacterAttributes* GetCharacterAttributes() const { return CharacterAttributes; }

    /** Get the inventory component */
    FORCEINLINE ULabcraftInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }
};