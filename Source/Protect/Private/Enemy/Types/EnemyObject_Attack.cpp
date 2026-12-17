#include "Enemy/Types/EnemyObject_Attack.h"


void UEnemyObject_Attack::Update(float DeltaTime, const FVector& PlayerPos, const FVector& PlayerCameraPos)
{
	Super::Update(DeltaTime, PlayerPos, PlayerCameraPos);
	if (!bIsActive) return;
	
	//	プレイヤーの前方　かつ　MaxFireDistance以内にいるときだけ、タイマーを進める。
	//		Ahead>=0 でプレイヤーの後ろにいる敵が撃たなくなる
	//		タイマーはプレイヤーを狙うとき、狙わないときで共通。
	const float Ahead = Transform.GetLocation().X - PlayerPos.X;
	if (FireInterval > 0.f && Ahead >= 0.f && Ahead <= MaxFireDistance)
	{
		FireTimer -= DeltaTime;
		if (FireTimer <= 0.f)
		{
			FireTimer = FireInterval;
			bFireRequested = true;	// 実際の発射はEnemyManagerが行う
		}
	}
}

void UEnemyObject_Attack::SetupFire(float InInterVal, float InInitialDelay, float InMaxDistance)
{
	FireInterval = InInterVal;
	FireTimer = InInitialDelay;
	MaxFireDistance = InMaxDistance;
}

void UEnemyObject_Attack::SetupAim(bool bInAimAtPlayer, FVector InFireDirection)
{
	bIsAimAtPlayer = bInAimAtPlayer;
	
	// 向きが0ベクトルだと弾をが動かないため、既定の向きにする
	FireDir = InFireDirection.GetSafeNormal();
	if (FireDir.IsNearlyZero()) FireDir = FVector(-1.f,0.f,0.f);
}

FVector UEnemyObject_Attack::GetFireDirection(const FVector& PlayerPos) const
{
	return bIsAimAtPlayer ? Super::GetFireDirection(PlayerPos) : FireDir;
}

bool UEnemyObject_Attack::ConsumeFireRequest()
{
	const bool bResult = bFireRequested;
	bFireRequested = false;
	return bResult;
}
