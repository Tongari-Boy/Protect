#include "System/FeedbackSystem.h"

void UFeedbackSystem::Init(const FFeedbackTuning& InTuning, APlayerCamera* ImCamera)
{
	Tuning = InTuning;
	Camera = ImCamera;
}

void UFeedbackSystem::Update(float RealDeltaTime)
{
	// ヒットストップ後のクールダウン
	if (CooldownRemaining > 0.f)
	{
		CooldownRemaining -= RealDeltaTime;
	}
	
	// 時間の倍率を変えている残り時間。0になったら通常の1に戻す
	if (TimeScaleRemaining > 0.f)
	{
		TimeScaleRemaining -= RealDeltaTime;
		if (TimeScaleRemaining <= 0.f)
		{
			TimeScaleRemaining = 0.f;
			TimeScaleValue = 1.f;
			CooldownRemaining = Tuning.HitStopCooldownSec; // 終わった時点からクールダウンを計り始める
		}
	}
	
	// 撃破コンボ
	if (ComboTimer > 0.f)
	{
		ComboTimer -= RealDeltaTime;
		if (ComboTimer <= 0.f)
		{
			ComboTimer = 0.f;
			ComboCount = 0;
		}
	}
}

/**
 *	衝突イベントに応じた手応えの発生
 *		Kindごとに揺れとヒットストップの強さを決める
 */
void UFeedbackSystem::HandleCollision(const FCustomCollisionEvent& Event)
{
	const float Scale = FMath::Max(Event.ImpactScale,0.f);
	
	switch (Event.Kind)
	{
	case ECollisionKind::StageHit:
	{
		// ステージオブジェクトは数が多いため、ヒットストップは起こさない
		RegisterCombo();
		const int32 Bonus = FMath::Clamp(ComboCount -1,0,Tuning.ComboBonusMax);
		AddImpact((Tuning.stageHitImpact + Bonus * Tuning.ComboImpactBonus) * Scale);
		break;
	}
	
	case ECollisionKind::EnemyHit:
		// 命中は、小さな揺れのみ
		AddImpact(Tuning.EnemyHitImpact * Scale);
		break;
		
	case ECollisionKind::EnemyKilled:
	{
		RegisterCombo();
		const int32 Bonus = FMath::Clamp(ComboCount -1,0,Tuning.ComboBonusMax);
		AddImpact((Tuning.EnemyKillImpact + Bonus * Tuning.ComboImpactBonus) * Scale);
		RequestTimeScale(Tuning.HitStopTimeScale,Tuning.KillHitStopSec,false);
		break;
	}
	
	case ECollisionKind::PlayerDamaged:
		// プレイヤー被弾でコンボリセット
		ComboCount = 0;
		ComboTimer = 0.f;
		AddImpact(Tuning.PlayerDamageImpact);
		RequestTimeScale(Tuning.HitStopTimeScale,Tuning.PlayerDamageHitStopSec,true);
		break;
		
	default:
		UE_LOG(LogTemp, Warning, TEXT("FeedbackSystem: collision event Kind is not set (Unknown)"));
		break;
	}
}

void UFeedbackSystem::OnBossDefeated()
{
	AddImpact(1.0f);
	RequestTimeScale(Tuning.BossDefeatTimeScale,Tuning.BossDefeatSlowMoSec,true);
}

float UFeedbackSystem::GetGameTimeScale() const
{
	return TimeScaleRemaining > 0.f ? TimeScaleValue : 1.f;
}

void UFeedbackSystem::AddImpact(float Amount)
{
	if (Amount <= 0.f) return;
	
	if (APlayerCamera* Cam = Camera.Get())
	{
		Cam->AddImpact(Amount);
	}
}

/**
 *	時間の倍率を変える要求
 * 
 *		@param Scale		倍率(小さいほど遅い) 
 *		@param DurationSec  続ける時間(実時間・秒)
 *		@param bForce		trueならクールダウン中でも上書きをする
 */
void UFeedbackSystem::RequestTimeScale(float Scale, float DurationSec, bool bForce)
{
	if (DurationSec <= 0.f) return;
	
	if (bForce)
	{
		TimeScaleValue = Scale;
		TimeScaleRemaining = DurationSec;
		return;
	}
	
	if (CooldownRemaining > 0.f)return;
	
	if (TimeScaleRemaining > 0.f)
	{
		TimeScaleValue = FMath::Min(TimeScaleValue,Scale);
		TimeScaleRemaining = FMath::Max(TimeScaleRemaining,DurationSec);
		return;
	}
	
	TimeScaleValue = Scale;
	TimeScaleRemaining = DurationSec;
}

void UFeedbackSystem::RegisterCombo()
{
	++ComboCount;
	ComboTimer = Tuning.ComboStopSec;
}
