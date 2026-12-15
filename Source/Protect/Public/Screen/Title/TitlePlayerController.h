#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "TitleWidget.h"

#include "TitlePlayerController.generated.h"


/**
 * 	タイトルレベル用のプレイヤコントローラ
 * 		
 */
UCLASS()
class PROTECT_API ATitlePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	// TitleWidgetへの参照
	UPROPERTY(BlueprintReadWrite,Category="UI")
	TObjectPtr<UTitleWidget> TitleWidget;
	
protected:
	/**
	 *	初期処理
	 *		InputMappingContextの登録・有効化
	 */
	virtual void BeginPlay() override;

	// 入力ハンドラのバインド
	virtual void SetupInputComponent() override;
	
private:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* StartAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* SelectAction;
	
	// 入力ハンドラ
	void HandleSelection(const FInputActionValue& Value);	// 選択
	void HandleConfirm();	// 決定
	
};