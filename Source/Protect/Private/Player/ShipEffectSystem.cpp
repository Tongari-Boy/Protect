#include "Player/ShipEffectSystem.h"

#include "Player/ShipVisual.h"
#include "Player/WeaponSystem.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"


/**
 */
void UShipEffectSystem::Init(UWorld* InWorld, AShipVisual* InVisual, UPlayerObject* InPlayer,
	UWeaponSystem* InWeapon, const FShipEffectSettings& InSettings)
{
	World = InWorld;
	Visual = InVisual;
	Player = InPlayer;
	Weapon = InWeapon;
	Settings = InSettings;
	
	if (!World.IsValid() || !InVisual || !Player) return;
	
	// 取り付け先は、機体の根本のコンポーネント(傾きに合わせて動く)
	USceneComponent* Root = InVisual->GetRootComponent();
	
	// エンジン音
	if (Settings.EngineSound)
	{
		EngineAudio = UGameplayStatics::SpawnSoundAttached(
		Settings.EngineSound, Root, NAME_None, Settings.ThrusterOffset,
		EAttachLocation::KeepRelativeOffset,
		true,	// 機体が破壊されたら、音も止める
		Settings.EngineVolumeMin, Settings.EnginePitchMin,
		0.f, nullptr, nullptr,
		false);	// 自動で破棄しない(音量と高さを変え続けるため)
	}
	
	// 噴射のエフェクト
	if (Settings.ThrusterEffect)
	{
		ThrusterFx = UNiagaraFunctionLibrary::SpawnSystemAttached(
		Settings.ThrusterEffect, Root, NAME_None, Settings.ThrusterOffset, FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset,
		false,		// 自動で破棄しない
		true);
	}
	
	// 状態の初期値を実際の状態に合わせる
	PrevSprintState = Player->GetSprintState();
	bPrevExhausted = Player->IsSprintExhausted();
	
	// エンジンの強さの初期値を、実際の速度に合わせる
	const float Range = FMath::Max(Settings.MaxSpeed - Settings.MinSpeed, 1.f);
	EngineAlpha = FMath::Clamp((Player->GetCurrentSpeed() - Settings.MinSpeed) / Range, 0.f, 1.f);
	
	// 発射の通知を受け取る
	if (Weapon)
	{
		Weapon->OnNormalShot.AddUObject(this, &UShipEffectSystem::HandleNormalShoot);
		Weapon->OnHomingFired.AddUObject(this, &UShipEffectSystem::HandleHomingFired);
		Weapon->OnChargeFired.AddUObject(this, &UShipEffectSystem::HandleChargeRelease);
	}
}

void UShipEffectSystem::Update(float DeltaTime)
{
	if (!Player || !Visual.IsValid()) return;
	
	UpdateEngine(DeltaTime);
	UpdateCharge(DeltaTime);
}

//----------------
// エンジン
//----------------
void UShipEffectSystem::UpdateEngine(float DeltaTime)
{
	const float Range = FMath::Max(Settings.MaxSpeed - Settings.MinSpeed,1.f);
	const float TargetAlpha = FMath::Clamp((Player->GetCurrentSpeed() - Settings.MinSpeed) / Range, 0.f, 1.f);
	EngineAlpha = FMath::FInterpTo(EngineAlpha,TargetAlpha,DeltaTime,Settings.EngineResponse);
	
	if (UAudioComponent* Audio = EngineAudio.Get())
	{
		Audio->SetPitchMultiplier(FMath::Lerp(Settings.EnginePitchMin, Settings.EnginePitchMax, EngineAlpha));
		Audio->SetVolumeMultiplier(FMath::Lerp(Settings.EngineVolumeMin, Settings.EngineVolumeMax, EngineAlpha));
	}

	if (UNiagaraComponent* Fx = ThrusterFx.Get())
	{
		Fx->SetVariableFloat(Settings.ThrusterIntensityParam,
			FMath::Lerp(Settings.ThrusterIntensityMin, 1.f, EngineAlpha));
	}

	// ---- 状態が変わった瞬間の音 ----
	const ESprintState State = Player->GetSprintState();
	if (State != PrevSprintState)
	{
		// 通常に戻った時(State == Normal)は、鳴らさない
		if (State == ESprintState::Boost)		PlayOneShoot(Settings.BoostSound);
		else if (State == ESprintState::Brake)	PlayOneShoot(Settings.BrakeSound);
		PrevSprintState = State;
	}

	// スタミナ切れ(使い切った瞬間だけ)。加速中に使い切ると、状態は通常に戻るので、これで合図になる
	const bool bExhausted = Player->IsSprintExhausted();
	if (bExhausted && !bPrevExhausted)
	{
		PlayOneShoot(Settings.ExhaustedSound);
	}
	bPrevExhausted = bExhausted;
}

//-----------------
// 溜め
//-----------------
void UShipEffectSystem::UpdateCharge(float DeltaTime)
{
	if (!Weapon) return;

	const bool bCharging = Weapon->IsCharging();

	if (bCharging && !bPrevCharging)
	{
		BeginChargeFx();
	}
	else if (!bCharging && bPrevCharging)
	{
		EndChargeFx();
	}
	bPrevCharging = bCharging;

	if (!bCharging)
	{
		bPrevChargeFull = false;
		return;
	}

	// ロックの数(0〜最大数)の割合を、なめらかに追いかける(ロックが増えた時、音が階段でなく滑るように上がる)
	const int32 MaxLocks = FMath::Max(Weapon->GetMaxLocks(), 1);
	const int32 Locks = Weapon->GetLocks().Num();
	ChargeAlpha = FMath::FInterpTo(ChargeAlpha, static_cast<float>(Locks) / MaxLocks, DeltaTime, Settings.ChargeResponse);

	if (UAudioComponent* Audio = ChargeAudio.Get())
	{
		Audio->SetPitchMultiplier(FMath::Lerp(Settings.ChargePitchMin, Settings.ChargePitchMax, ChargeAlpha));
	}

	if (UNiagaraComponent* Fx = ChargeFx.Get())
	{
		Fx->SetVariableFloat(Settings.ChargeIntensityParam, ChargeAlpha);
	}

	// ロックが最大数になった瞬間に、満タンの合図を鳴らす
	const bool bFull = (Locks >= MaxLocks);
	if (bFull && !bPrevChargeFull)
	{
		PlayOneShoot(Settings.ChargeFullSound);
	}
	bPrevChargeFull = bFull;
}

void UShipEffectSystem::BeginChargeFx()
{
	if (!Visual.IsValid()) return;

	ChargeAlpha = 0.f;
	USceneComponent* Root = Visual->GetRootComponent();

	// 溜め音: 銃口から鳴る。終わった時にフェードアウトして、自動で破棄される
	if (Settings.ChargeLoopSound)
	{
		ChargeAudio = UGameplayStatics::SpawnSoundAttached(
			Settings.ChargeLoopSound, Root, NAME_None, Settings.MuzzleOffset,
			EAttachLocation::KeepRelativeOffset,
			true, 1.f, Settings.ChargePitchMin,
			0.f, nullptr, nullptr,
			true);
	}

	// 溜めのエフェクト: 銃口に取り付ける。終わったら止めると、残っている粒が消えてから自動で破棄される
	if (Settings.ChargeEffect)
	{
		ChargeFx = UNiagaraFunctionLibrary::SpawnSystemAttached(
			Settings.ChargeEffect, Root, NAME_None, Settings.MuzzleOffset, FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			true,
			true);
	}
}

void UShipEffectSystem::EndChargeFx()
{
	if (UAudioComponent* Audio = ChargeAudio.Get())
	{
		Audio->FadeOut(Settings.ChargeFadeOutSec, 0.f);	// ぷつっと切れないよう、短くフェードアウト
	}
	ChargeAudio.Reset();

	if (UNiagaraComponent* Fx = ChargeFx.Get())
	{
		Fx->Deactivate();	// 新しい粒を出さなくする。出ている粒は、自然に消える
	}
	ChargeFx.Reset();

	ChargeAlpha = 0.f;
}


// ---------------
// 発射の音
// ---------------

/** 通常弾: 毎回、高さを少しずらす(同じ音が機械的に連続するのを防ぐ) */
void UShipEffectSystem::HandleNormalShoot()
{
	const float Variance = Settings.NormalShootPitchVariance;
	PlayOneShoot(Settings.NormalShootSound, Settings.NormalShootVolume,
		FMath::FRandRange(1.f - Variance, 1.f + Variance));
}

/**
 *	誘導弾: 一斉発射の中で、1発ごとに音階で高くなる
 *		ロックした時の音(ド→レ→ミ→ソ→ラ)と同じ音階で、「ロックした順番に飛んでいく」ことが耳で分かる
 */
void UShipEffectSystem::HandleHomingFired(int32 VolleyIndex)
{
	static const int32 Semitones[] = { 0, 2, 4, 7, 9 };
	const int32 Index = FMath::Clamp(VolleyIndex, 0, UE_ARRAY_COUNT(Semitones) - 1);

	PlayOneShoot(Settings.HominghootSound, Settings.HomingShootVolume,
		FMath::Pow(2.0f, Semitones[Index] / 12.0f));
}

/** 溜めを離した瞬間: 解放の音と、銃口の一瞬のエフェクト */
void UShipEffectSystem::HandleChargeRelease(int32 Count)
{
	PlayOneShoot(Settings.ChargeReleaseSound);
	
	if (Settings.ChargeReleaseEffect && World.IsValid())
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World.Get(), Settings.ChargeReleaseEffect, GetMuzzleWorldLocation());
	}
}

//-------------------
// 共通
//-------------------

void UShipEffectSystem::PlayOneShoot(USoundBase* Sound, float Volume, float Pitch) const
{
	if (!Sound || !World.IsValid() || !Visual.IsValid()) return;
	
	UGameplayStatics::PlaySoundAtLocation(
		World.Get(),Sound,Visual->GetActorLocation(),FRotator::ZeroRotator,Volume,Pitch);
}

FVector UShipEffectSystem::GetMuzzleWorldLocation() const
{
	if (!Visual.IsValid()) return FVector::ZeroVector;
	
	// 機体の傾きを含めて、相対位置をワールド座標にする
	return Visual->GetActorTransform().TransformPositionNoScale(Settings.MuzzleOffset);
}