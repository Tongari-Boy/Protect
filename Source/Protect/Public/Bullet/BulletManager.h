#pragma once

#include "CoreMinimal.h"
#include "Bullet/BulletVisual.h"
#include "Bullet/BulletObject.h"

#include "Debug/DebugPoolStats.h"

#include "BulletManager.generated.h"


/**
	プレイヤが発射する弾全体の管理を行うクラス
 */
UCLASS()
class PROTECT_API UBulletManager : public UObject
{
	GENERATED_BODY()

public:
	// 弾の最大数
	static constexpr int32 MaxBullets = 32;
	// 初期化処理
	void Init(UWorld* World, TSubclassOf<ABulletVisual> VisualClass);
	// 弾発射処理
	UBulletObject* Fire(const FVector& Pos, const FVector& Dir,
		float Speed = UBulletObject::DefaultSpeed, float LifeTime = UBulletObject::BulletLifeTime);
	// 弾発射処理(誘導弾)
	void FireHoming(const FVector& Pos,const FVector& Dir,UStageObject* Target,
		float TurnRateDeg,float Speed,float LifeTime);
	// 更新処理
	void Update(float DeltaTime);

	// プールのゲッター
	const TArray<UBulletObject*> &GetBulletsPool() const { return BulletPool; };
	
	int32 GetCapacity() const {return MaxBullets; };
	int32 GetActiveCount() const;
	int32 GetFreeCount() const {return MaxBullets - GetActiveCount(); };
	
	int32 GetPeakActiveCount() const {return PeakActiveCount; };
	int32 GetFireRequestCount() const {return FireRequestCount; };
	int32 GetFireRejectCount() const {return FireRejectCount; };

	FDebugPoolStats GetPoolStats() const;
private:

	// UEのGCで回収されないよう、UPROPERTYでプールを保持する
	UPROPERTY()
	TArray<UBulletObject*> BulletPool;	// 弾の論理プール

	UPROPERTY()
	TArray<ABulletVisual*> VisualPool;	// 弾の物理プール
	
	int32 PeakActiveCount = 0;
	int32 FireRequestCount = 0;
	int32 FireRejectCount = 0;
};
