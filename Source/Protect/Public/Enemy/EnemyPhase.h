#pragma once

#include "CoreMinimal.h"
#include "EnemyPhase.generated.h"

class UEnemyObject;
class AEnemyVisual;

/*+
 *
 */
USTRUCT(BlueprintType)
struct FBossPartInfo
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere,Category="Boss")
	TSubclassOf<AEnemyVisual> VisualClass;
	
	// ボス本体の位置から見た相対位置
	UPROPERTY(EditAnywhere,Category="Boss")
	FVector LocalOffSet = FVector::ZeroVector;
	
	// 弾の当たり判定の半径(見た目のメッシュに合わせる)
	UPROPERTY(EditAnywhere,Category="Boss")
	float Radius = 10.f;
	
	UPROPERTY(EditAnywhere,Category="Boss")
	int32 Hp = 10;	
	
	// 発射間隔(秒)。0なら撃たない
	UPROPERTY(EditAnywhere, Category = "Boss")
	float FireInterval = 0.f;

	// 射程に入ってから最初の1発までの待ち時間。パーツごとにずらすと、順番に撃つ
	UPROPERTY(EditAnywhere, Category = "Boss")
	float FireDelay = 0.f;

	// プレイヤーとのX距離がこの値以下になったら撃ち始める
	UPROPERTY(EditAnywhere, Category = "Boss")
	float MaxFireDistance = 3500.f;
};

/**
 *	敵1体分の情報
 *		敵の種類
 *		敵の見た目
 *		発生する場所
 *		半径
 *		体力
 *	をエディタ上で設定できるようにする
 */
USTRUCT(BlueprintType)
struct FEnemySpawnInfo
{
	GENERATED_BODY()

	// EnemyObjectにすることで、後の派生敵を指定できるようにする
	UPROPERTY(EditAnywhere, Category = "Enemy")
	TSubclassOf<UEnemyObject> EnemyClass;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	TSubclassOf<AEnemyVisual> VisualClass;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	FVector SpawnPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float Radius = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	int32 Hp = 10;
	
	// --- EnemyObject_Attackのみ使用 ---
	// 発射間隔
	UPROPERTY(EditAnywhere,Category="Attack")
	float FireInterval = 0.f;
	
	// 発射までの待ち時間
	UPROPERTY(EditAnywhere,Category="Attack")
	float FireDelay = 0.f;
	
	// プレイヤーの前方　かつ　この距離内にいるときだけ発射
	UPROPERTY(EditAnywhere,Category="Attack")
	float MaxFireDistance = 10000.f;
	
	// true：プレイヤーを狙う　/ false：FireDirectionへ撃つ
	UPROPERTY(EditAnywhere,Category="Attack")
	bool bAimAtPlayer = true;
	
	// 一定方向に発射するときの向き。
	UPROPERTY(EditAnywhere,Category="Attack")
	FVector FireDirection = FVector(-1.f,0.f,0.f);
	
	
	// ボスの場合のみ使用する弱点パーツ一覧
	UPROPERTY(EditAnywhere,Category="Boss")
	TArray<FBossPartInfo> Parts;
};

/**
*	1フェーズの敵のまとまり
*		発生のトリガーとなるX座標
* 		敵の配置情報の配列
*	をエディタ上で設定する
*/
USTRUCT(BlueprintType)
struct FEnemyPhase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Phase")
	float TriggerX = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Phase")
	TArray<FEnemySpawnInfo> Enemies;

	// フェーズ開始フラグ(重複防止用)
	bool bTriggered = false;
};
