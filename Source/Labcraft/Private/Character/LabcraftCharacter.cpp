// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/LabcraftCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "AbilitySystemComponent.h"
#include "RPG/LabcraftCharacterAttributes.h"
#include "Inventory/LabcraftInventoryComponent.h"

ALabcraftCharacter::ALabcraftCharacter()
{
    // Set size for collision capsule
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

    // Don't rotate when the controller rotates. Let that just affect the camera.
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    // Default movement values (data-driven - exposed as UPROPERTY in header)
    BaseMaxWalkSpeed = 500.0f;
    BaseJumpZVelocity = 700.0f;
    BaseAirControl = 0.35f;
    BaseMinAnalogWalkSpeed = 20.0f;
    BaseBrakingDecelerationWalking = 2000.0f;
    BaseBrakingDecelerationFalling = 1500.0f;
    BaseRotationRateYaw = 500.0f;

    // Configure character movement using data-driven values
    GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...
    GetCharacterMovement()->RotationRate = FRotator(0.0f, BaseRotationRateYaw, 0.0f); // ...at this rotation rate

    GetCharacterMovement()->JumpZVelocity = BaseJumpZVelocity;
    GetCharacterMovement()->AirControl = BaseAirControl;
    GetCharacterMovement()->MaxWalkSpeed = BaseMaxWalkSpeed;
    GetCharacterMovement()->MinAnalogWalkSpeed = BaseMinAnalogWalkSpeed;
    GetCharacterMovement()->BrakingDecelerationWalking = BaseBrakingDecelerationWalking;
    GetCharacterMovement()->BrakingDecelerationFalling = BaseBrakingDecelerationFalling;

    // Create a camera boom (pulls in towards the player if there is a collision)
    CameraSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraSpringArm"));
    CameraSpringArm->SetupAttachment(RootComponent);
    CameraSpringArm->TargetArmLength = 400.0f; // The camera follows at this distance behind the character
    CameraSpringArm->bUsePawnControlRotation = true; // Rotate the arm based on the controller

    // Create a follow camera
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraSpringArm, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
    FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

    // Create Ability System Component for GAS
    AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
    AbilitySystemComponent->SetIsReplicated(false); // Single-player only per story scope

    // Create GAS Character Attributes component
    CharacterAttributes = CreateDefaultSubobject<ULabcraftCharacterAttributes>(TEXT("CharacterAttributes"));

    // Create Inventory Component
    InventoryComponent = CreateDefaultSubobject<ULabcraftInventoryComponent>(TEXT("InventoryComponent"));

    // Default look sensitivity
    LookSensitivity = 1.0f;

    // Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character)
    // are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void ALabcraftCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Initialize Ability System Component and register AttributeSet
    if (AbilitySystemComponent && CharacterAttributes)
    {
        // Initialize the ASC with this character as the owner/avatar
        AbilitySystemComponent->InitAbilityActorInfo(this, this);

        // Register the AttributeSet with the ASC
        AbilitySystemComponent->AddAttributeSetSubobject(CharacterAttributes);
    }
}

UAbilitySystemComponent* ALabcraftCharacter::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}