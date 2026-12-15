#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

#include "GameHUD.generated.h"

class AGameManager;

/**
 *	ゲーム画面に常に出す表示を担うHUD
 */
UCLASS()
class PROTECT_API AGameHUD : public AHUD
{
	GENERATED_BODY()
	
public:
	virtual void DrawHUD() override;
	
private:
	// 四隅のカッコでロックオンを示すマーカー
	void DrawBrackets(const FVector2D& Center,float Half,const FLinearColor& Color);
	
	// GameManagerへの弱参照。HUDの方が先に作られる可能性を考慮し、DrawHUD()内で探して保持する
	TWeakObjectPtr<AGameManager> CahedGameManager;
};
