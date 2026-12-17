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
	
	virtual void SetupFire(float InInterVal,float InInitialDelay,float InMaxDistance);
	virtual void SetupAim(bool bAimAtPlayer,FVector FireDirection);
	virtual FVector GetFireDirection(const FVector& PlayerPos) const override;
	
	virtual bool ConsumeFireRequest() override;
	
private:
	// プレイヤーを狙うかどうかの判定(falseで狙わない、trueで狙う)
	bool bIsAimAtPlayer = true;
	
	// 共通
	float FireInterval = 0.f;		// 発射間隔
	float FireTimer = 0.f;			// 次に撃つまでの残り時間
	bool bFireRequested = false;	// 発射要求(GameManager側で処理)
	
	// プレイヤーを狙う
	float MaxFireDistance = 10000.f;	// プレイヤーとのX距離がこれ以下のときのみ発射する。
	
	// 一定方向
	FVector FireDir = FVector(-1.f,0.f,0.f); // 発射する方向 
};
