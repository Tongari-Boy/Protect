#pragma once

#include "CoreMinimal.h"
#include "StageZone.generated.h"


USTRUCT(BlueprintType)
struct FStageZone
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere) FName ZoneName;
	UPROPERTY(EditAnywhere) float StartX = 0.f;
	UPROPERTY(EditAnywhere) bool bUseTimeLimit = false;
};
