// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "MainStateTreeSubsystem.h"
#include "Forgotten/StateTree/Schemas/MainStateTreeSchema.h"
#include "StateTreeExecutionContext.h"
#include "Forgotten/Utils/AssertMacros.h"
#include "GameFramework/GameModeBase.h"

#pragma region UGameInstanceSubsystem
bool UMainStateTreeSubsystem::ShouldCreateSubsystem(UObject* outer) const
{
	return GetClass() != StaticClass();
}
void UMainStateTreeSubsystem::Initialize(FSubsystemCollectionBase& collection)
{
	Super::Initialize(collection);
	FGameModeEvents::GameModePostLoginEvent.AddUObject(this, &UMainStateTreeSubsystem::OnGameModePostLoginEvent);
	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UMainStateTreeSubsystem::OnPreLoadMap);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UMainStateTreeSubsystem::OnPostLoadMapWithWorld);
}
void UMainStateTreeSubsystem::Deinitialize()
{
	FGameModeEvents::GameModePostLoginEvent.RemoveAll(this);
	FCoreUObjectDelegates::PreLoadMap.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	StopStateTree();
	Super::Deinitialize();
}
#pragma endregion UGameInstanceSubsystem


#pragma region FTickableGameObject
void UMainStateTreeSubsystem::Tick(const float deltaTime)
{
	if (m_lastFrameNumberWeTicked == GFrameCounter)
	{
		return;
	}
	m_lastFrameNumberWeTicked = GFrameCounter;

	const UWorld* world = GetWorld();
	if (m_isRunning && !m_isTransitioningMap && world && !world->IsPreparingMapChange() && IsValid(m_stateTreeAsset))
	{
		FStateTreeExecutionContext context(*this, *m_stateTreeAsset, m_instanceData);
		if (SetContextRequirements(context))
		{
			context.Tick(deltaTime);
		}
	}
}
ETickableTickType UMainStateTreeSubsystem::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}
TStatId UMainStateTreeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMainStateTreeSubsystem, STATGROUP_Tickables);
}
bool UMainStateTreeSubsystem::IsTickableWhenPaused() const
{
	return true;
}
bool UMainStateTreeSubsystem::IsTickableInEditor() const
{
	return false;
}
bool UMainStateTreeSubsystem::IsTickable() const
{
	return !HasAnyFlags(RF_ClassDefaultObject) && m_isRunning && IsValid(m_stateTreeAsset);
}
#pragma endregion FTickableGameObject


bool UMainStateTreeSubsystem::TrySendFlowEvent(const FGameplayTag tag)
{
	const UWorld* world = GetWorld();

	ASSERT_CHECK_RETURN(world, false);
	ASSERT_CHECK_RETURN(!world->IsPreparingMapChange(),
		false,
		TEXT("UMainStateTreeSubsystem: Level is being changed while sending a flow event."));
	ASSERT_CHECK_RETURN(IsValid(m_stateTreeAsset), false);

	if (m_isRunning && !m_isTransitioningMap && world && !world->IsPreparingMapChange() && IsValid(m_stateTreeAsset))
	{
		m_instanceData.GetMutableEventQueue().SendEvent(this, tag);
		return true;
	}
	return false;
}
void UMainStateTreeSubsystem::StartStateTree()
{
	if (m_isRunning || !IsValid(m_stateTreeAsset))
	{
		return;
	}

	FStateTreeExecutionContext context(*this, *m_stateTreeAsset, m_instanceData);
	if (SetContextRequirements(context))
	{
		if (context.Start() == EStateTreeRunStatus::Running)
		{
			m_isRunning = true;
			UE_LOGFMT(ForgottenLog, Log, "[{0}] {1}: StateTree started.", StaticClass()->GetName(), GetNameSafe(this));
		}
	}
}
void UMainStateTreeSubsystem::StopStateTree()
{
	if (!m_isRunning || !IsValid(m_stateTreeAsset))
	{
		return;
	}

	FStateTreeExecutionContext context(*this, *m_stateTreeAsset, m_instanceData);
	if (SetContextRequirements(context))
	{
		context.Stop();
	}
	m_isRunning = false;
	UE_LOGFMT(ForgottenLog, Log, "[{0}] {1}: StateTree stopped.", StaticClass()->GetName(), GetNameSafe(this));
}
bool UMainStateTreeSubsystem::SetContextRequirements(FStateTreeExecutionContext& context) const
{
	if (!context.IsValid() || !m_stateTreeAsset)
	{
		return false;
	}

	context.SetContextDataByName(
		UMainStateTreeSchema::MAIN_STATE_TREE_SUBSYSTEM_BINDING_NAME,
		FStateTreeDataView(StaticClass(), const_cast<UMainStateTreeSubsystem*>(this))
	);

	context.SetCollectExternalDataCallback(
		FOnCollectStateTreeExternalData::CreateUObject(this, &UMainStateTreeSubsystem::CollectExternalData)
	);

	return context.AreContextDataViewsValid();
}
bool UMainStateTreeSubsystem::CollectExternalData(
	const FStateTreeExecutionContext& context,
	const UStateTree* stateTree,
	TArrayView<const FStateTreeExternalDataDesc> externalDataDescs,
	TArrayView<FStateTreeDataView> outDataViews) const
{
	for (int32 i = 0; i < externalDataDescs.Num(); ++i)
	{
		const FStateTreeExternalDataDesc& desc = externalDataDescs[i];
		if (desc.Struct == StaticClass())
		{
			outDataViews[i] = FStateTreeDataView(StaticClass(), const_cast<UMainStateTreeSubsystem*>(this));
		}
	}
	return true;
}
void UMainStateTreeSubsystem::OnGameModePostLoginEvent(AGameModeBase* gameMode, APlayerController* newPlayer)
{
	StartStateTree();
}
void UMainStateTreeSubsystem::OnPreLoadMap(const FString& MapName)
{
	m_isTransitioningMap = true;
}
void UMainStateTreeSubsystem::OnPostLoadMapWithWorld(UWorld* LoadedWorld)
{
	m_isTransitioningMap = false;
}
