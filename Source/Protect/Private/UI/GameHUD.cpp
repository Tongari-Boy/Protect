#include "UI/GameHUD.h"

#include "Player/WeaponSystem.h"
#include "Game/GameManager.h"
#include "Enemy/EnemyObject.h"
#include "Kismet/GameplayStatics.h"

void AGameHUD::DrawHUD()
{
	Super::DrawHUD();
	
	if (!Canvas) return;
	
	// GameManagerを見つけてなければ探す
	if (!CahedGameManager.IsValid())
	{
		CahedGameManager = Cast<AGameManager>(
			UGameplayStatics::GetActorOfClass(GetWorld(),AGameManager::StaticClass()));
	}
	if (!CahedGameManager.IsValid()) return;
	
	UWeaponSystem* Weapon = CahedGameManager->GetWeaponSystem();
	APlayerController* PC = GetOwningPlayerController();
	if (!Weapon || !PC) return;
	
	const FLinearColor LockColor(1.0f,0.15f,0.15f,1.f);
	
	for (const FLockedTarget& Lock : Weapon->GetLocks())
	{
		const UEnemyObject* Target = Lock.Target.Get();
		if (!Target) continue;

		// 敵の位置を、画面の座標に変換する(カメラの後ろにある場合は、描かない)
		FVector2D ScreenPos;
		if (!PC->ProjectWorldLocationToScreen(Target->Transform.GetLocation(), ScreenPos, false)) continue;

		// ロックした直後は、大きく・白く表示し、0.15秒で標準の大きさ・赤に落ち着く
		//	Pop: ロック直後は 1.0、0.15秒後に 0.0
		const float Pop = FMath::Clamp(1.f - Lock.Age / 0.15f, 0.f, 1.f);
		const float Half = 40.f * (1.f + 1.5f * Pop);
		const FLinearColor Color = FMath::Lerp(LockColor, FLinearColor::White, Pop);

		DrawBrackets(ScreenPos, Half, Color);
	}
}

/**
 *	四隅のカッコ(コーナーブラケット)を描く
 *
 *	[形]
 *		┌─      ─┐
 *		│          │
 *		└─      ─┘
 *		各隅から、縦と横に短い線を1本ずつ引く。4隅 × 2本 = 8本
 *
 *	@param Center	中心の画面座標
 *	@param Half		中心から隅までの距離(ピクセル)
 */
void AGameHUD::DrawBrackets(const FVector2D& Center, float Half, const FLinearColor& Color)
{
	const float Arm = Half * 0.45f;		// 隅から伸びる線の長さ
	const float Thickness = 3.f;

	// sx, sy は、どの隅か(-1 = 左/上、+1 = 右/下)
	for (int32 sx = -1; sx <= 1; sx += 2)
	{
		for (int32 sy = -1; sy <= 1; sy += 2)
		{
			const float CornerX = Center.X + sx * Half;
			const float CornerY = Center.Y + sy * Half;

			// 横の線(隅から、内側へ)
			DrawLine(CornerX, CornerY, CornerX - sx * Arm, CornerY, Color, Thickness);
			// 縦の線(隅から、内側へ)
			DrawLine(CornerX, CornerY, CornerX, CornerY - sy * Arm, Color, Thickness);
		}
	}
}