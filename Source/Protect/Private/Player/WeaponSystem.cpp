#include "Player/WeaponSystem.h"

#include "Enemy/EnemyManager.h"
#include "Enemy/EnemyObject.h"
#include "Bullet/BulletManager.h"
#include "Player/PlayerObject.h"
#include "GameFramework/PlayerController.h"

void UWeaponSystem::Init(UWorld* InWorld, UPlayerObject* InPlayer, UBulletManager* InBullets, UEnemyManager* InEnemies, const FWeaponTuning& InTuning)
{
	World = InWorld;
	Player = InPlayer;
	Bullets = InBullets;
	Enemies = InEnemies;
	Tuning = InTuning;
}

// ===============
// 入力
// ===============

/**
 *	発射ボタンを押した
 *		通常弾は、押した瞬間に出す。離した時に出す形にすると、反応が遅れて撃ちにくい。
 *		そのまま押し続ければ、溜め(ロックオン)が始まる
 */
void UWeaponSystem::OnFirePressed()
{
	FireNormalShot();

	bFireHeld = true;
	HeldTime = 0.f;
}

/**
 *	発射ボタンを離した
 *		溜めていたなら、ロックした敵全員への発射を予約して、溜めを終える。
 *		溜めていなかった(短く押しただけ)なら、何もしない
 */
void UWeaponSystem::OnFireReleased()
{
	bFireHeld = false;

	if (bCharging)
	{
		ReleaseVolley();
		EndCharge();
	}
}

/**
 *	被弾したら、溜めを取り消す(ロックも消える。誘導弾は撃たない)
 *		攻めている最中に当たった、という重みを出す
 */
void UWeaponSystem::HandleCollision(const FCustomCollisionEvent& Event)
{
	if (Event.Kind == ECollisionKind::PlayerDamaged)
	{
		CancelCharge();
	}
}

// ==========================================================================
// 更新
// ==========================================================================

void UWeaponSystem::Update(float DeltaTime)
{
	if (!Player) return;

	// 離した後の予約を、ボタンの状態に関係なく進める
	UpdateVolley(DeltaTime);

	if (!bFireHeld) return;

	HeldTime += DeltaTime;

	// ---- 押し続けているが、まだ溜めが始まっていない ----
	if (!bCharging)
	{
		// スタミナが足りない(または、切れている)時は、溜められない(通常弾だけ)
		if (HeldTime >= Tuning.HoldThresholdSec && Player->CanStartCharge(Tuning.MinStaminaToCharge))
		{
			BeginCharge();
		}
		return;
	}

	// ---- 溜め中 ----

	// スタミナの消費: ロックを増やしている間だけ。最大数になったら、待つだけなら消費しない
	if (Locks.Num() < Tuning.MaxLocks)
	{
		Player->DrainStamina(Tuning.ChargeStaminaPerSec * DeltaTime);

		// スタミナが下限まで減ったら、そこまでのロックで自動的に発射する
		//	(0まで使い切ると「スタミナ切れ」になり、ブーストが長く使えなくなるので、下限で止める)
		if (Player->GetStamina() <= Tuning.ChargeStaminaFloor)
		{
			ReleaseVolley();
			EndCharge();
			bFireHeld = false;	// 押し直すまで、溜めを再開しない(スタミナが戻った時に、勝手に始まらないように)
			return;
		}
	}

	// 倒した・消えた敵を、ロックから外す(空いた枠には、新しくロックできる)
	PruneLocks();

	// ロックを1体増やす
	LockTimer -= DeltaTime;
	if (LockTimer <= 0.f && Locks.Num() < Tuning.MaxLocks)
	{
		if (AcquireOneLock())
		{
			LockTimer = Tuning.LockIntervalSec;
		}
		// 候補がいなければ、LockTimerは0以下のまま。敵が画面に入った瞬間に、すぐロックできる
	}

	// ロックしてからの経過時間(画面のマーカーの演出用)
	for (FLockedTarget& Lock : Locks)
	{
		Lock.Age += DeltaTime;
	}
}

// ==========================================================================
// 溜め
// ==========================================================================

void UWeaponSystem::BeginCharge()
{
	bCharging = true;
	LockTimer = 0.f;	// 溜め始めに、すぐ1体ロックする
	Locks.Reset();
	Player->SetCharging(true);	// 溜め中は、スタミナを自然回復させない
}

void UWeaponSystem::EndCharge()
{
	bCharging = false;
	Locks.Reset();
	Player->SetCharging(false);
}

void UWeaponSystem::CancelCharge()
{
	if (!bCharging) return;

	EndCharge();
	bFireHeld = false;	// 離した時に、何も起きないように
}

bool UWeaponSystem::AcquireOneLock()
{
	if (!Enemies || !Player) return false;

	const FVector PlayerPos = Player->Transform.GetLocation();

	// 候補の中から、プレイヤーに一番近い敵を選ぶ(近い順なら、結果が予測しやすい)
	UEnemyObject* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();

	for (UEnemyObject* Enemy : Enemies->GetActiveEnemies())
	{
		if (!IsLockable(Enemy, PlayerPos) || IsAlreadyLocked(Enemy)) continue;

		const float Dist = FVector::Dist(PlayerPos, Enemy->Transform.GetLocation());
		if (Dist < BestDist)
		{
			Best = Enemy;
			BestDist = Dist;
		}
	}

	if (!Best) return false;

	FLockedTarget Lock;
	Lock.Target = Best;
	Locks.Add(Lock);

	OnLockAcquired.Broadcast(Locks.Num() - 1);
	return true;
}

void UWeaponSystem::PruneLocks()
{
	Locks.RemoveAll([this](const FLockedTarget& Lock)
	{
		return !IsAlive(Lock.Target.Get());
	});
}

bool UWeaponSystem::IsAlive(const UEnemyObject* Enemy) const
{
	return Enemy && Enemy->bIsActive && Enemy->bCollidable && Enemy->GetCurrentHp() > 0;
}

bool UWeaponSystem::IsLockable(const UEnemyObject* Enemy, const FVector& PlayerPos) const
{
	if (!IsAlive(Enemy)) return false;

	const FVector Pos = Enemy->Transform.GetLocation();

	// 前方の距離の範囲(後ろや、近すぎる・遠すぎる敵は対象外)
	const float Ahead = Pos.X - PlayerPos.X;
	if (Ahead < Tuning.MinLockDistance || Ahead > Tuning.MaxLockDistance) return false;

	// 画面に見えている敵だけ
	return IsOnScreen(Pos);
}

bool UWeaponSystem::IsAlreadyLocked(const UEnemyObject* Enemy) const
{
	for (const FLockedTarget& Lock : Locks)
	{
		if (Lock.Target.Get() == Enemy) return true;
	}
	return false;
}

/**
 *	ワールド座標が、ロックできる画面の範囲に入っているか
 *		実際のカメラで画面座標に変換して判定するので、FOVの変化(加速時)にも対応できる
 */
bool UWeaponSystem::IsOnScreen(const FVector& WorldPos) const
{
	APlayerController* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
	if (!PC) return false;

	int32 SizeX = 0, SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);

	// カメラの後ろにある場合などは false が返る
	FVector2D Screen;
	if (!PC->ProjectWorldLocationToScreen(WorldPos, Screen, false)) return false;

	const float MarginX = SizeX * Tuning.ScreenMarginRatio;
	const float MarginY = SizeY * Tuning.ScreenMarginRatio;

	return Screen.X >= MarginX && Screen.X <= SizeX - MarginX
		&& Screen.Y >= MarginY && Screen.Y <= SizeY - MarginY;
}

// ==========================================================================
// 発射
// ==========================================================================

/**
 *	通常弾
 *		以前コントローラにあった発射処理と同じ内容(方向 (1,0,0)×30、速度は既定値)。
 *		寿命だけ短くした: 弾速が約30000cm/秒と非常に速く、0.4秒でも約12000cm先まで届くため、
 *		弾の枠(プール)を長く占有しないようにする
 */
void UWeaponSystem::FireNormalShot()
{
	if (!Bullets || !Player) return;
	
	if (Bullets->Fire(Player->Transform.GetLocation(), FVector(1.f, 0.f, 0.f) * 30.f,
		UBulletObject::DefaultSpeed, Tuning.NormalShotLifeTime))
	{
		OnNormalShot.Broadcast();
	}
}

/** 離した時: ロックした敵全員への発射を予約する(撃つのは UpdateVolley) */
void UWeaponSystem::ReleaseVolley()
{
	VolleyQueue.Reset();
	for (const FLockedTarget& Lock : Locks)
	{
		if (Lock.Target.IsValid())
		{
			VolleyQueue.Add(Lock.Target);
		}
	}
	VolleyTimer = 0.f;	// 最初の1発は、すぐに出す
	 VolleyFiredIndex = 0;
	
	if (VolleyQueue.Num() > 0)
	{
		OnChargeFired.Broadcast(VolleyQueue.Num());
	}
}

/**
 *	予約された発射を、VolleyIntervalSec の間隔で1発ずつ撃つ
 *		予約してから撃つまでの間に倒された敵は、飛ばす(弾を無駄にしない)
 */
void UWeaponSystem::UpdateVolley(float DeltaTime)
{
	if (VolleyQueue.Num() == 0) return;

	VolleyTimer -= DeltaTime;

	while (VolleyTimer <= 0.f && VolleyQueue.Num() > 0)
	{
		const TWeakObjectPtr<UEnemyObject> Next = VolleyQueue[0];
		VolleyQueue.RemoveAt(0);

		if (UEnemyObject* Target = Next.Get(); IsAlive(Target))
		{
			FireHomingAt(Target);
			VolleyTimer += Tuning.VolleyIntervalSec;	// 撃った時だけ、次までの間隔を空ける
		}
	}
}

void UWeaponSystem::FireHomingAt(UEnemyObject* Target)
{
	if (!Bullets || !Player || !Target) return;

	// 発射の向きは、前方からランダムに開く。その後、的に向かって曲がるので、弾道が派手な曲線になる
	const FVector Dir = FMath::VRandCone(FVector::ForwardVector, FMath::DegreesToRadians(Tuning.LaunchSpreadDeg));

	Bullets->FireHoming(Player->Transform.GetLocation(), Dir, Target,
		Tuning.HomingTurnRateDeg, Tuning.HomingSpeed, Tuning.HomingLifeTime);
	
	OnHomingFired.Broadcast(VolleyFiredIndex++);
}
