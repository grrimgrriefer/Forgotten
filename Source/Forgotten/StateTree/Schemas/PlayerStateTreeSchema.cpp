// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "PlayerStateTreeSchema.h"
#include "Forgotten/Character/FirstPersonCharacter.h"
#include "StateTreeConditionBase.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeTaskBase.h"

UPlayerStateTreeSchema::UPlayerStateTreeSchema()
{
	ContextActorClass = AFirstPersonCharacter::StaticClass();
}

bool UPlayerStateTreeSchema::IsStructAllowed(const UScriptStruct* inScriptStruct) const
{
	return inScriptStruct->IsChildOf(FStateTreeTaskBase::StaticStruct())
		|| inScriptStruct->IsChildOf(FStateTreeEvaluatorBase::StaticStruct())
		|| inScriptStruct->IsChildOf(FStateTreeConditionBase::StaticStruct());
}
