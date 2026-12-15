#include "System/EffectSystem.h"

#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"


/**
*	初期化処理
*		UObjectではデフォルトでGetWorld()を持たないため、
*		外部(GameManager)から明示的に UWorld を渡して保持させる。
*
*		また、ワールド破棄時にこのシステムが残留した場合のダングリングポインタを防ぐため、
*		TWeakObjectPtrを採用している
*/
void UEffectSystem::Init(UWorld* InWorld,UNiagaraSystem* InStageEffect, UNiagaraSystem* InEnemyEffect, UNiagaraSystem* InKilledEffect, UNiagaraSystem* InDamageEffect)
{
	World = InWorld;
	StageEffect = InStageEffect;
	EnemyEffect = InEnemyEffect;
	KilledEffect = InKilledEffect;
	DamageEffect = InDamageEffect;
}

void UEffectSystem::HandleCollision(const FCustomCollisionEvent& Event)
{
	if (!World.IsValid()) return;

	UNiagaraSystem* EffectToSpawn = nullptr;

	/** 
	*	発生したイベントの種類から
	*		再生するエフェクトを決める
	* 
	*	[feature]現在はステージオブジェクトと敵の2種類のため、2値の判定で実装しているが、
	*			 今後イベントの種類が増えることを見越した実装にする
	*/
	switch (Event.Kind)
	{
	case ECollisionKind::StageHit:
		EffectToSpawn = StageEffect;
		break;
		
	case ECollisionKind::EnemyHit:
		EffectToSpawn = EnemyEffect;
		break;
		
	case ECollisionKind::EnemyKilled:	// 撃破: 爆発
		EffectToSpawn = KilledEffect;
		break;

	case ECollisionKind::PlayerDamaged:	// 被弾
		EffectToSpawn = DamageEffect;
		break;
		
	default:
		return;
	}

	if (!EffectToSpawn) return;

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		World.Get(),
		EffectToSpawn,
		Event.GetLocation(),
		FRotator::ZeroRotator,
		FVector(Event.ImpactScale)	// ボスのパーツなどは大きくする
	);
}