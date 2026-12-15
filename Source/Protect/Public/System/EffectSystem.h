#pragma once

#include "CoreMinimal.h"
#include "Event/CustomCollisionEvent.h"

#include "EffectSystem.generated.h"

class UNiagaraSystem;


/**
*	エフェクトシステム
*/
UCLASS()
class PROTECT_API UEffectSystem : public UObject
{
	GENERATED_BODY()

public:
	// 初期化とエフェクトアセットの登録
	void Init(UWorld* InWorld,UNiagaraSystem* InStageEffect, UNiagaraSystem* InEnemyEffect, UNiagaraSystem* InKilledEffect, UNiagaraSystem* InDamageEffect);

	// 衝突イベントに応じたエフェクトの発生処理
	void HandleCollision(const FCustomCollisionEvent& Event);

private:

	// 各エフェクトアセットの格納郡
	UNiagaraSystem* StageEffect = nullptr;	// ステージ衝突用
	UNiagaraSystem* EnemyEffect = nullptr;	// 敵ヒット時用(消滅以外)
	UNiagaraSystem* KilledEffect = nullptr;	// 敵消滅用
	UNiagaraSystem* DamageEffect = nullptr; // プレイヤー被弾用

	// ワールドが破棄時の安全性考慮し、弱参照で保持
	TWeakObjectPtr<UWorld> World;
};
