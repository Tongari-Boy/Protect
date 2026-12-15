#include "System/SoundSystem.h"

#include "Kismet/GameplayStatics.h"
#include "Game/GameManager.h"


/**
*	初期化処理
*		UObjectではデフォルトでGetWorld()を持たないため、
*		外部(GameManager)から明示的に UWorld を渡して保持させる。
*
*		また、ワールド破棄時にこのシステムが残留した場合のダングリングポインタを防ぐため、
*		TWeakObjectPtrを採用している
*/
void USoundSystem::Init(UWorld* InWorld,USoundBase* InStageSound, USoundBase* InEnemySound,USoundBase* InKilledSound,USoundBase* InDamageSound)
{
	World = InWorld;
	StageSound = InStageSound;
	EnemySound = InEnemySound;
	KilledSound = InKilledSound;
	DamageSound = InDamageSound;
}

void USoundSystem::HandleCollision(const FCustomCollisionEvent& Event)
{
	if (!World.IsValid()) return;

	float CurrentTime = World->GetTimeSeconds();
	if (CurrentTime - LastHitTime > ComboResetTime)
	{
		// 間隔が空いていたらピッチをリセット
		CurrentPitch = BasePitch;
	}
	else
	{
		// 連続ヒット:ピッチを上げる
		CurrentPitch = FMath::Min(CurrentPitch + PitchStep, MaxPitch);
	}

	USoundBase* SoundToSpawn = nullptr;

	/** 
	*	発生したイベントの種類から
	*		鳴らすサウンドを決める
	*/
	switch (Event.Kind)
	{
	case ECollisionKind::StageHit:
		SoundToSpawn = StageSound;
		break;
		
	case ECollisionKind::EnemyHit:
		SoundToSpawn = EnemySound;
		break;
		
	case ECollisionKind::EnemyKilled:	// 撃破: 爆発
		SoundToSpawn = KilledSound;
		break;

	case ECollisionKind::PlayerDamaged:	// 被弾
		SoundToSpawn = DamageSound;
		break;
		
	default:
		return;
	}
	
	if (!SoundToSpawn)return;
	
	LastHitTime = CurrentTime;

	/** 衝突したオブジェクトの位置でサウンドを鳴らす */
	UGameplayStatics::PlaySoundAtLocation(
		World.Get(),
		SoundToSpawn,
		Event.GetLocation(),
		FRotator::ZeroRotator,
		1.0f,			// サウンドボリューム
		CurrentPitch	// サウンドピッチ
	);
}

void USoundSystem::PlayLockOnSound(int32 LockIndex)
{
	if (!World.IsValid() || !LockOnSound) return;

	static const int32 LockSemitones[] = { 0, 2, 4, 7, 9 };
	const int32 Index = FMath::Clamp(LockIndex, 0, UE_ARRAY_COUNT(LockSemitones) - 1);
	const float Pitch = FMath::Pow(2.0f, LockSemitones[Index] / 12.0f);

	// ロックは画面のUIに対する音なので、位置を持たない2D音で鳴らす
	UGameplayStatics::PlaySound2D(World.Get(), LockOnSound, 1.0f, Pitch);
}
