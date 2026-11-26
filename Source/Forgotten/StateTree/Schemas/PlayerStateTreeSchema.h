// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeComponentSchema.h"
#include "PlayerStateTreeSchema.generated.h"

/**
 * Custom schema for the player
 */
UCLASS()
class FORGOTTEN_API UPlayerStateTreeSchema : public UStateTreeComponentSchema
{
	GENERATED_BODY()

public:
	UPlayerStateTreeSchema();
	virtual bool IsStructAllowed(const UScriptStruct* inScriptStruct) const override;
};
