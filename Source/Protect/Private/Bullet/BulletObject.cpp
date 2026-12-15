#include "Bullet/BulletObject.h"

#include "Stage/StageObject.h"


/**
	発射時の初期化
　		BulletManager::Fireに呼ばれる
		アクティブをオンにし、プレイヤの位置まで移動

		@param StartPos		発射位置
		@param Dir			発射方向
*/
void UBulletObject::FireInit(const FVector& StartPos, const FVector& Dir, float Speed, float LifeTime)
{
	bIsActive = true;
	Transform.SetLocation(StartPos);
	Velocity = Dir * Speed; // 速度を設定
	LifeTimer = LifeTime; // 寿命をリセット
	
	// プールで再利用されるため、前回の誘導を消す
	HomingTarget = nullptr;
	TurnRateDeg = 0.f;
}

/**
	更新処理
		フレーム毎の弾の位置の計算と適用
		寿命タイマーを減らす
*/
void UBulletObject::Update(float DeltaTime)
{
	// 通常アクティブでない弾は呼ばれないが、念のためアクティブかどうか判定する
	if (!bIsActive) return;
	
	// 誘導弾：的の方へ少しずつ曲げる
	if (TurnRateDeg > 0.f)
	{
		const UStageObject* Target = HomingTarget.Get();
		if (Target && Target->bIsActive)
		{
			const float Speed = Velocity.Size();
			const FVector ToTarget = (Target->Transform.GetLocation() - Transform.GetLocation()).GetSafeNormal();
			Velocity = FMath::VInterpNormalRotationTo(Velocity.GetSafeNormal(),ToTarget,DeltaTime,TurnRateDeg) * Speed;
		}
	}

	FVector Pos = Transform.GetLocation();
	Pos += Velocity * DeltaTime;
	Transform.SetLocation(Pos);

	LifeTimer -= DeltaTime;
	if (LifeTimer <= 0.f)
	{
		bIsActive = false;	// 実際のプール返却は、BulletManager::Updateで行うが、ここでも明示的に無効化する
	}
}