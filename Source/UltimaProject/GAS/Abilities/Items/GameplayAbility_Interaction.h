// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Engine includes
#include "Abilities/GameplayAbility.h"

// Game includes
#include "UltimaProject/Items/Common/ItemData.h"
#include "UltimaProject/Items/ContextActions/TargetDescriptors.h"

// Generated include
#include "GameplayAbility_Interaction.generated.h"

class UTargetManagerSubsystem;
class AUPPlayerController;

USTRUCT(BlueprintType)
struct FGameplayAbilityTargetData_Interaction : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	FItemDataVariation ItemDataVariation;

	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FGameplayAbilityTargetData_Interaction::StaticStruct();
	}

	bool IsValid() const
	{
		return ItemDataVariation.IsValid();
	}
};

template <>
struct TStructOpsTypeTraits<
		FGameplayAbilityTargetData_Interaction> : public TStructOpsTypeTraitsBase2<
		FGameplayAbilityTargetData_Interaction>
{
	enum
	{
		WithNetSerializer = true
		// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};

/**
 * An interaction ability represents an entry point for any ability that interacts with items ( World/Container items )
 */
UCLASS(Blueprintable)
class ULTIMAPROJECT_API UGameplayAbility_Interaction : public UGameplayAbility
{
	GENERATED_BODY()

	bool bInteractionFinished = false;

	float Time;
	float TimeStarted;

	UPROPERTY(Transient)
	TObjectPtr<class UAbilityTask_WaitDelay> WaitDelayTaskInstance;

	UPROPERTY(Transient)
	TObjectPtr<class UInteractionProgressWidget> ProgressWidgetInstance;

protected:
	FGameplayAbilityTargetData_Interaction InteractionTargetData;

	UPROPERTY(EditDefaultsOnly)
	float InteractionTime = 3.f;

	UPROPERTY(EditDefaultsOnly)
	FText InteractionName;

	UPROPERTY(EditDefaultsOnly)
	float InteractionRadius = 600.f;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UInteractionProgressWidget> ProgressWidgetClass;

	bool IsInteractionFinished() const;
	virtual float GetInteractionRadius() const;

	// If after the interaction ends some logic should be conducted, this one has to be overriden
	// Server only
	UFUNCTION()
	virtual void OnInteractionFinished();

	void SetupDelayTask();
	void SetupInteractionUI();

	void StartTargetScheme();

public:
	UGameplayAbility_Interaction();

	// Check can call ability through context action
	// Early client-only validation steP
	virtual bool ValidateContextAction(const AUPPlayerController* PC, const struct FItemDataVariation& ItemVariation) const;

protected:
	// UGameplayAbility
	virtual void PreActivate(const FGameplayAbilitySpecHandle Handle,
	                         const FGameplayAbilityActorInfo* ActorInfo,
	                         const FGameplayAbilityActivationInfo ActivationInfo,
	                         FOnGameplayAbilityEnded::FDelegate* OnGameplayAbilityEndedDelegate,
	                         const FGameplayEventData* TriggerEventData = nullptr) override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	                             const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
	                        const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo,
	                        bool bReplicateEndAbility,
	                        bool bWasCancelled) override;
	// ~UGameplayAbility

	// Set of target sequences ( Select target, Where to go, etc )
	// Passed to TargetManagerSubsystem
	UPROPERTY(EditDefaultsOnly, meta=(ExcludeBaseStruct))
	TArray<TInstancedStruct<FTargetDescriptor>> TargetingScheme;

	// Called when TargetingScheme is done 
	virtual void OnClientDataReady();

	// Called when TargetingScheme is canceled
	virtual void OnClientDataCancelled();

	// Called on server when target data is received
	virtual void OnTargetDataReceived(const FGameplayAbilityTargetDataHandle& GameplayAbilityTargetDataHandle, FGameplayTag GameplayTag);
	
	UTargetManagerSubsystem* GetTargetManager();

private:
	TWeakObjectPtr<UTargetManagerSubsystem> TargetManagerCached;

};
