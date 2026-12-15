#include "Bullet/BulletManager.h"

#include "Stage/StageObject.h"


/**
	初期化処理
		弾の論理/物理プールを弾の最大数で作成する
		弾の最大数分の弾をレベル上へスポーンさせる
*/
void UBulletManager::Init(UWorld* World, TSubclassOf<ABulletVisual> VisualClass)
{
	BulletPool.Reserve(MaxBullets);
	VisualPool.Reserve(MaxBullets);

	for (int32 i = 0; i < MaxBullets; ++i)
	{
		BulletPool.Add(NewObject<UBulletObject>(this));
		VisualPool.Add(World->SpawnActor<ABulletVisual>(VisualClass));
	}
}

/**
	発射処理
		プールから空きスロットを探索し、
		空きがあった場合に弾1つに対しての初期化処理( BulleObject::FireInit() )を行う
*/
UBulletObject* UBulletManager::Fire(const FVector& Pos, const FVector& Dir, float Speed, float LifeTime)
{
	++FireRequestCount;
	
	// 空きスロットを線形探索
	for (int32 i = 0; i < MaxBullets; ++i)
	{
		if (!BulletPool[i]->bIsActive)
		{
			BulletPool[i]->FireInit(Pos, Dir,Speed,LifeTime);
			VisualPool[i]->SetVisualActive(true);
			return BulletPool[i];
		}
	}
	
	// 空きがない場合
	++FireRejectCount;
	return nullptr;
}

void UBulletManager::FireHoming(const FVector& Pos, const FVector& Dir, UStageObject* Target, 
	float TurnRateDeg, float Speed, float LifeTime)
{
	if (UBulletObject* Bullet = Fire(Pos,Dir,Speed,LifeTime))
	{
		Bullet->SetHoming(Target,TurnRateDeg);
	}
}

/** 
	更新処理
		弾1つ毎のUpdate,位置の適用を行う
		論理的に非アクティブな弾を見た目にも適用する
*/
void UBulletManager::Update(float DeltaTime)
{
	for (int32 i = 0; i < MaxBullets; ++i)
	{
		if (BulletPool[i]->bIsActive)
		{
			BulletPool[i]->Update(DeltaTime);
			VisualPool[i]->ApplyTransform(BulletPool[i]->Transform);
		}

		VisualPool[i]->SetVisualActive(BulletPool[i]->bIsActive);
	}
	
	PeakActiveCount = FMath::Max(PeakActiveCount, GetActiveCount());
}

/**
 *	アクティブな弾のカウント
 */
int32 UBulletManager::GetActiveCount() const
{
	int32 Count = 0;
	for (const UBulletObject* Bullet : BulletPool)
	{
		if (Bullet->bIsActive) ++Count;
	}
	return Count;
}

/**
 *	デバックウィンドウに出力する際のデータの受け取り関数の設定
 *		プールの登録はGameManagerで行う
 */
FDebugPoolStats UBulletManager::GetPoolStats() const
{
	FDebugPoolStats S;
	S.Capacity = GetCapacity();
	S.Active = GetActiveCount();
	S.Peak = GetPeakActiveCount();
	S.Requests = GetFireRequestCount();
	S.Rejected = GetFireRejectCount();
	return S;
}