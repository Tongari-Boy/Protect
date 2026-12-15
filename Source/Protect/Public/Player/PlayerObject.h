#pragma once

#include "CoreMinimal.h"
#include "Core/GameObjectBase.h"
#include "PlayerStaminaWidget.h"
#include "PlayerHPWidget.h"

#include "PlayerObject.generated.h"


/**
 *	加速・減速の状態。スタミナ切れの場合、入力があってもNormalとなる。
 */
enum class ESprintState : uint8
{
	Normal,		// 通常(入力なし、またはスタミナ切れ)
	Boost,		// 加速
	Brake,		// 減速
};


/**
 * プレイヤの論理クラス
 *		入力の受け取り、入力に応じた処理を行い、見た目に反映させる
 *		また、体力、スタミナもここで管理する
 */
UCLASS()
class PROTECT_API UPlayerObject : public UGameObjectBase
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Update(float DeltaTime) override;

	// 入力はGameManagerから受け取る
	void SetInputAxis(float Horizontal, float Vertical);
	void SetInputSprint(float Sprint);

	void SetStaminaWidget(UPlayerStaminaWidget* Widget) { PlayerStaminaWidget = Widget; };
	void SetHPWidget(UPlayerHPWidget* Widget) { PlayerHPWidget = Widget; };

	void SubtractHp(int32 Amount);
	int32 GetCurrentHp() const { return CurrentHp; }
	int32 GetMaxHp() const { return MaxHp; }
	bool IsInvincible() const { return InvincibleTimer > 0.f; }
	float GetCurrentSpeed() const { return MoveSpeed; }
	float Radius = 150.0f;	// プレイヤの当たり判定に用いる半径
	
	// 溜め撃ちを始められるスタミナ量か
	bool CanStartCharge(float MinStamina) const {return bIsSprint && SprintStamina >= MinStamina;}
	//	ブーストと共有のスタミナを減らす
	void DrainStamina(float Amount);
	float GetStamina() const {return SprintStamina;}
	// 溜め中は、スタミナの自然回復を行わないため、フラグを立てる
	void SetCharging(bool bCharging) { bIsCharging = bCharging; }
	
	ESprintState GetSprintState() const
	{
		if (!bIsSprint) return ESprintState::Normal;
		if (InputSprint > 0.f)return ESprintState::Boost;
		if (InputSprint < 0.f)return ESprintState::Brake;
		
		return ESprintState::Normal;
	}
	
	// スタミナを使い切ってから満タンに戻るまでは、true
	bool IsSprintExhausted() const {return !bIsSprint;}

private:
	float MoveSpeed = 200.0f;
	float InputH = 0.f;
	float InputV = 0.f;
	float InputSprint = 0.0f;
	bool bIsCharging = false; // 弾発射のチャージ中か

	const float MaxSprintStamina = 100.f;
	float SprintStamina = 100.f;
	bool bIsSprint = true;
	UPROPERTY()
	UPlayerStaminaWidget* PlayerStaminaWidget;

	int32 MaxHp = 10;
	int32 CurrentHp = 10;
	float InvincibleTimer = 0.f;
	const float InvincibleDuration = 1.0f;	// 無敵時間
	UPROPERTY()
	UPlayerHPWidget* PlayerHPWidget;
};
