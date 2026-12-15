#include "Player/SpaceGamePlayerController.h"

#include <EnhancedInputComponent.h>
#include <EnhancedInputSubsystems.h>
#include <Kismet/GameplayStatics.h>
#include "Debug/DebugHUD.h"


void ASpaceGamePlayerController::BeginPlay()
{
	Super::BeginPlay();

	
	// マッピングコンテキストの追加
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	/**
	*	GameManagerの取得
	*		移動入力の受け渡し
	*/
	GameManager = Cast<AGameManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), AGameManager::StaticClass()));
}


void ASpaceGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		// 移動
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASpaceGamePlayerController::HandleMove);
		EIC->BindAction(MoveAction, ETriggerEvent::Completed, this, &ASpaceGamePlayerController::HandleMoveCompleted);
		// 加速/減速
		EIC->BindAction(SprintAction, ETriggerEvent::Triggered, this, &ASpaceGamePlayerController::HandleSprint);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASpaceGamePlayerController::HandleSprintCompleted);
		// 弾発射
		EIC->BindAction(FireAction, ETriggerEvent::Started,   this, &ASpaceGamePlayerController::HandleFirePressed);
		EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &ASpaceGamePlayerController::HandleFireReleased);
		EIC->BindAction(FireAction, ETriggerEvent::Canceled,  this, &ASpaceGamePlayerController::HandleFireReleased);
	}
	
	// デバックウィンドウ表示の切り替え
	InputComponent->BindKey(EKeys::F1,IE_Pressed,this,&ASpaceGamePlayerController::ToggleDebugWindow);
}

void ASpaceGamePlayerController::ToggleDebugWindow()
{
	if (ADebugHUD* DebugHUD = Cast<ADebugHUD>(GetHUD()))
	{
		DebugHUD->ToggleDebugWindow();
	}
}

void ASpaceGamePlayerController::HandleMove(const FInputActionValue& Value)
{
	FVector2D Axis = Value.Get<FVector2D>();
	if (GameManager && GameManager->GetPlayerObject())
	{
		GameManager->GetPlayerObject()->SetInputAxis(Axis.X, Axis.Y);
	}
}

void ASpaceGamePlayerController::HandleMoveCompleted(const FInputActionValue& Value)
{
	if (GameManager && GameManager->GetPlayerObject())
	{
		GameManager->GetPlayerObject()->SetInputAxis(0.f, 0.f);
	}
}

void ASpaceGamePlayerController::HandleSprint(const FInputActionValue& Value)
{
	float Sprint = Value.Get<float>();
	if (GameManager && GameManager->GetPlayerObject())
	{
		GameManager->GetPlayerObject()->SetInputSprint(Sprint);
	}
}

void ASpaceGamePlayerController::HandleSprintCompleted(const FInputActionValue& Value)
{
	if (GameManager && GameManager->GetPlayerObject())
	{
		GameManager->GetPlayerObject()->SetInputSprint(0.f);
	}
}

void ASpaceGamePlayerController::HandleFirePressed(const FInputActionValue& Value)
{
	if (GameManager && GameManager->GetWeaponSystem()) GameManager->GetWeaponSystem()->OnFirePressed();
}

void ASpaceGamePlayerController::HandleFireReleased(const FInputActionValue& Value)
{
	if (GameManager && GameManager->GetWeaponSystem()) GameManager->GetWeaponSystem()->OnFireReleased();
}
