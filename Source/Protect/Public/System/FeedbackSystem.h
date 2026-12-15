#pragma once

#include "CoreMinimal.h"
#include "Event/CustomCollisionEvent.h"
#include "Player/PlayerCamera.h"

#include "FeedbackSystem.generated.h"


/**
 *	手応えの強さの設定
 *		GameManagerにUPROPERTY(EditDefalutOnly)で持たせると
 *		BP_GameManagerのクラスデフォルトでプレイしながら調整可能
 */
USTRUCT(BlueprintType)
struct FFeedbackTuning
{
	GENERATED_BODY()
	
	// --- カメラの揺れ ---
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category="Shake")
	float stageHitImpact = 0.20f;	// ステージオブジェクトの破壊
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category="Shake")
	float EnemyHitImpact = 0.12f;	// 敵への命中
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category="Shake")
	float EnemyKillImpact = 0.40f;	// 敵の撃破
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category="Shake")
	float PlayerDamageImpact = 0.70f;	// プレイヤーの被弾
	
	// 撃破コンボ1つにつき加えるImpact。連続で倒すほど揺れが大きくなる
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category="Shake")
	float ComboImpactBonus = 0.03f;
	
	// コンボによる加算の上限
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category="Shake")
	int32 ComboBonusMax = 10;
	
	
	
	// 敵を撃破したときの停止時間
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitStop")
	float KillHitStopSec = 0.035f;	
	
	// プレイヤーが被弾したときの停止時間
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitStop")
	float PlayerDamageHitStopSec = 0.07f;
	
	// 停止中の時間の進み方。0だと完全に止まる。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitStop")
	float HitStopTimeScale = 0.03f;
	
	// ヒットストップが終わってから、次のヒットストップを受け付けるまでの時間(被弾とボス撃破はこれを無視する)
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="HitStop")
	float HitStopCooldownSec = 0.25f;
	
	// --- ボス撃破(スローモーション) ---
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="HitStop|BossDefeat")
	float BossDefeatTimeScale = 0.25f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitStop|BossDefeat")
	float BossDefeatSlowMoSec = 1.25f;	// 実時間
	
	// --- コンボ ---
	
	// コンボが途切れるまでの時間
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo")
	float ComboStopSec = 1.5f;
};


/**
 *	フィードバックシステム
 *		衝突イベントを受け取り、カメラの揺れとヒットストップを発生・管理する
 */
UCLASS()
class PROTECT_API UFeedbackSystem : public UObject
{
	GENERATED_BODY()
	
public:
	void Init(const FFeedbackTuning& InTuning, APlayerCamera* ImCamera);
	
	// ヒットストップの残り時間・コンボのタイマーを進める
	void Update(float RealDeltaTime);
	
	void HandleCollision(const FCustomCollisionEvent& Event);
	
	// ボス撃破の演出
	void OnBossDefeated();
	
	// ゲームの進行に使う時間の倍速。通常は1で、ヒットストップ中はそれより小さい値
	float GetGameTimeScale() const;

	// 現在の撃破コンボ数(UIなどで表示する想定)
	int32 GetComboCount() const {return ComboCount;}
	
private:
	void AddImpact(float Amount);

	/**
	 *	時間の倍率を変える要求
	 * 
	 *		@param Scale		倍率(小さいほど遅い) 
	 *		@param DurationSec  続ける時間(実時間・秒)
	 *		@param bForce		trueならクールダウン中でも上書きをする
	 */
	void RequestTimeScale(float Scale,float DurationSec, bool bForce);
	
	// 撃破コンボを一つ進める
	void RegisterCombo();
	
	FFeedbackTuning Tuning;
	
	// カメラへの弱参照(カメラが先に破壊されても完全に無効として扱うため)
	TWeakObjectPtr<APlayerCamera> Camera;
	
	float TimeScaleValue = 1.f;		// 時間の倍率の状態
	float TimeScaleRemaining = 0.f;	// 倍率を変えている残り時間(実時間)
	float CooldownRemaining = 0.f;	// 次のヒットストップを受け付けるまでの残り時間
	
	int32 ComboCount;	// 撃破コンボ数
	int32 ComboTimer;	// コンボのタイマー
};