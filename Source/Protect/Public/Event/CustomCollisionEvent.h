#pragma once

#include "CoreMinimal.h"

#include "CustomCollisionEvent.generated.h"

class UBulletObject;
class UStageObject;
class UEnemyObject;
class UPlayerObject;


/**
 *	衝突の種類
 *		サウンド・エフェクト・カメラ揺れなど、各システムが何が起きたかを処理で切り替えられるように用意
 */
enum class ECollisionKind : uint8
{
	Unknown,			// 未設定。CollisionSystem側で設定をし忘れている状態。
	StageHit,			// 弾vsステージオブジェクト
	EnemyHit,			// 弾vs敵 
	EnemyKilled,		// 弾vs敵で敵のHPが0以下
	PlayerDamaged,		// プレイヤーがダメージを受けた
};

/**
 *	衝突イベント
 */
USTRUCT()
struct FCustomCollisionEvent
{
	GENERATED_BODY()

	/**
	*	UPROPERTY()での宣言により、イベントがキューに溜まっている間の
	*	GCによる誤回収を防ぐ
	*/
	
	UPROPERTY()
	UBulletObject* Bullet = nullptr;

	UPROPERTY()
	UStageObject* StageObject = nullptr;

	UPROPERTY()
	UEnemyObject* EnemyObject = nullptr;

	UPlayerObject* PlayerObject = nullptr;

	/** 敵撃破時のみtrueにする */
	bool bEnemyKilled = false;
	
	// 初期状態はUnknown
	ECollisionKind Kind = ECollisionKind::Unknown;

	/**
	 *	衝撃の重み
	 *		カメラの揺れ・ヒットストップ・エフェクトの大きさに掛ける数字
	 *		通常は1で、大きい敵・ボスのパーツなどに2を設定する想定
	 */
	float ImpactScale = 1.f;

	/**
	 *	イベントが起きた位置
	 *		プレイヤーの被弾は、敵でなく、プレイヤーの位置を返す
	 */
	FVector GetLocation() const;
};
