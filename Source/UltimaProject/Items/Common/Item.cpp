#include "Item.h"
#include "Net/UnrealNetwork.h"
#include "ItemFactoryHelper.h"
#include "TimerManager.h"
#include "UltimaProject/Common/Globals.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/World/HeartbeatSystem/HeartbeatItemProcessor.h"

AItem::AItem()
{
	PrimaryActorTick.bCanEverTick = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>("SphereCollisionComponent");
	SetRootComponent(SphereComponent);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionObjectType(ECC_WorldDynamic);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	SphereComponent->SetCollisionResponseToChannel(ECC_InteractableChannel, ECR_Block);

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>("StaticMeshComponent");
	StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StaticMeshComponent->SetupAttachment(RootComponent);

	HoverWidget = CreateDefaultSubobject<UWidgetComponent>("HoverWidgetComponent");
	HoverWidget->SetVisibility(false);
	HoverWidget->SetupAttachment(RootComponent);
	HoverWidget->SetCastShadow(false);

	bReplicates = true;
	bReplicateUsingRegisteredSubObjectList = true;

	ItemData.InstanceData.Amount = 1;
}

void AItem::RemoveFromWorld()
{
	if (!ensureAlways(HasAuthority()))
	{
		return;
	}

	Destroy();
}

bool AItem::SetItemData(FItemData&& NewData)
{
	// It should be could once after actor creation (so far)
	const bool bWasInitialized = HasActorBegunPlay() || ItemData.IsValid();
	ensureAlways(!bWasInitialized);

	if (bWasInitialized)
	{
		return false;
	}

	ItemData = NewData;

	BuildWorldItem();

	return true;
}

void AItem::BuildWorldItem()
{
	NULLCHECK(StaticMeshComponent);

	const UItemDataAsset* ItemDataAsset = ItemData.GetStaticData();
	NULLCHECK_LOG(ItemDataAsset, Error, "Failed to initialize static data");

	ItemData.ResetCache();

	// Visual overrides
	if (UStaticMesh* Mesh = ItemDataAsset->WorldMesh.LoadSynchronous())
	{
		StaticMeshComponent->SetStaticMesh(Mesh);

		if (ItemDataAsset->bOverrideWorldTransform)
		{
			StaticMeshComponent->SetRelativeTransform(ItemDataAsset->WorldMeshTransform);
		}

		// Setup mesh native materials
		const auto Materials = Mesh->GetStaticMaterials();
		for (int32 i = 0; i < Materials.Num(); i++)
		{
			StaticMeshComponent->SetMaterial(0, Materials[i].MaterialInterface);
		}

		// Setup override materials
		for (int32 i = 0; i < ItemDataAsset->OverrideMaterials.Num(); i++)
		{
			if (ItemDataAsset->OverrideMaterials[i])
			{
				StaticMeshComponent->SetMaterial(i, ItemDataAsset->OverrideMaterials[i]);
			}
		}
	}
}

void AItem::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

void AItem::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		IHeartbeatInterface::Register();
	}

	// Validate DA
	if (const UItemDataAsset* DataAsset = ItemData.GetStaticData())
	{
		// Destroy actor if DA class was changed
		if (DataAsset->ActorClass != GetClass())
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Actor item mismatch - item %s is a child of %s, expected %s"), *GetActorNameOrLabel(),
				GetClass() ? *GetClass()->GetName() : TEXT_EMPTY,
				DataAsset->ActorClass ? *DataAsset->ActorClass->GetName() : TEXT_EMPTY
			);

			Destroy();
		}
		else
		{
			BuildWorldItem();
		}
	}
	else if (HasAuthority())
	{
		// Sometimes ItemData isn't ready on BeginPlay
		// Initialization will happen on OnRep_ItemData
		UE_LOG(LogTemp, Warning, TEXT("Actor item %s missing item data asset"), *GetActorNameOrLabel());

		Destroy();
	}
}

void AItem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		IHeartbeatInterface::Unregister();
	}

	Super::EndPlay(EndPlayReason);
}

void AItem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Initialize ItemDefault
	if (ItemData.IsValid())
	{
		BuildWorldItem();
	}
	// TODO add an invalid item visuals to highlight the invalid actor
}

#if WITH_EDITOR
void AItem::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName MemberName = PropertyChangedEvent.MemberProperty ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	// Only when the data asset reference changes, so manual edits to Properties aren't overwritten
	if (MemberName == GET_MEMBER_NAME_CHECKED(AItem, ItemData)
		&& PropertyName == GET_MEMBER_NAME_CHECKED(FItemDataDefinition, StaticDataSoftPtr))
	{
		CopyDefaultPropertiesFromStaticData();
	}
}

void AItem::CopyDefaultPropertiesFromStaticData()
{
	if (const UItemDataAsset* DataAsset = ItemData.GetStaticData())
	{
		ItemData.InstanceData.Properties = DataAsset->DefaultProperties;
	}
}
#endif

void AItem::OnRep_ItemData(FItemData PrevValue)
{
	if (PrevValue.GetStaticData() == nullptr)
	{
		// Late client initialization
		BuildWorldItem();
	}

	OnItemDataChanged();
}

void AItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AItem, ItemData);
}

void AItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

bool AItem::Heartbeat_Implementation(int64 CurrentTime, int32 TimePassed)
{
	check(HasAuthority());
	IS_VALID_RETURN(ItemData.StaticData, false);

	auto ProcessorClass = ItemData.StaticData->HeartbeatProcessorClass;
	NULLCHECK_RETURN(ProcessorClass, false);

	UHeartbeatItemProcessor* ProcessorInstance = UHeartbeatItemProcessor::GetInstance(ProcessorClass);
	NULLCHECK_RETURN(ProcessorInstance, false);

	return ProcessorInstance->ProcessHeartbeat(this, CurrentTime, TimePassed);
}
