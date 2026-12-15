#include "Enemy/Types/EnemyObject_Attack.h"


void UEnemyObject_Attack::Update(float DeltaTime, const FVector& PlayerPos, const FVector& PlayerCameraPos)
{
	Super::Update(DeltaTime, PlayerPos, PlayerCameraPos);
	
	// プレイヤーを狙う
	if (isTarget)
	{
		// プレイヤーの位置が範囲内のみ発射
		// if ()
	}
	// 一方方向に発射
	else
	{
		
	}
}

void UEnemyObject_Attack::SetupFire(float InInterVal, float InIntialDelay, float InMaxDistance)
{
	FireInterval = InInterVal;
	FireTimer = InIntialDelay;
	MaxFireDistance = InMaxDistance;
}
