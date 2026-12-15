#include "Enemy/Types/EnemyObject_Sway.h"


void UEnemyObject_Sway::Init(const FVector& Pos, float InRadius, int32 Hp)
{
	Super::Init(Pos, InRadius, Hp);

	// スポーン位置のY/Zを、揺れの中心として覚えておく
	BaseY = Pos.Y;
	BaseZ = Pos.Z;
}

void UEnemyObject_Sway::Update(float DeltaTime, const FVector& PlayerPos, const FVector& PlayerCameraPos)
{
	Super::Update(DeltaTime, PlayerPos,PlayerCameraPos);
	if (!bIsActive) return;

	ElapsedTime += DeltaTime;

	FVector Pos = Transform.GetLocation();

	// X: プレイヤーの前方 KeepDistance の位置を目標に、補間しながら追従する
	//	出現時は遠くにスポーンさせておけば、自然に近づいてくる演出になる
	const float TargetX = PlayerPos.X + KeepDistance;
	Pos.X = FMath::FInterpTo(Pos.X, TargetX, DeltaTime, FollowInterpSpeed);
	
	if (!bLeaving)
	{
		// 通常: 基準位置を中心にゆっくり揺れる
		Pos.Y = BaseY + FMath::Sin(ElapsedTime * SwaySpeedY) * SwayAmplitudeY;
		Pos.Z = BaseZ + FMath::Sin(ElapsedTime * SwaySpeedZ) * SwayAmplitudeZ;

		if (ElapsedTime >= SwayTime)
		{
			bLeaving = true;

			// 画面上で今いる側へ抜ける(カメラはプレイヤーのYに追従するので、プレイヤーとのYの差で判断)
			LeaveDirection = (Pos.Y >= PlayerPos.Y) ? 1.f : -1.f;
		}
	}
	else
	{
		// 横へ加速しながら抜ける。揺れはとめる。
		LeaveElapsed += DeltaTime;
		LeaveSpeed = FMath::Min(LeaveSpeed + LeaveAcceleration * DeltaTime, MaxLeaveSpeed);
		Pos.Y += LeaveDirection * LeaveSpeed * DeltaTime;

		if (LeaveElapsed >= MaxLeaveTime)
		{
			bIsActive = false;
		}
	}
	
	
	Transform.SetLocation(Pos);
}
