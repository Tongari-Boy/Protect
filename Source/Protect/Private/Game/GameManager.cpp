#include "Game/GameManager.h"

#include "System/CollisionSystem.h"
#include "UI/ScoreWidget.h"
#include "Blueprint/UserWidget.h"
#include "Game/ProtectGameInstance.h"
#include <Kismet\GameplayStatics.h>

#include "DrawDebugHelpers.h"


/** コンストラクタ */
AGameManager::AGameManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

/**
*	初期化処理
*		各オブジェクトの初期化を行う
*/
void AGameManager::BeginPlay()
{
	Super::BeginPlay();

	/** Playerの初期化 */
	Player = NewObject<UPlayerObject>(this);
	Player->Init();
	Player->Radius = PlayerHitRadius;

	PlayerVisual = GetWorld()->SpawnActor<AShipVisual>(PlayerVisualClass);
	PlayerCamera = GetWorld()->SpawnActor<APlayerCamera>(PlayerCameraClass);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetViewTarget(PlayerCamera);

		if (UPlayerStaminaWidget* StaminaWidget = CreateWidget<UPlayerStaminaWidget>(PC, StaminaWidgetClass))
		{
			StaminaWidget->AddToViewport();
			Player->SetStaminaWidget(StaminaWidget);
		}
		if (UPlayerHPWidget* HPWidget = CreateWidget<UPlayerHPWidget>(PC, HPWidgetClass))
		{
			HPWidget->AddToViewport();
			Player->SetHPWidget(HPWidget);
		}
	}

	/** プレイヤーのBulletの初期化 */
	BulletManager = NewObject<UBulletManager>(this);
	BulletManager->Init(GetWorld(),BulletVisualClass);

	/** Stageの初期化 */
	StageManager = NewObject<UStageManager>(this);
	
	for (const FStageObjectGroup& Group : StageObjectGroups)
	{
		StageManager->SpawnGroup(GetWorld(),Group);
	}
	
	
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AFollowScenery::StaticClass(), Found);
	
	for (AActor* A : Found)
	{
		FollowSceneries.Add(Cast<AFollowScenery>(A));
	}

	/** 敵の初期化 */
	EnemyManager = NewObject<UEnemyManager>(this);
	EnemyManager->Init(GetWorld(), EnemyPhases);
	EnemyManager->OnBossDefeated.AddUObject(this,&AGameManager::HandleBossDefeated);
	
	/** 敵のBulletの初期化 */
	EnemyBulletManager = NewObject<UBulletManager>(this);
	EnemyBulletManager->Init(GetWorld(), EnemyBulletVisualClass);
	EnemyManager->SetEnemyBullets(EnemyBulletManager, EnemyBulletSpeed, EnemyBulletLifeTime);
	
	/** イベント関連 */
	EventBus = NewObject<UEventBus>(this);

	SoundSystem = NewObject<USoundSystem>(this);
	SoundSystem->Init(GetWorld(), CollisionSound_Player,CollisionSound_Enemy,KilledSound_Enemy,DamageSound_Player);

	EffectSystem = NewObject<UEffectSystem>(this);
	EffectSystem->Init(GetWorld(),CollisionEffect_Player,CollisionEffect_Enemy,KilledEffect_Enemy,DamageEffect_Player);

	ScoreSystem = NewObject<UScoreSystem>(this);
	
	FeedbackSystem = NewObject<UFeedbackSystem>(this);
	FeedbackSystem->Init(FeedbackTuning,PlayerCamera);
	
	/** ウェポンシステム */
	WeaponSystem = NewObject<UWeaponSystem>(this);
	WeaponSystem->Init(GetWorld(), Player, BulletManager, EnemyManager, WeaponTuning);
	WeaponSystem->OnLockAcquired.AddUObject(SoundSystem, &USoundSystem::PlayLockOnSound);
	SoundSystem->SetLockOnSound(LockOnSound);
	ShipEffectSystem = NewObject<UShipEffectSystem>(this);
	ShipEffectSystem->Init(GetWorld(),PlayerVisual,Player,WeaponSystem,ShipEffectSettings);

	/**
	*	イベント発火時のシステム郡
	*/
	EventBus->OnCollision.AddUObject(SoundSystem, &USoundSystem::HandleCollision);
	EventBus->OnCollision.AddUObject(EffectSystem, &UEffectSystem::HandleCollision);
	EventBus->OnCollision.AddUObject(ScoreSystem, &UScoreSystem::HandleCollision);
	EventBus->OnCollision.AddUObject(FeedbackSystem,&UFeedbackSystem::HandleCollision);
	EventBus->OnCollision.AddUObject(WeaponSystem, &UWeaponSystem::HandleCollision);	// 被弾で溜めを取り消す

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (UScoreWidget* ScoreWidget = CreateWidget<UScoreWidget>(PC, ScoreWidgetClass))
		{
			ScoreWidget->AddToViewport();
		}

		TimeWidget = CreateWidget<UTimeWidget>(PC, TimeWidgetClass);
		if(TimeWidget)
		{
			TimeWidget->AddToViewport();
		}
	}
	
	/* デバックウィンドウ関連 */
	DebugStats = NewObject<UDebugStatusSystem>(this);
	DebugStats->Init(GetWorld(),BulletManager);
	
	DebugStats->RegisterPool(TEXT("PlayerBullet"),
		[W = TWeakObjectPtr<UBulletManager>(BulletManager)]()
		{
			const UBulletManager* B = W.Get();
			return B ? B->GetPoolStats() : FDebugPoolStats();
		});
	
	DebugStats->RegisterPool(TEXT("EnemyBullet"),
		[W = TWeakObjectPtr<UBulletManager>(EnemyBulletManager)]()
		{
			const UBulletManager* B = W.Get();
			return B ? B->GetPoolStats() : FDebugPoolStats();
		});

	DebugStats->StartExport();	// プールの登録を全て済ましてから開始
	
	ElapsedTime = PlayTimeLimit;
}

/**
*	更新処理
*		各オブジェクトの更新を行う
*/
void AGameManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	// 実時間で動かすもの
	DebugStats->Update(DeltaTime);
	FeedbackSystem->Update(DeltaTime);
	ShipEffectSystem->Update(DeltaTime);
	
	if (bStageEnded) return;

	// ゲームの進行に使う時間。
	const float GameDelta = DeltaTime * FeedbackSystem->GetGameTimeScale();
	
	/** Playerの更新 */
	Player->Update(GameDelta);
	PlayerVisual->ApplyTransform(Player->Transform, Player->ModelTransform);
	PlayerCamera->Update(DeltaTime, Player->Transform, Player->GetCurrentSpeed());	// カメラは実時間で管理(ヒットストップ中も揺れるため)
	WeaponSystem->Update(GameDelta);
	
#if !UE_BUILD_SHIPPING
	if (bDrawPlayerHitSphere)
	{
		DrawDebugSphere(GetWorld(), Player->Transform.GetLocation(), Player->Radius, 16, FColor::Cyan);	
	}
#endif

	/**
	*	Bulletの更新
	*		Bulletの位置の更新などはBulletManager側で行う
	*/
	BulletManager->Update(GameDelta);

	/** ステージの更新 */
	StageManager->Update(GameDelta);
	
	for (AFollowScenery* S : FollowSceneries)
	{
		S->Update(Player->Transform.GetLocation());
	}

	/** 敵の更新 */
	EnemyManager->Update(GameDelta, Player->Transform.GetLocation(),PlayerCamera->GetActorLocation());
	EnemyBulletManager->Update(GameDelta);
	
	/* イベント、当たり判定 */
	TArray<FCustomCollisionEvent> Events;
	FCollisionSystem::CheckBulletVsStage(*BulletManager, *StageManager, Events);
	FCollisionSystem::CheckBulletVsEnemy(*BulletManager, *EnemyManager, Events);
	FCollisionSystem::CheckPlayerVsEnemy(*Player, *EnemyManager, Events);
	FCollisionSystem::CheckEnemyBulletVsPlayer(*EnemyBulletManager, *Player, Events);
	

	for (const FCustomCollisionEvent& Event : Events)
	{
		EventBus->Publish(Event);
	}
	
	UpdateZone(Player->Transform.GetLocation().X);
		
	// タイムリミットが有効なゾーンなら減らす
	if (bTimeLimitActive)
	{
		ElapsedTime -= GameDelta;
		if (TimeWidget)TimeWidget->ApplyTime(ElapsedTime);
		if (ElapsedTime <= 0.f)TransitionToResult();
	}

	if (Player->GetCurrentHp() <= 0) TransitionToResult();
}

// 終了処理
void AGameManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (DebugStats)DebugStats->Shutdown();
	Super::EndPlay(EndPlayReason);
}

void AGameManager::UpdateZone(float PlayerX)
{
	// 達成済みの最後のゾーンが現在のゾーンとなる
	int32 NewIndex = CurrentZoneIndex;
	for (int32 i = 0; i<Zones.Num(); i++)
	{
		if (PlayerX >= Zones[i].StartX) NewIndex = i;
	}
	if (NewIndex == CurrentZoneIndex || !Zones.IsValidIndex(NewIndex)) return;
	
	CurrentZoneIndex = NewIndex;
	bTimeLimitActive = Zones[NewIndex].bUseTimeLimit;
	
	// タイマーなしのゾーンでは、残り時間の表示も隠す
	if (TimeWidget)
	{
		TimeWidget->SetVisibility(bTimeLimitActive ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	
	// ゾーン切り替えのイベントとしてデバックウィンドウに記載
	if (DebugStats)
	{
		DebugStats->WriteEvent(FString::Printf(TEXT("ZoneEnter:%s"),*Zones[NewIndex].ZoneName.ToString()));
	}
}

// ボスの撃破エフェクトを見せる
void AGameManager::HandleBossDefeated()
{
	if (FeedbackSystem) FeedbackSystem->OnBossDefeated();
	// 演出の時間待つ
	GetWorldTimerManager().SetTimer(ClearTimerHandle,this,&AGameManager::TransitionToResult,ClearDelay,false);
	// デバックウィンドウにボス撃破を記載
	if (DebugStats) DebugStats->WriteEvent(TEXT("BossDefeated"));
}

void AGameManager::TransitionToResult()
{
	if (bStageEnded) return;	// 二重遷移の防止(時間切れかつHP0でも1回のみ)
	bStageEnded = true;
	
	/** GameInstanceのFinalScoreにScoreSytemが持っているスコアを渡す */
	if (UProtectGameInstance* GI = Cast<UProtectGameInstance>(GetGameInstance()))
	{
		GI -> FinalScore = ScoreSystem ? ScoreSystem->GetScore() : 0;
	}
	UGameplayStatics::OpenLevel(this,ResultLevelName);
}
