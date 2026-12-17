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
	
	/**
	 *	更新処理
	 *		プレイヤのX座標に応じて、フェーズを開始する
	 *			(開始済のものは、無視する)
	 * 
	 *		敵1体分の更新も行う		
	 */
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
	
	/**
	 *	ワールド座標が画面の外にあるか
	 *		FOVの変化(加速時)や画面の比率に影響されないよう、実際のカメラ画面座標に変換して判定
	 */
	bool IsOffScreen(const FVector& WorldPos) const;
	
	// 弾の処理
	UPROPERTY()
	UBulletManager* EnemyBullets = nullptr;
	float EnemyBulletSpeed = 800.f;
	float EnemyBulletLifeTime = 1.0f;
};
