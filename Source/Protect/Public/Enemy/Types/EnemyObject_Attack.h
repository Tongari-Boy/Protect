#pragma once

#include "CoreMinimal.h"
#include "Enemy/EnemyObject.h"
#include "EnemyObject_Attack.generated.h"

/**
 *	弾を発射し、攻撃をしてくる敵。
 *		弾は、プレイヤーを狙って発射してくるもの、
 *			　あらかじめ決められた一方向に向けて発射するもの
 *			　の2パターンに分けられる。
 */
UCLASS()
class PROTECT_API UEnemyObject_Attack : public UEnemyObject
{
	GENERATED_BODY()
	
public:
	virtual void Update(float DeltaTime, const FVector& PlayerPos, const FVector& PlayerCameraPos) override;
	
	virtual void SetupFire(float InInterVal,float InIntialDelay,float InMaxDistance);
	
private:
	// プレイヤーを狙うかどうかの判定(falseで狙わない、trueで狙う)
	bool isTarget = false;
	
	// 共通
	FVector Dir = FVector(0.f,0.f,1.f);		// 弾を撃つ方向。初期状態は、上方向。(とりあえあず)
	float FireInterval = 0.f;		// 
	float FireTimer = 0.f;			// 次に撃つまでの残り時間
	
	// プレイヤーを狙う
	float MaxFireDistance = 3500.f;	// プレイヤーとのX距離がこれ以下のときのみ発射する。
	
	// 一定方向
	
};
