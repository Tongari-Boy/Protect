#pragma once

#include "CoreMinimal.h"
#include "Debug/DebugStatusSystem.h"
#include "GameFramework/Actor.h"

#include "Player/PlayerObject.h"
#include "Player/ShipVisual.h"
#include "Player/PlayerCamera.h"

#include "Bullet/BulletManager.h"
#include "Stage/StageManager.h"
#include "Stage/FollowScenery.h"
#include "Stage/StageZone.h"
#include "Enemy/EnemyManager.h"

#include "Event/EventBus.h"
#include "System/SoundSystem.h"
#include "System/EffectSystem.h"
#include "System/ScoreSystem.h"
#include "System/FeedbackSystem.h"
#include "UI/TimeWidget.h"

#include "Player/WeaponSystem.h"
#include "Player/ShipEffectSystem.h"

#include "GameManager.generated.h"

class UScoreWidget;


/**
*	ゲームマネージャークラス
*		ゲームプレイレベルで用いるクラスの全体管理を行う
*		プレイレベルでBeginPlayとTick処理を行うのはこのクラスのみ
*/
UCLASS()
class PROTECT_API AGameManager : public AActor
{
	GENERATED_BODY()

public:
	/** コンストラクタ */
	AGameManager();

	/** ゲッター・セッター群 */

	UPlayerObject* GetPlayerObject() const { return Player; }
	AShipVisual* GetPlayerVisual() const { return PlayerVisual; }
	UBulletManager* GetBulletManager() const { return BulletManager; }
	UBulletManager* GetEnemyBulletManager() const { return EnemyBulletManager; }
	UScoreSystem* GetScoreSystem() const { return ScoreSystem; }
	float GetElapsedTime () const { return ElapsedTime; }
	UDebugStatusSystem* GetDebugStats() const {return DebugStats;}
	UWeaponSystem* GetWeaponSystem() const {return WeaponSystem;}

protected:
	/**
	*	初期化処理
	*/
	virtual void BeginPlay() override;

public:
	/**
	*	更新処理
	*/
	virtual void Tick(float DeltaTime) override;

	/**
	 *	終了処理
	 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
private:
	/** ゲームフロー関連 */
	UPROPERTY(EditDefaultsOnly, Category = "GameFlow")
	float PlayTimeLimit = 90.f;

	float ElapsedTime = 0.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "GameFlow")
	FName ResultLevelName = "Lvl_Result";
	
	/** Player関連 */

	UPROPERTY()
	UPlayerObject* Player;

	UPROPERTY()
	AShipVisual* PlayerVisual;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	TSubclassOf<AShipVisual> PlayerVisualClass;

	UPROPERTY()
	APlayerCamera* PlayerCamera;

	UPROPERTY(EditDefaultsOnly, Category = "Spawn")
	TSubclassOf<APlayerCamera>PlayerCameraClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UPlayerStaminaWidget> StaminaWidgetClass;

	UPROPERTY(EditDefaultsOnly,Category="UI")
	TSubclassOf<UPlayerHPWidget> HPWidgetClass;
	
	UPROPERTY() UShipEffectSystem* ShipEffectSystem;
	UPROPERTY(EditDefaultsOnly, Category = "ShipEffect")FShipEffectSettings ShipEffectSettings;
	
	// デバックモード用(当たり判定の可視化)
	UPROPERTY(EditDefaultsOnly,Category="Player") float PlayerHitRadius;
	UPROPERTY(EditDefaultsOnly,Category="Player") bool bDrawPlayerHitSphere = true;
	

	/** Bullet関連 */

	// プレイヤー用
	UPROPERTY()
	UBulletManager* BulletManager;

	UPROPERTY(EditDefaultsOnly, Category = "Player")
	TSubclassOf<ABulletVisual> BulletVisualClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Player")
	float PlayerBulletSpeed = 1000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Player")
	float PlayerBulletLifeTime = 0.2f;
	
	UPROPERTY() UWeaponSystem* WeaponSystem;
	UPROPERTY(EditDefaultsOnly, Category = "Weapon") FWeaponTuning WeaponTuning;
	UPROPERTY(EditDefaultsOnly, Category = "Sound")  USoundBase* LockOnSound;
	
	// 敵用
	UPROPERTY()
	UBulletManager* EnemyBulletManager;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	TSubclassOf<ABulletVisual> EnemyBulletVisualClass;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	float EnemyBulletSpeed = 800.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	float EnemyBulletLifeTime = 1.0f;

	/** Stage関連 */

	UPROPERTY()
	UStageManager* StageManager;

	UPROPERTY(EditDefaultsOnly, Category = "Stage")
	TArray<FStageObjectGroup> StageObjectGroups;
	
	UPROPERTY(EditAnywhere,Category="Stage")
	int32 RockCount = 30;
	
	UPROPERTY(EditAnywhere,Category="Stage")
	FVector RockAreaMin = FVector(1000.f,-500.f,0.f);
	
	UPROPERTY(EditAnywhere,Category="Stage")
	FVector RockAreaMax = FVector(6500.f,500.f,500.f);
	
	UPROPERTY()
	TArray<AFollowScenery*> FollowSceneries;
	
	UPROPERTY(EditDefaultsOnly,Category="Stage")
	TArray<FStageZone> Zones;
	
	UPROPERTY(EditDefaultsOnly,Category="GameFlow")
	float ClearDelay = 3.f;	// ボスエネミー撃破からリザルトレベルまでの時間
	
	int32 CurrentZoneIndex = -1;
	bool bTimeLimitActive = true;
	bool bStageEnded = false;
	FTimerHandle ClearTimerHandle;
	
	void UpdateZone(float PlayerX);
	void HandleBossDefeated();
	void TransitionToResult();
	
	/** 敵関連 */

	UPROPERTY()
	UEnemyManager* EnemyManager;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	TArray<FEnemyPhase> EnemyPhases;

	/** イベント関連 */

	UPROPERTY()
	UEventBus* EventBus;

	UPROPERTY()
	USoundSystem* SoundSystem;	// サウンドシステム
	
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	USoundBase* CollisionSound_Player;	// 弾vsステージオブジェクト

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	USoundBase* CollisionSound_Enemy;	// 弾vs敵
	
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	USoundBase* KilledSound_Enemy;		// 弾vs敵で敵のHPが0以下
	
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	USoundBase* DamageSound_Player;		// プレイヤーが被弾

	UPROPERTY()
	UEffectSystem* EffectSystem;	// エフェクトシステム

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	UNiagaraSystem* CollisionEffect_Player;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	UNiagaraSystem* CollisionEffect_Enemy;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	UNiagaraSystem* KilledEffect_Enemy;
	
	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	UNiagaraSystem* DamageEffect_Player;
	
	UPROPERTY()
	UScoreSystem* ScoreSystem;	// スコアシステム
	
	UPROPERTY() UFeedbackSystem* FeedbackSystem;
	UPROPERTY(EditDefaultsOnly,Category="Feedback") FFeedbackTuning FeedbackTuning;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UScoreWidget> ScoreWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	UTimeWidget* TimeWidget;	// 残り時間表示処理

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UTimeWidget> TimeWidgetClass;
	
	// デバックウィンドウ関連
	UPROPERTY()
	UDebugStatusSystem* DebugStats;
	
	TWeakObjectPtr<UWorld> World;
};
