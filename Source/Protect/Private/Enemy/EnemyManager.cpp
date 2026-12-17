#include "Enemy/EnemyManager.h"

#include "Enemy/Boss/EnemyObject_Boss.h"
#include "Enemy/Boss/BossWeakPoint.h"
#include "Enemy/Types/EnemyObject_Attack.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/PlayerController.h"


void UEnemyManager::Init(UWorld* InWorld, const TArray<FEnemyPhase>& InPhases)
{
	World = InWorld;
	Phases = InPhases;
}

void UEnemyManager::Update(float DeltaTime, const FVector& PlayerPos,const FVector& PlayerCameraPos)
{
	// フェーズ発動
	for (FEnemyPhase& Phase : Phases)
	{
		if (!Phase.bTriggered && PlayerPos.X >= Phase.TriggerX)
		{
			Phase.bTriggered = true;
			TriggerPhase(Phase);
		}
	}
	
	// 全員のUpdate(弱点パーツの1フレームのズレをなくすため)
	for (int32 i=0;i<ActiveObjects.Num();++i)
	{
		ActiveObjects[i]->Update(DeltaTime,PlayerPos,PlayerCameraPos);
	}
	
	// 退場中の敵が画面外にいたら、非アクティブにする
	for (UEnemyObject* Enemy : ActiveObjects)
	{
		if (Enemy->bIsActive && Enemy->ShouldDespawnWhenOffScreen() && IsOffScreen(Enemy->Transform.GetLocation()))
		{
			Enemy->bIsActive = false;
		}
	}
	
	// 発射要求
	if (EnemyBullets)
	{
		for (UEnemyObject* Enemy : ActiveObjects)
		{
			if (!Enemy->bIsActive || !Enemy->ConsumeFireRequest()) continue;
			const FVector Origin = Enemy->Transform.GetLocation();
			
			// 発射エフェクト
			
			// 発射する方向の決定
			const FVector Dir = Enemy->GetFireDirection(PlayerPos);
			EnemyBullets->Fire(Origin, Dir, EnemyBulletSpeed, EnemyBulletLifeTime);
		}
	}

	// 非アクティブな敵の破棄・見た目への反映
	for (int32 i = ActiveObjects.Num() - 1; i >= 0; --i)
	{
		if (!ActiveObjects[i]->bIsActive)
		{
			if (Cast<UEnemyObject_Boss>(ActiveObjects[i]))
			{
				OnBossDefeated.Broadcast();
			}
			ActiveVisuals[i]->Destroy();
			ActiveObjects.RemoveAt(i);
			ActiveVisuals.RemoveAt(i);
			continue;
		}

		ActiveVisuals[i]->ApplyTransform(ActiveObjects[i]->Transform);
		
		if (ActiveObjects[i]->ConsumeHitFlash())
		{
			ActiveVisuals[i]->PlayHitFlash();
			UE_LOG(LogTemp, Warning, TEXT("[Flash] 2 Consume=true: %s"), *ActiveObjects[i]->GetName());
		}
		ActiveVisuals[i]->UpdateHitFlash(DeltaTime);
	}
#if !UE_BUILD_SHIPPING
	if (bDrawCollisionDebug && World.IsValid())
	{
		for (const UEnemyObject* Enemy : ActiveObjects)
		{
			if (Enemy->bCollidable)
			{
				DrawDebugSphere(World.Get(), Enemy->Transform.GetLocation(), Enemy->Radius, 12, FColor::Red);
			}
		}
	}
#endif
}

void UEnemyManager::TriggerPhase(FEnemyPhase& Phase)
{
	if (!World.IsValid())return;

	for (const FEnemySpawnInfo& Info : Phase.Enemies)
	{
		UEnemyObject* Enemy = SpawnEnemy(Info.EnemyClass,Info.VisualClass,Info.SpawnPosition,Info.Radius,Info.Hp);
		if (!Enemy)continue;
		
		if (UEnemyObject_Attack* Attacker = Cast<UEnemyObject_Attack>(Enemy))
		{
			Attacker->SetupFire(Info.FireInterval,Info.FireDelay,Info.MaxFireDistance);
			Attacker->SetupAim(Info.bAimAtPlayer,Info.FireDirection);
		}
		
		// ボスなら弱点パーツを本体の直後に生成して紐づける
		if (UEnemyObject_Boss* Boss = Cast<UEnemyObject_Boss>(Enemy))
		{
			for (const FBossPartInfo& PartInfo : Info.Parts)
			{
				UBossWeakPoint* Part = Cast<UBossWeakPoint>(SpawnEnemy(
					UBossWeakPoint::StaticClass(),PartInfo.VisualClass,
					Info.SpawnPosition + PartInfo.LocalOffSet,PartInfo.Radius,PartInfo.Hp));
				
				if (Part)
				{
					Part->SetupPart(Boss,PartInfo.LocalOffSet);
					Part->SetupFire(PartInfo.FireInterval, PartInfo.FireDelay, PartInfo.MaxFireDistance);
					Boss->RegisterPart(Part);
				}
			}
		}
	}
}

UEnemyObject* UEnemyManager::SpawnEnemy(TSubclassOf<UEnemyObject>EnemyClass,TSubclassOf<AEnemyVisual>VisualClass,
	const FVector& Pos,float Radius,int32 Hp)
{
	if (!World.IsValid() || !EnemyClass) return nullptr;
	
	UEnemyObject* Enemy = NewObject<UEnemyObject>(this,EnemyClass);
	Enemy->Init(Pos,Radius,Hp);
	ActiveObjects.Add(Enemy);
	
	AEnemyVisual* Visual = World->SpawnActor<AEnemyVisual>(VisualClass);
	Visual->ApplyTransform(Enemy->Transform);
	Visual->SetVisualActive(true);
	ActiveVisuals.Add(Visual);
	
	return Enemy;
}

bool UEnemyManager::IsOffScreen(const FVector& WorldPos) const
{
	APlayerController* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
	if (!PC) return false;	// 判定できない時は消さない

	int32 SizeX = 0, SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	
	// カメラの後ろにある場合などはfalseが返る。
	FVector2D ScreenPos;
	if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPos, false))
	{
		return true;
	}
	
	// 敵の大きさ分のピクセル。
	const float Margin = 300.f;
	return ScreenPos.X < -Margin || ScreenPos.X > SizeX + Margin
	|| ScreenPos.Y < -Margin || ScreenPos.Y > SizeY + Margin;
}

void UEnemyManager::SetEnemyBullets(UBulletManager* InBullets, float InSpeed, float InLifeTime)
{
	EnemyBullets = InBullets;
	EnemyBulletSpeed = InSpeed;
	EnemyBulletLifeTime = InLifeTime;
}
