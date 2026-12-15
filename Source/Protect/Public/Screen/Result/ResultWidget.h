#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include <Components/TextBlock.h>

#include "ResultWidget.generated.h"


/**
*	リザルトレベルのウィジェット
*/
UCLASS()
class PROTECT_API UResultWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	/**
	 *	コンストラクタ
	 *		ゲームスコアを表示する
	 */
	virtual void NativeConstruct() override;
	
	UPROPERTY(meta = (BindWidget))
	UTextBlock* ScoreText; // スコア用のテキスト
};
