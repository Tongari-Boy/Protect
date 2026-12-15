#include "Enemy/EnemyVisual.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Components/MeshComponent.h"

// コンストラクタ
AEnemyVisual::AEnemyVisual()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	RootComponent = MeshComp;
	MeshComp->SetRelativeScale3D(FVector(1.0f));

	SetVisualActive(false);
}

// Transformの適用(更新処理)
void AEnemyVisual::ApplyTransform(const FTransform& WorldTransform)
{
	SetActorTransform(WorldTransform);
}

void AEnemyVisual::SetVisualActive(bool bActive)
{
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
}

void AEnemyVisual::PlayHitFlash()
{
	UE_LOG(LogTemp, Warning, TEXT("[Flash] 3 PlayHitFlash: %s"), *GetName());
	EnsureDynamicMaterials();
	HitFlashRemaining = HitFlashDuration;
	ApplyHitFlash(1.0f);
}

void AEnemyVisual::UpdateHitFlash(float DeltaTime)
{
	if (HitFlashRemaining <= 0.f) return;
	
	HitFlashRemaining = FMath::Max(0.f,HitFlashRemaining - DeltaTime);
	
	// 2乗にして、最初に素早く暗くなる形にする
	ApplyHitFlash(FMath::Square(HitFlashRemaining / HitFlashDuration));
}

void AEnemyVisual::EnsureDynamicMaterials()
{
	if (bDynamicMaterialsCreated)return;
	bDynamicMaterialsCreated = true;
	
	// MeshCompだけでなく、このActorがもつ全てのメッシュを対象にする
	//	BPでメッシュを子コンポーネントにしている場合、MeshCompだけを見ると、マテリアルが一つも見つからないため
	TArray<UMeshComponent*> Meshes;
	GetComponents<UMeshComponent>(Meshes);
	
	for (UMeshComponent* Mesh : Meshes)
	{
		for (int32 i=0;i<Mesh->GetNumMaterials();i++)
		{
			if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(i))
			{
				DynamicMaterials.Add(MID);
			}
		}
	}
	
	UE_LOG(LogTemp, Log, TEXT("EnemyVisual %s: created %d dynamic materials"), *GetName(), DynamicMaterials.Num());
}

void AEnemyVisual::ApplyHitFlash(float Amount)
{
	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("HitFlash"),Amount);
		}
	}
}
