#pragma once

#include "CoreMinimal.h"
#include "Enemy/EnemyObject.h"

#include "BossWeakPoint.generated.h"

class UEnemyObject_Boss;


/**
 *	ボスエネミーの周りにある弱点
 */
UCLASS()
class PROTECT_API UBossWeakPoint : public UEnemyObject
{
	GENERATED_BODY()

public:
	// 親(ボス本体)と、本体から見た相対位置を設定する
	void SetupPart(UEnemyObject_Boss* InParent, const FVector& InLocalOffset);

	virtual void Update(const float DeltaTime, const FVector& PlayerPos,const FVector& PlayerCameraPos) override;
	
	// 発射設定。Intervalが0以下なら撃たない
	void SetupFire(float InInterval, float InInitialDelay, float InMaxDistance);

	virtual bool ConsumeFireRequest() override;
	
private:
	UPROPERTY()
	UEnemyObject_Boss* Parent = nullptr;

	FVector LocalOffset = FVector::ZeroVector;
	
	float FireInterval = 0.f;
	float FireTimer = 0.f;			// 次に撃つまでの残り時間
	float MaxFireDistance = 3500.f;	// プレイヤーとのX距離がこれ以下の時だけ撃つ
	bool bFireRequested = false;
};