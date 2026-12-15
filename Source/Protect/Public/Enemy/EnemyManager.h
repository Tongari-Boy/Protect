#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "EnemyObject.h"
#include "EnemyVisual.h"
#include "EnemyPhase.h"
#include "Bullet/BulletManager.h"

#include "EnemyManager.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnBossDefeated);


/**
 * 敵全体の管理クラス
 *	フェーズ、敵の生成、更新、削除などを管理する
 */
UCLASS()
class PROTECT_API UEnemyManager : public UObject
{
	GENERATED_BODY()
	
public:
	void Init(UWorld* InWorld, const TArray<FEnemyPhase>& InPhases);
	void Update(float DeltaTime, const FVector& PlayerPos,const FVector& PlayerCameraPos);

	const TArray<UEnemyObject*>& GetActiveEnemies() const { return ActiveObjects; }

	FOnBossDefeated OnBossDefeated;	// ボスエネミー撃破通知用
	
	// 敵の弾の発射先と弾の速度、寿命を設定する
	void SetEnemyBullets(UBulletManager* InBullets, float InSpeed, float InLifeTime);
	
private:
	void TriggerPhase(FEnemyPhase& Phase);
	
	// 敵1体分(ロジック＋見た目)を生成してActiveリストに登録する
	UEnemyObject* SpawnEnemy(TSubclassOf<UEnemyObject>EnemyClass,TSubclassOf<AEnemyVisual>VisualClass,
		const FVector& Pos,float Radius,int32 Hp);

	UPROPERTY()
	TArray<UEnemyObject*> ActiveObjects;

	UPROPERTY()
	TArray<AEnemyVisual*> ActiveVisuals;
	
	/** 当たり判定の弾を表示する(弱点の半径とメッシュの大きさを合わせる)
	 *		デバックモードでのみ表示される。trueのままでもShippingパッケージ化では表示されない。
	 */
	bool bDrawCollisionDebug = true;

	TArray<FEnemyPhase> Phases;

	TWeakObjectPtr<UWorld> World;
	
	// 画面外判定
	bool IsOffScreen(const FVector& WorldPos) const;
	
	// 弾の処理
	UPROPERTY()
	UBulletManager* EnemyBullets = nullptr;
	float EnemyBulletSpeed = 800.f;
	float EnemyBulletLifeTime = 1.0f;
};
