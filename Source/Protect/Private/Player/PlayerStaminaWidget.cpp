#include "Player/PlayerStaminaWidget.h"

#include "Materials/MaterialInstanceDynamic.h"


// Imageコンポーネントから動的マテリアルを作成/取得
void UPlayerStaminaWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (StaminaImage)
	{
		DynamicMaterial = StaminaImage->GetDynamicMaterial();
	}
}

// スタミナの割合を画像に適用する関数
void UPlayerStaminaWidget::SetStaminaPercent(float InPercent)
{
	if (DynamicMaterial)
	{
		float ClampedPercent = FMath::Clamp(InPercent, 0.0f, 1.0f);

		// マテリアルのパラメータ名 "Percent" にスタミナの割合を設定
		DynamicMaterial->SetScalarParameterValue(TEXT("Percent"), ClampedPercent);
	}
}

void UPlayerStaminaWidget::SetExhausted(bool bInExhausted)
{
	if (bInExhausted == bLastExhausted) return;
	bLastExhausted = bInExhausted;
	
	if (DynamicMaterial)
	{
		// マテリアルのパラメータ名と、大文字・小文字まで一致させる
		DynamicMaterial->SetScalarParameterValue(TEXT("Exhausted"), bInExhausted ? 1.0f : 0.0f);
	}
}
