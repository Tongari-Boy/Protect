#include "Screen/Result/ResultWidget.h"

#include "Game/ProtectGameInstance.h"


void UResultWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// GameInstanceのFinalScoreをTextBlockのTextに代入
	if (UProtectGameInstance* GI = Cast<UProtectGameInstance>(GetGameInstance()))
	{
		if (ScoreText)
		{
			ScoreText->SetText(FText::AsNumber(GI->FinalScore));
		}
	}
}