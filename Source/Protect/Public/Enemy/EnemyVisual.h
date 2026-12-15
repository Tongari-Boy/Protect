#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "EnemyVisual.generated.h"

class UMaterialInstanceDynamic;

/**
* 敵の物理クラス
*/
UCLASS()
class PROTECT_API AEnemyVisual : public AActor
{
	GENERATED_BODY()
	
public:	
	// コンストラクタ
	AEnemyVisual();
	// Transformの適用(更新処理)
	void ApplyTransform(const FTransform& WorldTransform);
	void SetVisualActive(bool isActive);
	
	// 被弾時に点滅
	void PlayHitFlash();
	
	// 点滅を進める EnemyManager::Updateから呼ばれる
	void UpdateHitFlash(float DeltaTime);

private:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* MeshComp;
	
	// 全てのマテリアルを動的マテリアルに差し替える(初回の1回のみ)
	void EnsureDynamicMaterials();
	// 点滅の量(0～1)をマテリアルに渡す
	void ApplyHitFlash(float Amount);
	
	UPROPERTY()
	TArray<UMaterialInstanceDynamic*> DynamicMaterials;
	
	bool bDynamicMaterialsCreated = false;
	float HitFlashRemaining = 0.f;
	static constexpr float HitFlashDuration = 0.12f;	// 点滅が消えるまでの時間(秒)
};
