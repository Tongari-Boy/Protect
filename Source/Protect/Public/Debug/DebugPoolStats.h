#pragma once

#include "CoreMinimal.h"

/**
 *	オブジェクトプール1つ分の統計(デバック出力用)
 *	
 *	
 */
struct FDebugPoolStats
{
	int32 Capacity = 0;	// プールの総数
	int32 Active = 0;	// 使用中の数
	int32 Peak = 0;		// 同時使用数の最大値
	int32 Requests = 0; // 取得(発射)要求の累計
	int32 Rejected = 0;	// 空きがなく、拒否された回数の累計(=上限超過)
};
 

 

 

 

 
