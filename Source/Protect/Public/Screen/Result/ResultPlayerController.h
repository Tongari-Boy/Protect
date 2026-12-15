#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"

#include "ResultPlayerController.generated.h"

class FResultWidget;


/**
 *	リザルトレベル用のプレイヤコントローラ
 */
UCLASS()
class PROTECT_API AResultPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:
	/**
	 *	初期化
	 *		InputMappingContextの登録・有効化
	 */
	virtual void BeginPlay() override;

	/**
	 *	入力ハンドラのバインド
	 */
	virtual void SetupInputComponent() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* StartAction;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow")
	FName TitleLevelName = "Lvl_Title";	// タイトルレベルの名前

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UResultWidget> ResultWidgetClass;	// リザルトのウィジェットへの参照


	// 入力ハンドラ
	void HandleReturn(const FInputActionValue& Value); 	// タイトルレベルを開く
};
