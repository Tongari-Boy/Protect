#pragma once

#include "CoreMinimal.h"
#include "Enemy/EnemyObject.h"
#include "EnemyObject_Sway.generated.h"

/**
 *	揺れる敵
 */
UCLASS()
class PROTECT_API UEnemyObject_Sway : public UEnemyObject
{
	GENERATED_BODY()
	
public:
	virtual void Init(const FVector& Pos, float InRadius, int32 Hp) override;
	virtual void Update(float DeltaTime, const FVector& PlayerPos,const FVector& PlayerCameraPos) override;
	
	virtual bool ShouldDespawnWhenOffScrenn() const {return bLeaving;}

private:
	// プレイヤーよりどのくらい前方を保つか
	float KeepDistance = 2000.f;

	// 追従の速さ。小さいほど、プレイヤーの加減速に対して位置が遅れる
	float FollowInterpSpeed = 3.f;

	// 基準位置を中心にsinで往復する揺れ(弱点が動くので狙いにくくなる)
	float SwayAmplitudeY = 300.f;
	float SwaySpeedY = 0.8f;
	float SwayAmplitudeZ = 150.f;
	float SwaySpeedZ = 1.3f;

	float BaseY = 0.f;	// 揺れの中心(スポーン位置から取得)
	float BaseZ = 0.f;
	float ElapsedTime = 0.f;
	
	float SwayTime = 8.f;	// 出現してから退場するまでの時間
	
	// 退場の動き
	bool bLeaving = false;
	float LeaveDirection = 1.f;	// +1で右、-1で左
	float LeaveSpeed = 0.f;
	float LeaveAcceleration = 1500.f;
	float MaxLeaveSpeed = 2500.f;
	float LeaveElapsed = 0.f;
	float MaxLeaveTime = 10.f;		// 画面外判定に引っかからない場合、この時間で消す(保険)
	
};
