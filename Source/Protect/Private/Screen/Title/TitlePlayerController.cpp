#include "Screen/Title/TitlePlayerController.h"

#include <EnhancedInputComponent.h>
#include <EnhancedInputSubsystems.h>


void ATitlePlayerController::BeginPlay()
{
	Super::BeginPlay();

	// マッピングコンテキストの追加
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* SubSystem =
			LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			SubSystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void ATitlePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(StartAction, ETriggerEvent::Started, this, &ATitlePlayerController::HandleConfirm);
		EIC->BindAction(SelectAction, ETriggerEvent::Started, this, &ATitlePlayerController::HandleSelection);
	}
}

void ATitlePlayerController::HandleSelection(const FInputActionValue& Value)
{
	FVector2D Axis = Value.Get<FVector2D>();	// 入力方向を受け取る
	if (!TitleWidget) return;
	
	// メニュー選択移動(上下入力)
	TitleWidget->MoveSelection(Axis.Y);
	
	// ポップアップのページめくり(左右入力)
	TitleWidget->MovePopupPage(Axis.X);
	
}

void ATitlePlayerController::HandleConfirm()
{
	if (TitleWidget)
	{
		TitleWidget->ConfirmSelection();	
	}
}
