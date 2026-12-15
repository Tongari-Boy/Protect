#pragma once

#include "CoreMinimal.h"
#include "Player/PlayerObject.h"
#include "Player/ShipVisual.h"
#include "UObject/Object.h"

#include "ShipEffectSystem.generated.h"

class UWeaponSystem;
class USoundBase;
class UNiagaraSystem;
class UNiagaraComponent;
class UAudioComponent;


/**
 *	機体の演出(エフェクト・サウンド)の素材と調整値 
 */
USTRUCT(BlueprintType)
struct FShipEffectSettings
{
	GENERATED_BODY()
	
	//------------------------------------------
	//--- 位置(機体の中心からの相対位置。前方がx ---
	//---------------------------------------
	
	// エンジンの噴射口
	UPROPERTY(EditAnywhere, BlueprintReadWrite, category = "Position")
	FVector ThrusterOffset = FVector(-150.f,0.f,0.f);
	
	// 銃口
	UPROPERTY(EditAnywhere,BlueprintReadWrite,category = "Position")
	FVector MuzzleOffset = FVector(150.f,0.f,0.f);
	
	//--------------------------
	//--- エンジン(加速・減速) ---
	//------------------------
	
	// 通常時のエンジン音
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	USoundBase* EngineSound = nullptr;
	
	// 噴射のエフェクト(常に出し続ける)
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	UNiagaraSystem* ThrusterEffect = nullptr;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	FName ThrusterIntensityParam = TEXT("User.Intensity");
	
	// 加速を始めた時の音
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	USoundBase* BoostSound = nullptr;
	
	// 減速を始めた時の音
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	USoundBase* BrakeSound = nullptr;
	
	// スタミナを使い切った時の音
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	USoundBase* ExhaustedSound = nullptr;
	
	// 速度の範囲。PlayerObjectの最低値と最高値に合わせる
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	float MinSpeed = 10.f;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	float MaxSpeed = 1000.f;
	
	// 追従の速さ
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	float EngineResponse = 6.f;
	
	// エンジン音の高さ・音量の範囲。
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	float EnginePitchMin = 0.7f;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Engine")
	float EnginePitchMax = 0.7f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine")
	float EngineVolumeMin = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine")
	float EngineVolumeMax = 1.0f;
	
	// 噴射の強さ(最低速度の値を指定。最高速度は1.0。通常時でも出す。)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine")
	float ThrusterIntensityMin = 0.25f;	
	
	//-------------
	// --- 発射 ---
	//-----------
	
	// 通常弾の音
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shoot")
	USoundBase* NormalShootSound = nullptr;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Shoot")
	float NormalShootVolume = 0.7f;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Shoot")
	float NormalShootPitchVariance = 0.05f;	// 毎回高さをずらすための幅
	
	// 誘導弾の音(複数発射の際、1発ごとに音が高くなる)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shoot")
	USoundBase* HominghootSound = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shoot")
	float HomingShootVolume;
	
	//--------------
	// --- 溜め ---
	//-----------
	
	//　溜めている間の音(ロックする敵が増えるほど音が高くなる)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	USoundBase* ChargeLoopSound = nullptr;
	
	// 溜めている間のエフェクト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	UNiagaraSystem* ChargeEffect = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	FName ChargeIntensityParam = TEXT("User.Intensity");
	
	// ロックが最大数になった瞬間の音
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	USoundBase* ChargeFullSound = nullptr;
	
	// 一斉射撃を始める時のエフェクト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	UNiagaraSystem* ChargeReleaseEffect = nullptr;
	
	// 一斉射撃を始める時の音
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	USoundBase* ChargeReleaseSound = nullptr;
	
	// 溜め音の高さの範囲
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float ChargePitchMin = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float ChargePitchMax = 0.0f;
	
	// 溜めの追従の速さ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float ChargeResponse = 10.f;
	
	// 溜めを終えた後の音のフェードアウトの長さ(秒)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float ChargeFadeOutSec = 0.15;
};


/**
 *	機体の演出システム
 */
UCLASS()
class PROTECT_API UShipEffectSystem : public UObject
{
	GENERATED_BODY()
	
public:
	void Init(UWorld* InWorld,AShipVisual* InVisual,UPlayerObject* InPlayer,
		UWeaponSystem* InWeapon,const FShipEffectSettings& InSettings);
	
	// 更新(音の変化を滑らかに行うため、実時間のDeltaTimeを使用)
	void Update(float DeltaTime);
	
private:
	void UpdateEngine(float DeltaTime);
	void UpdateCharge(float DeltaTime);
	
	// 溜めの演出を始める・終わる
	void BeginChargeFx();
	void EndChargeFx();
	
	// 発射の通知を受け取る(WeaponSystemのデリケートに登録)
	void HandleNormalShoot();
	void HandleHomingFired(int32 ChargeIndex);
	void HandleChargeRelease(int32 Count);
	
	// 機体の位置で音を1回鳴らす
	void PlayOneShoot(USoundBase* Sound,float Volume = 1.f,float Pitch = 1.f) const;
	
	// 銃口のワールド座標
	FVector GetMuzzleWorldLocation() const;
	
	UPROPERTY()
	FShipEffectSettings Settings;
	
	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<AShipVisual> Visual;
	
	UPROPERTY()
	UPlayerObject* Player =	nullptr;
	
	UPROPERTY()
	UWeaponSystem* Weapon = nullptr;
	
	// エンジンの噴射エフェクトと音
	TWeakObjectPtr<UNiagaraComponent> ThrusterFx;
	TWeakObjectPtr<UAudioComponent> EngineAudio;
	
	// 溜めのエフェクトと音
	TWeakObjectPtr<UNiagaraComponent> ChargeFx;
	TWeakObjectPtr<UAudioComponent> ChargeAudio;
	
	// エンジンの強さ(0～1)
	float EngineAlpha = 0.f;
	
	// 溜めの強さ
	float ChargeAlpha = 0.f;
	
	// 状態変化(一瞬の音を変わった瞬間に鳴らすために使用)
	ESprintState PrevSprintState = ESprintState::Normal;
	bool bPrevExhausted = false;
	bool bPrevCharging = false;
	bool bPrevChargeFull = false;
};
