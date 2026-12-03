// Fill out your copyright notice in the Description page of Project Settings.

#include "UPCharacter.h"
#include "Components/ArrowComponent.h"
#include "Net/UnrealNetwork.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Items/Containers/Components/InventoryContainerComponent.h"

AUPPlayerController* AUPCharacter::GetPlayerController()
{
	if (PlayerController == nullptr)
	{
		// todo better way to do this
		AController* PawnController = const_cast<AController*>(GetController());
		PlayerController = Cast<AUPPlayerController>(PawnController);
		check(PlayerController);
	}

	return PlayerController;
}

void AUPCharacter::OnRep_InventoryComponent()
{
	// removing inventory after gameplay begin s not handled
	ensureAlways(!HasActorBegunPlay() || InventoryComponent);
	UpdateGameplayReadyState();
}

UContainerComponent* AUPCharacter::GetContainerComponent_Implementation(EContainerNamedSlot Slot) const
{
	switch (Slot)
	{
	case EContainerNamedSlot::MainContainer:
	case EContainerNamedSlot::MainItemContainer:
	case EContainerNamedSlot::AnyItemContainer:
		return InventoryComponent;
	default:
		return nullptr;
	}
}

TArray<UContainerComponent*> AUPCharacter::GetContainerComponents_Implementation()
{
	TArray<UContainerComponent*> Result;
	Result.Add(InventoryComponent);

	return Result;
}

const UStorageSettingsDataAsset* AUPCharacter::GetStorageSettingsDataAsset() const
{
	return PlayerStorageSettings;
}

bool AUPCharacter::IsStorageAccessible(const AController* AccessInstigator) const
{
	return AccessInstigator && AccessInstigator == GetController();
}

void AUPCharacter::InitializeInventory()
{
	NULLCHECK(PlayerStorageSettings);

	const FContainerSettings* InventorySettingsPtr = PlayerStorageSettings->GetContainerSettings(EContainerNamedSlot::AnyItemContainer);

	NULLCHECK_LOG(InventorySettingsPtr, Error, "No item container found for player's inventory");

	const UClass* InventoryClass = IsValid(InventorySettingsPtr->ContainerComponentClass)
		                               ? *InventorySettingsPtr->ContainerComponentClass
		                               : UInventoryContainerComponent::StaticClass();

	InventoryComponent = NewObject<UInventoryContainerComponent>(this, InventoryClass, *InventorySettingsPtr->ContainerComponentName);
	InventoryComponent->InitializeSettings(EContainerNamedSlot::MainContainer, *InventorySettingsPtr);
	InventoryComponent->SetNetAddressable(); // Map server component to client component on replication

	if (HasAuthority())
	{
		// Client copy is mapped by name (net addressable), only the server registers it for replication
		InventoryComponent->SetIsReplicated(true);
	}

	InventoryComponent->RegisterComponent();
}

// Sets default values
AUPCharacter::AUPCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	if (UArrowComponent* ArrowComp = GetArrowComponent())
	{
		ArrowComp->bHiddenInGame = false;
		ArrowComp->SetVisibility(true);
	}

	AutoPossessPlayer = EAutoReceiveInput::Player0;

	// setup camera
	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>("SpringArmComponent");
	CameraComponent = CreateDefaultSubobject<UCameraComponent>("CameraComponent");

	SpringArmComponent->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	CameraComponent->AttachToComponent(SpringArmComponent, FAttachmentTransformRules::KeepRelativeTransform,
	                                   SpringArmComponent->GetAttachSocketName());

	SpringArmComponent->TargetArmLength = 900.f;
	FRotator ArmRotator;
	ArmRotator.Pitch = -40.f;
	SpringArmComponent->SetWorldRotation(ArmRotator);
}

// Called when the game starts or when spawned
void AUPCharacter::BeginPlay()
{
	Super::BeginPlay();
	UpdateGameplayReadyState();
}

void AUPCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	InitializeInventory();
}

// Called to bind functionality to input
void AUPCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AUPCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AUPCharacter, InventoryComponent, COND_OwnerOnly);
}

void AUPCharacter::UpdateGameplayReadyState()
{
	// GameplayReady is designed to run after begin play
	ensureAlways(HasActorBegunPlay());

	if (bGameplayReadyStateBroadcasted)
	{
		return;
	}

	if (!InventoryComponent)
	{
		return;
	}

	OnGameplayReady();
	bGameplayReadyStateBroadcasted = true;
}
