#pragma once

#include "CoreMinimal.h"
#include "Event/CustomCollisionEvent.h"

#include "WeaponSystem.generated.h"

class UPlayerObject;
class UBulletManager;
class UEnemyManager;
class UEnemyObject;

/** ロックオンした時に呼ばれる(引数: 何体目か。0始まり)。サウンドなどが購読する */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLockAcquired, int32 /*LockIndex*/);

/** 通常弾を撃ったときに呼ばれる */
DECLARE_MULTICAST_DELEGATE(FOnNormalShot);

/** 誘導弾を撃ったときに呼ばれる */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnHomingFired,int32 /*ChargeIndex*/);

/** 溜めを離して一斉射撃を始める時に呼ばれる */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnChargeFired,int32 /* Count*/);

/**
 *	武器の調整値群
 */
USTRUCT(BlueprintType)
struct FWeaponTuning
{
	GENERATED_BODY()
	
	//---------------
	// --- 通常弾 ---
	//-------------
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Normal")
	float NormalShotLifeTime = 0.4f;	// 通常弾の寿命(秒)。
	
	//------------------------
	// --- 溜め(ロックオン) ---
	//----------------------
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float HoldThresholdSec = 0.18f; // ボタンを押し続けて、この秒数が経つと溜めが始まる(これより短い押し方は、通常弾だけ)
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float LockIntervalSec = 0.10f; // ロックを1体増やす間隔(秒)
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	int32 MaxLocks = 5; // 同時にロックできる最大数
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MinLockDistance = 300.f; // ロックできる、前方への距離(cm)の範囲
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MaxLockDistance = 4500.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float ScreenMarginRatio = 0.06f; // 画面の端から、この割合だけ内側を「ロックできる画面の範囲」にする(0.06 = 端の6%は対象外)

	//-------------------------------------
	// --- スタミナ(ブーストと共有のゲージ) ---
	//-----------------------------------
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float ChargeStaminaPerSec = 25.f; // ロックを増やしている間の、1秒あたりのスタミナ消費。ロックが最大数になったら、消費は止まる

	// 溜めを始めるのに必要な、最低のスタミナ(スタミナ切れの状態では、溜められない)
	//	溜め始める前は、自然回復するので、押し続ければ最低量に届く
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float MinStaminaToCharge = 20.f;

	// 溜めで、スタミナをここまでしか減らさない。下回ったら、そこまでのロックで自動的に発射する。
	//	0にしないのは、スタミナが0になると「スタミナ切れ」の状態になり、満タンに戻るまでブーストが使えなくなるため
	//	(溜めすぎただけで、ブーストを長く失うのは、罰として重すぎる)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float ChargeStaminaFloor = 10.f;

	//---------------
	// --- 誘導弾 ---
	//-------------

	// 離した時、ロックした敵へ1発ずつ撃つ間隔(秒)。少しずらすと「パパパパン」と続けて飛ぶ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
	float VolleyIntervalSec = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
	float HomingSpeed = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
	float HomingLifeTime = 2.5f;

	// 1秒あたりに曲がれる角度(度)。当たりやすさにはほぼ関係せず、軌道の曲がり方(見た目)が変わる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
	float HomingTurnRateDeg = 540.f;

	// 発射する向きを、前方からこの角度の範囲でばらつかせる(度)。その後、的に向かって曲がるので、曲線が派手になる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
	float LaunchSpreadDeg = 40.f;
};

// ロックした敵1体分の情報(画面のマーカー表示に使用)
struct FLockedTarget
{
	TWeakObjectPtr<UEnemyObject> Target;
	float Age = 0.f;	// ロックしてからの経過時間(秒)
};


/**
 *	武器システム
 *		通常弾・溜め撃ち・ロックオン
 */
UCLASS()
class PROTECT_API UWeaponSystem : public UObject
{
	GENERATED_BODY()
	
public:
	void Init(UWorld* InWorld, UPlayerObject* InPlayer, UBulletManager* InBullets,
		UEnemyManager* InEnemies, const FWeaponTuning& InTuning);

	/** 発射ボタンを押した時(コントローラから呼ばれる) */
	void OnFirePressed();

	/** 発射ボタンを離した時(コントローラから呼ばれる。何度呼ばれても安全) */
	void OnFireReleased();

	/** 毎フレームの更新(GameDelta) */
	void Update(float DeltaTime);

	/** 衝突イベントの受け取り(EventBusに登録する)。被弾したら、溜めを取り消す */
	void HandleCollision(const FCustomCollisionEvent& Event);

	/** 現在のロック(画面のマーカー表示用) */
	const TArray<FLockedTarget>& GetLocks() const { return Locks; }

	bool IsCharging() const { return bCharging; }
	
	/** 最大ロック数を取得　*/
	int32 GetMaxLocks() const {return Tuning.MaxLocks; }

	/** ロックした時のデリゲート(サウンドなどが購読する) */
	FOnLockAcquired OnLockAcquired;
	
	/** 発射の通知 */
	FOnNormalShot OnNormalShot;
	FOnHomingFired OnHomingFired;
	FOnChargeFired OnChargeFired;
	
private:
	/** 通常弾を1発撃つ */
	void FireNormalShot();

	/** 溜めを始める / 終える */
	void BeginCharge();
	void EndCharge();

	/** 取り消す(ロックを捨てて、誘導弾は撃たない) */
	void CancelCharge();

	/** ロックを1体増やす。増やせた(候補がいた)ら true */
	bool AcquireOneLock();

	/** ロックが切れた敵(倒した・消えた)を外す */
	void PruneLocks();

	/** 離した時: ロックした敵全員への発射を予約する */
	void ReleaseVolley();

	/** 予約された発射を、間隔を空けて1発ずつ撃つ */
	void UpdateVolley(float DeltaTime);

	/** 1体に、誘導弾を1発撃つ */
	void FireHomingAt(UEnemyObject* Target);

	/** 敵が生きていて、狙える状態か(画面内・距離は問わない) */
	bool IsAlive(const UEnemyObject* Enemy) const;

	/** 新しくロックできる敵か(生きている + 前方の距離の範囲内 + 画面内) */
	bool IsLockable(const UEnemyObject* Enemy, const FVector& PlayerPos) const;

	bool IsAlreadyLocked(const UEnemyObject* Enemy) const;

	/** ワールド座標が、ロックできる画面の範囲に入っているか */
	bool IsOnScreen(const FVector& WorldPos) const;

	FWeaponTuning Tuning;

	TWeakObjectPtr<UWorld> World;

	UPROPERTY()
	UPlayerObject* Player = nullptr;

	UPROPERTY()
	UBulletManager* Bullets = nullptr;

	UPROPERTY()
	UEnemyManager* Enemies = nullptr;

	// ボタンの状態
	bool bFireHeld = false;
	float HeldTime = 0.f;

	// 溜めの状態
	bool bCharging = false;
	float LockTimer = 0.f;	// 次のロックまでの残り時間
	TArray<FLockedTarget> Locks;

	// 離した後の、発射の予約
	TArray<TWeakObjectPtr<UEnemyObject>> VolleyQueue;
	float VolleyTimer = 0.f;
	int32 VolleyFiredIndex = 0;
};
