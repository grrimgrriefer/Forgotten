// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "Tickable.h"
#include "StateTreeInstanceData.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MainStateTreeSubsystem.generated.h"

class UStateTree;
class UObject;
class FSubsystemCollectionBase;

/**
 * Holds the main (persistent) StateTree
 * Controls the high-level flow of the game by dictating the major gameplay states.
 */
UCLASS(Abstract, Blueprintable)
class FORGOTTEN_API UMainStateTreeSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
#pragma region UGameInstanceSubsystem
	virtual bool ShouldCreateSubsystem(UObject* outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& collection) override;
	virtual void Deinitialize() override;
#pragma endregion UGameInstanceSubsystem

#pragma region FTickableGameObject
	virtual void Tick(const float deltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual bool IsTickable() const override;
#pragma endregion FTickableGameObject

	bool TrySendFlowEvent(const FGameplayTag tag);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings", meta = (RequiredAssetDataTags = "Schema=UMainStateTreeSchema"))
	TObjectPtr<UStateTree> m_stateTreeAsset;

private:
	void StartStateTree();
	void StopStateTree();
	bool SetContextRequirements(FStateTreeExecutionContext& context) const;
	bool CollectExternalData(
		const FStateTreeExecutionContext& context,
		const UStateTree* stateTree,
		TArrayView<const FStateTreeExternalDataDesc> externalDataDescs,
		TArrayView<FStateTreeDataView> outDataViews) const;

	void OnGameModePostLoginEvent(AGameModeBase* gameMode, APlayerController* newPlayer);
	void OnPreLoadMap(const FString& MapName);
	void OnPostLoadMapWithWorld(UWorld* LoadedWorld);

	UPROPERTY()
	FStateTreeInstanceData m_instanceData;

	uint32 m_lastFrameNumberWeTicked = INDEX_NONE;
	bool m_isRunning = false;
	bool m_isTransitioningMap = false;
};
