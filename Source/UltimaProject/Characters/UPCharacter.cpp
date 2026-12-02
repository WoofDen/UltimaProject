// Fill out your copyright notice in the Description page of Project Settings.

#include "UPCharacter.h"
#include "Components/ArrowComponent.h"
#include "Net/UnrealNetwork.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Items/Containers/Components/InventoryComponent.h"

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
	case EContainerNamedSlot::MainItemContainer:
	case EContainerNamedSlot::AnyItemContainer:
		return InventoryComponent;
	default:
		return nullptr;
	}
}

UStorageSettingsDataAsset* AUPCharacter::GetStorageSettingsDataAsset() const
{
	return PlayerStorageSettings;	
}

bool AUPCharacter::IsStorageAccessible(const AController* Instigator) const
{
	return Instigator && Instigator == GetController();	
}

void AUPCharacter::InitializeInventory()
{
	NULLCHECK(PlayerStorageSettings);

	const FContainerSettings* InventorySettingsPtr = PlayerStorageSettings->Containers.Find(EContainerNamedSlot::MainItemContainer);

	NULLCHECK_LOG(InventorySettingsPtr, Error, "No MainContainer found");

	const UClass* InventoryClass = IsValid(InventorySettingsPtr->ContainerComponentClass)
		                               ? *InventorySettingsPtr->ContainerComponentClass
		                               : UInventoryComponent::StaticClass();

	InventoryComponent = NewObject<UInventoryComponent>(this, InventoryClass, *InventorySettingsPtr->ContainerComponentName);
	InventoryComponent->InitializeSettings(*InventorySettingsPtr);
	InventoryComponent->SetNetAddressable(); // Map server component to client component on replication

	if (HasAuthority())
	{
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
