// Fill out your copyright notice in the Description page of Project Settings.

// Game includes
#include "GameplayAbility_Interaction.h"
#include "UltimaProject/UI/InteractionProgressWidget.h"
#include "UltimaProject/Framework/UPPlayerController.h"

// Engine includes
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Subsystems/TargetManagerSubsystem.h"

bool FGameplayAbilityTargetData_Interaction::NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
{
	// TODO impl. operator
	Ar << ItemDataVariation.Item;
	Ar << ItemDataVariation.ContainerComponent;
	Ar << ItemDataVariation.ContainerItemHandle;
	
	return true;
}

bool UGameplayAbility_Interaction::IsInteractionFinished() const
{
	// Cannot rely on the WaitDelayTaskInstance as it will be moved to Finished only after OnFinish delegate
	return bInteractionFinished;
}

float UGameplayAbility_Interaction::GetInteractionRadius() const
{
	return InteractionRadius;
}

void UGameplayAbility_Interaction::OnInteractionFinished()
{
	check(K2_HasAuthority());
	bInteractionFinished = true;
}

void UGameplayAbility_Interaction::SetupDelayTask()
{
	if (InteractionTime <= 0)
	{
		OnInteractionFinished();
	}
	else
	{
		WaitDelayTaskInstance = UAbilityTask_WaitDelay::WaitDelay(this, InteractionTime);

		if (!WaitDelayTaskInstance)
		{
			CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
			return;
		}

		WaitDelayTaskInstance->OnFinish.AddDynamic(this, &ThisClass::OnInteractionFinished);
		WaitDelayTaskInstance->ReadyForActivation();
	}
}

void UGameplayAbility_Interaction::SetupInteractionUI()
{
	if (InteractionTime == 0)
	{
		return;
	}

	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	NULLCHECK(ActorInfo);

	AUPPlayerController* OwnerController = Cast<AUPPlayerController>(ActorInfo->PlayerController.Get());
	NULLCHECK(OwnerController);

	ensureAlways(!IsValid(ProgressWidgetInstance));

	ProgressWidgetInstance = CreateWidget<UInteractionProgressWidget>(OwnerController, ProgressWidgetClass);
	if (!ensureAlways(ProgressWidgetInstance))
	{
		return;
	}

	// Set up the timings
	if (UWorld* World = OwnerController->GetWorld())
	{
		ProgressWidgetInstance->InitializeWidget(World->GetTimeSeconds(), InteractionTime);
		ProgressWidgetInstance->SetInteractionName(InteractionName);
	}

	// Add the progress widget to HUD
	if (UGameplayHUDWidget* GameplayHUDWidget = OwnerController->GetGameplayHUD())
	{
		GameplayHUDWidget->AddInteractionWidget(ProgressWidgetInstance);
	}
}

void UGameplayAbility_Interaction::StartTargetScheme()
{
	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	ABILITYCHECK(ActorInfo, true);

	bool bIsNetAuthority = ActorInfo->IsNetAuthority();

	if (TargetingScheme.IsEmpty())
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ABILITYCHECK(ASC, true);

	FGameplayAbilitySpecHandle Handle = GetCurrentAbilitySpecHandle();
	FGameplayAbilityActivationInfo ActivationInfo = GetCurrentActivationInfo();

	if (bIsNetAuthority)
	{
		const FPredictionKey PredictionKey = ActivationInfo.GetActivationPredictionKey();

		ASC->AbilityTargetDataSetDelegate(
			Handle,
			PredictionKey
		).AddUObject(
			this,
			&ThisClass::OnTargetDataReceived
		);

		// Handle the case where target data arrived before
		// we registered the delegate.
		ASC->CallReplicatedTargetDataDelegatesIfSet(
			Handle,
			PredictionKey
		);
	}
	else
	{
		UTargetManagerSubsystem* TargetManager = GetTargetManager();
		ABILITYCHECK(TargetManager, false);

		TargetManager->OnTargetCancel.BindUObject(this, &ThisClass::OnClientDataCancelled);
		TargetManager->OnTargetDataReady.BindUObject(this, &ThisClass::OnClientDataReady);

		TargetManager->StartTargetingScheme(TargetingScheme);
	}
}

UGameplayAbility_Interaction::UGameplayAbility_Interaction()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	bServerRespectsRemoteAbilityCancellation = true;
	bIsCancelable = true;
}

void UGameplayAbility_Interaction::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                   const FGameplayAbilityActorInfo* ActorInfo,
                                                   const FGameplayAbilityActivationInfo ActivationInfo,
                                                   const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	// Check the ability was canceled during PreActivate
	if (!bIsActive)
	{
		return;
	}

	// No need of targeting, start the interaction immediately
	if (TargetingScheme.IsEmpty())
	{
		// (Server) Setup a delay task
		if (ActorInfo->IsNetAuthority())
		{
			SetupDelayTask();
		}
		// (Client) Setup interaction UI
		else
		{
			SetupInteractionUI();
		}
	}
	else
	{
		StartTargetScheme();
	}
}

void UGameplayAbility_Interaction::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                              const FGameplayAbilityActorInfo* ActorInfo,
                                              const FGameplayAbilityActivationInfo ActivationInfo,
                                              bool bReplicateEndAbility,
                                              bool bWasCancelled)
{
	if (IsValid(WaitDelayTaskInstance))
	{
		WaitDelayTaskInstance->ExternalCancel();
	}

	if (IsValid(ProgressWidgetInstance))
	{
		ProgressWidgetInstance->RemoveFromParent();

		ProgressWidgetInstance->MarkAsGarbage();
		ProgressWidgetInstance = nullptr;
	}

	check(ActorInfo);
	ensureAlways(ActorInfo->OwnerActor.IsValid());

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UGameplayAbility_Interaction::ValidateContextAction(const AUPPlayerController* PC, const struct FItemDataVariation& ItemVariation) const
{
	return true;
}

void UGameplayAbility_Interaction::PreActivate(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	FOnGameplayAbilityEnded::FDelegate* OnGameplayAbilityEndedDelegate,
	const FGameplayEventData* TriggerEventData)
{
	Super::PreActivate(Handle, ActorInfo, ActivationInfo, OnGameplayAbilityEndedDelegate, TriggerEventData);
	
	const FGameplayAbilityTargetData_Interaction* DropData = static_cast<const
		FGameplayAbilityTargetData_Interaction*>(TriggerEventData->TargetData.Get(0));

	ABILITYCHECK(DropData, true);
	
	InteractionTargetData = *DropData;
}

void UGameplayAbility_Interaction::OnClientDataReady()
{
	check(!GetCurrentActorInfo()->IsNetAuthority());
	SetupInteractionUI();
}

void UGameplayAbility_Interaction::OnClientDataCancelled()
{
	CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
}

void UGameplayAbility_Interaction::OnTargetDataReceived(const FGameplayAbilityTargetDataHandle& GameplayAbilityTargetDataHandle, FGameplayTag GameplayTag)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	ABILITYCHECK(ASC, true);

	SetupDelayTask();

	// Free target data
	ASC->ConsumeClientReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey());
}

UTargetManagerSubsystem* UGameplayAbility_Interaction::GetTargetManager()
{
	if (TargetManagerCached.IsValid())
	{
		return TargetManagerCached.Get();
	}

	APlayerController* PC = GetActorInfo().PlayerController.Get();
	NULLCHECK_RETURN(PC, nullptr);

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	NULLCHECK_RETURN(LocalPlayer, nullptr);

	TargetManagerCached = LocalPlayer->GetSubsystem<UTargetManagerSubsystem>();
	return TargetManagerCached.Get();
}
