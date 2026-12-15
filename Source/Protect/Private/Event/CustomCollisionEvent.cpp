#include "Event/CustomCollisionEvent.h"

#include "Enemy/EnemyObject.h"
#include "Stage/StageObject.h"
#include "Player/PlayerObject.h"

FVector FCustomCollisionEvent::GetLocation() const
{
	if (EnemyObject) return EnemyObject->Transform.GetLocation();
	if (StageObject) return StageObject->Transform.GetLocation();
	if (PlayerObject) return PlayerObject->Transform.GetLocation();
	return FVector::ZeroVector;
}