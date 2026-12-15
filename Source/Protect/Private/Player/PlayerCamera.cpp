#include "Player/PlayerCamera.h"


/**
* コンストラクタ
*	カメラコンポーネントを作成し、初期値を設定する
*/
APlayerCamera::APlayerCamera()
{
	PrimaryActorTick.bCanEverTick = false;

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComp"));
	RootComponent = CameraComp;
	CurrentFOV = BaseFOV;
}

/**
* 更新処理
*	プレイヤの位置・速度に応じてカメラの位置・注視点・FOVを更新する
*/
void APlayerCamera::Update(float DeltaTime, const FTransform& PlayerTransform, float PlayerSpeed)
{
	FVector PlayerPos = PlayerTransform.GetLocation();

	// 追従を遅延つきで計算
	FVector TargetCameraPos = PlayerPos + FollowOffset;
	
	if (!bHasSmoothedPos)
	{
		SmoothedCameraPos = GetActorLocation();
		bHasSmoothedPos = true;
	}
	SmoothedCameraPos = FMath::VInterpTo(SmoothedCameraPos,TargetCameraPos,DeltaTime,FollowInterSpeed);
	
	FVector LookAtPos = PlayerPos + LookOffset;
	// 注視点をプレイヤより前方・下にずらし、画面中央をそこへ向ける
	FRotator NewRot = (LookAtPos - SmoothedCameraPos).Rotation();
	
	// 揺れ:画面の左右・上下に揺らす
	FVector ShakeOffset = FVector::ZeroVector;
	if (Impact > 0.f)
	{
		ShakeTime += DeltaTime * ShakeFrequency;
		const float Shake = Impact * Impact;
		const FRotationMatrix Axes(NewRot);
		
		ShakeOffset = (Axes.GetScaledAxis(EAxis::Y) * FMath::PerlinNoise1D(ShakeTime))
					+ (Axes.GetScaledAxis(EAxis::Z) * FMath::PerlinNoise1D(ShakeTime + 37.7f)) * (Shake * MaxShakeOffset);
		NewRot.Roll += FMath::PerlinNoise1D(ShakeTime + 91.3f) * Shake * MaxShakeRoll;
		
		Impact = FMath::Max(0.f, Impact - ImpactDecayPerSec * DeltaTime);
	}
	
	SetActorLocation(SmoothedCameraPos + ShakeOffset);
	SetActorRotation(NewRot);

	// 速度に応じてFOVを広げる
	float SpeedRatio = FMath::Clamp(PlayerSpeed / MaxSpeedReference, 0.f, 1.f);
	float TargetFOV = BaseFOV + MaxFOVBonus * SpeedRatio;
	CurrentFOV = FMath::FInterpTo(CurrentFOV, TargetFOV, DeltaTime, 2.0f);
	CameraComp->SetFieldOfView(CurrentFOV);
	
#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(101, 0.f, FColor::Yellow,
			FString::Printf(TEXT("Trauma %.3f  Decay %.2f"), Impact, ImpactDecayPerSec));
	}
#endif
}

void APlayerCamera::AddImpact(float Amount)
{
	Impact = FMath::Clamp(Impact + Amount,0.f,1.f);
}
