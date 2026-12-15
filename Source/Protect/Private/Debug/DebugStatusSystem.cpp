#include "Debug/DebugStatusSystem.h"

#include "Bullet/BulletManager.h"
#include "HAL/PlatformMemory.h"			// OSからメモリ情報の取得
#include "HAL/PlatformTime.h"			// 実時間の取得
#include "HAL/FileManager.h"			// IFileManager : ファイルを書き出す
#include "HAL/IConsoleManager.h"		// TAutoConsoleVariable : コンソール変数
#include "Misc/App.h"					// FApp : プロジェクト名・ビルド構成
#include "Misc/CommandLine.h"			// FCommandLine : 起動引数
#include "Misc/DateTime.h"				// FDateTime : ファイル名・開始時刻
#include "Misc/EngineVersion.h"			// FEngineVersion : エンジンのバージョン
#include "Misc/Parse.h"					// FParse : 起動引数の判定
#include "Misc/Paths.h"					// FPaths : Savedフォルダのパス
#include "UObject/UObjectArray.h"		// GUObjectArray : 全UObjectを管理しているグローバル配列
#include "UObject/UObjectGlobals.h"		// FCoreUObjectDelegates : GC完了の通知


// このクラス専用のログカテゴリ。出力ログで "LogDebugExport" を検索すると、書き出し関連だけ追える
DEFINE_LOG_CATEGORY_STATIC(LogDebugExport, Log, All);

#if !UE_BUILD_SHIPPING
// 書き出しのON/OFFを切り替えるコンソール変数(Shippingビルドには存在しない)
//	エディタなら、PIEを始める前にコンソールで "dbg.Export 1" と入力する
//	常に有効にしたければ、Config/DefaultEngine.ini の [SystemSettings] に dbg.Export=1 を書く
//	説明文は、文字化けを避けるためASCIIのみにしている
static TAutoConsoleVariable<int32> CVarDebugExport(
	TEXT("dbg.Export"),
	0,
	TEXT("Set to 1 to write debug stats as JSON Lines to Saved/DebugStats/ (same as the -DebugExport command line)."),
	ECVF_Default);
#endif


namespace
{
	/**
	 *	JSONの文字列に埋め込めるよう、特殊文字をエスケープする
	 *		" や \ をそのまま入れると、JSONとして壊れる。
	 *		プール名やイベント名に、後から何が入っても壊れないようにしておく
	 */
	FString JsonEscape(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len() + 2);
		
		// 範囲for(for (TCHAR C : In))は使わず、添字で回す
		//	FStringの範囲forは、バージョンによっては末尾のヌル文字(終端文字)まで含めて回ることがあり、
		//	その場合は文字列の最後に制御文字が混ざって、JSONが壊れる
		for (int32 i = 0; i < In.Len(); ++i)
		{
			const TCHAR C = In[i];
			switch (C)
			{
			case TEXT('\"'): Out += TEXT("\\\""); break;
			case TEXT('\\'): Out += TEXT("\\\\"); break;
			case TEXT('\n'): Out += TEXT("\\n"); break;
			case TEXT('\r'): Out += TEXT("\\r"); break;
			case TEXT('\t'): Out += TEXT("\\t"); break;
			default:
				if (C < 0x20)
				{
					Out += FString::Printf(TEXT("\\u%04x"), static_cast<int32>(C));	// 制御文字
				}
				else
				{
					Out.AppendChar(C);
				}
			}
		}
		return Out;
	}
	
	/** NaN/無限大はJSONで表現できず、行全体が壊れるので0に置き換える */
	float ToFiniteFloat(float V)
	{
		return FMath::IsFinite(V) ? V : 0.f;
	}
}


/**
 * 初期化処理
 *		参照を保持し、開始時点のメモリを計測
 *		(JSONへの書き出しは、StartExport()が呼ばれるまで始まらない)
 */
void UDebugStatusSystem::Init(UWorld* InWorld,UBulletManager* InBulletManager)
{
	World = InWorld;
	BulletManager = InBulletManager;
	SampleMemory();	// 開始点の値を記録する(StartMemoryMBを確定させる)
}

/**
 *	更新処理
 *		1.フレーム時間を測って履歴に追加
 *		2.一定間隔ごとに、フレーム時間の統計を再計算
 *		3.一定間隔ごとに、メモリと弾プールをサンプリング
 */
void UDebugStatusSystem::Update(float DeltaTime)
{
	/**
	 *	フレーム時間の計測
	 *		DeltaTimeはエンジン側で上限を掛けられていたり、時間の流れを変更できたりするため、
	 *		ワールドのDeltaTimeではなく、実時間(の差分)で測る
	 */
	const double Now = FPlatformTime::Seconds();
	if (bHasLastTick)
	{
		// (今回の時刻-前回の時刻) = 1フレームに掛かった時間(秒)->*1000でミリ秒に変換
		PushSample(FrameTimeHistoryMs,static_cast<float>((Now-LastTickSeconds)*1000.0),MaxFrameSamples);
	}
	// 次のフレームで使うために、今回の時刻を覚えておく
	LastTickSeconds = Now;
	bHasLastTick = true;	// 最初の1フレーム目は比較相手がいないため、記録せずにここで有効化
	
	/**
	 *	フレーム時間の統計を再計算
	 *		統計の計算には、ソートが必要なため、毎フレーム(重い)行わず、0.25秒間隔で行う。
	 */
	StatusTimer += DeltaTime;
	if (StatusTimer >= FrameStatsInterval)
	{
		StatusTimer = 0.f;
		RecalculateFrameStats();
	}
	
	/**
	 *  メモリと弾プールのサンプリング
	 *		弾が増えたと同時に、メモリがどう動いたかを見比べるため、同じタイミングで測る
	 */
	MemoryTimer += DeltaTime;
	if (MemoryTimer >= MemorySampleInterval)
	{
		MemoryTimer = 0.f;
		SampleMemory();
	}
}

/**
 *	履歴への追加
 *		上限に達していたら先頭(最古)を捨ててから、末尾に追加
 */
void UDebugStatusSystem::PushSample(TArray<float>& Buffer,float Value,int32 MaxSamples)
{
	if (Buffer.Num() >= MaxSamples)
    {
    	Buffer.RemoveAt(0);	// 数百要素なので線形コストは問題にならない
    }
	Buffer.Add(Value);
}

/**
 *	メモリ関連のサンプリング
 *		メモリ・Actor数・UObject数を測り、メモリと弾の使用数を履歴に追加する
 *		書き出し中なら、同じ値をJSONのsampleとしても書く(画面表示とJSONで値が一致する)
 */
void UDebugStatusSystem::SampleMemory()
{
	// OSから、このプロセスのメモリ情報を取得
	const FPlatformMemoryStats Stats = FPlatformMemory::GetStats();
	
	/**
	 *	USedPhysical : このプロセスがすでに使っている物理メモリ(バイト)
	 *		バイト->KB->MBに変換するため、1024で除算
	 */
	CurrentMemoryMB = static_cast<float>(Stats.UsedPhysical) / (1024.f * 1024.f);
	
	/**
	 *	UsedVirtual : コミット済みの仮想メモリ(バイト)
	 *		物理メモリはOSの都合で回収される場合があるが、仮想メモリはそうならないため、
	 *		リークの見落としを減らすことができる
	 */
	CurrentVirtualMB = static_cast<float>(Stats.UsedVirtual) / (1024.f * 1024.f);
	
	// StartMemoryMBが-1(未測定)のときのみ、今の値を「開始時点の値」として確定する
	if (StartMemoryMB < 0.f)StartMemoryMB = CurrentMemoryMB;
	PeakMemoryMB = FMath::Max(PeakMemoryMB,CurrentMemoryMB);
	
	// World -> GetActorCount() : レベル上に存在するActorの数
	ActorCount = World.IsValid()? World->GetActorCount() : 0;
	
	// GetObjectArrayNumMinusAvailable() : 「確保したスロット数 - 空きスロット数」= 生きているUObjectの数
	UObjectCount = GUObjectArray.GetObjectArrayNumMinusAvailable();
	
	PushSample(MemoryHistoryMB,CurrentMemoryMB,MaxMemorySamples);
	
	// 弾の使用数も同じタイミングで記録(BulletManagerが無ければ0)
	PushSample(ActiveBulletHistory,
		BulletManager ? static_cast<float>(BulletManager->GetActiveCount() ): 0.f,
		MaxMemorySamples);
 
	// 書き出し中でなければ、何もせず戻る
	WriteSample();
}

/**
 *	フレーム時間の統計計算
 *		平均・P95・P99・最大を、履歴(直近300フレーム)から求める
 *		
 *	[パーセンタイルの求め方]
 *		1.小さい順にソート
 *		2.P95 = 小さい方から数えて 95%の位置の値　-> index = floor((300-1) * 0.95) = 283
 *			(遅い方から数えて上位5%を除いた中での最大値)
 *		
 *		これにより、平均が良くても、P99・MAXが高ければ「稀に重いフレームがある」と判定できる
 */
void UDebugStatusSystem::RecalculateFrameStats()
{
	if (FrameTimeHistoryMs.Num() == 0) return;
	
	// 元の履歴の時系列を壊さないよう、コピーしてからソート
	TArray<float> Sorted = FrameTimeHistoryMs;
	Sorted.Sort();
	
	// 平均
	float Sum = 0.f;
	for (float V : Sorted) Sum += V;
	AvgFrameMs = Sum/Sorted.Num();
	
	// 添え字が0オリジンのため、「個数-1」を掛ける
	P95FrameMs = Sorted[FMath::FloorToInt((Sorted.Num() - 1)*0.95f)];
	P99FrameMs = Sorted[FMath::FloorToInt((Sorted.Num() - 1)*0.99f)];
	
	// 最後の値が最大値(ソート済なため)
	MaxFrameMs  = Sorted.Last();
}

//------------------ JSON 書き出し ----------------------

/**
 *	プールの登録
 *		名前と「統計を返す関数」を併せて覚える
 */
void UDebugStatusSystem::RegisterPool(FName Name,TFunction<FDebugPoolStats()> Getter)
{
	FPoolEntry Entry;
	Entry.Name = Name;
	Entry.Getter = MoveTemp(Getter);
	Pools.Add(MoveTemp(Entry));
}

/**
 *	書き出しの開始
 *		有効条件を満たすときのみ、
 */
void UDebugStatusSystem::StartExport()
{
#if !UE_BUILD_SHIPPING
	if (ExportWriter) return;	// 二重に開始しないため
	
	// 有効条件 : 起動引数 - DebugExport　または　コンソール変数 dbg.Export が1以上
	const bool bRequested = 
		FParse::Param(FCommandLine::Get(),TEXT("DebugExport"))
		|| CVarDebugExport.GetValueOnGameThread() > 0;
	if (!bRequested) return;
	
	const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("DebugStats"));
	IFileManager::Get().MakeDirectory(*Dir,true);	// true:途中のフォルダもまとめて作る
	
	// ファイル名に日時を入れて、実行ごとに別ファイルにする
	const FString FileName = FString::Printf(TEXT("session_%s.jsonl"),*FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	const FString Path = FPaths::Combine(Dir,FileName);
	
	// FILEWRITE_Append    : 追記モード(無ければ新規作成)
	// FILEWRITE_AllowRead : 書き込み中のファイルを、他のプロセス(Pythonのビューア)が読めるようにする
	//                       これが無いと、Windowsではビューアがファイルを開けない
	ExportWriter.Reset(IFileManager::Get().CreateFileWriter(*Path,FILEWRITE_Append | FILEWRITE_AllowRead));
	if (!ExportWriter)
	{
		UE_LOG(LogDebugExport,Warning,TEXT("Failed to open the export file: %s"),*Path);
		return;
	}
 
	ExportStartSeconds = FPlatformTime::Seconds();
	UE_LOG(LogDebugExport,Log,TEXT("Exporting debug stats to: %s"),*FPaths::ConvertRelativePathToFull(Path));
 
	WriteSessionHeader();
 
	// GCが終わるたびに event "GC" を書く(メモリが落ちた理由が、グラフ上で分かるようになる)
	PostGCHandle = FCoreUObjectDelegates::GetPostGarbageCollect().AddUObject(this,&UDebugStatusSystem::OnPostGarbageCollect);
 
	WriteSample();	// 開始直後の1点目(以降は SampleMemory() が0.5秒ごとに書く)
	
#endif
}

/** 先頭の session レコード。ビューアは、この schema の番号で形式の互換性を判断する */
void UDebugStatusSystem::WriteSessionHeader()
{
	const FString Line = FString::Printf(
		TEXT("{\"type\":\"session\",\"schema\":1,\"project\":\"%s\",\"engine\":\"%s\",\"config\":\"%s\",\"intervalSec\":%.2f,\"startedAt\":\"%s\"}"),
		*JsonEscape(FApp::GetProjectName()),
		*JsonEscape(FEngineVersion::Current().ToString(EVersionComponent::Patch)),
		*JsonEscape(LexToString(FApp::GetBuildConfiguration())),
		MemorySampleInterval,
		*JsonEscape(FDateTime::Now().ToIso8601()));
	WriteLine(Line);
}

/**
 *	sample レコードを1行書く
 *
 *	[行の形]
 *		{"type":"sample","t":12.50,
 *		 "frame":{"avgMs":..,"p95Ms":..,"maxMs":..},
 *		 "mem":{"workingSetMB":..,"virtualMB":..,"actors":..,"uobjects":..},
 *		 "pools":[{"name":"PlayerBullet","capacity":15,"active":3,"peak":9,"requests":120,"rejected":0}, ...]}
 *
 *	[組み立て方]
 *		FJsonObject は内部でメモリ確保が多く、計測しているメモリに自分で足跡を付けてしまうので、
 *		FString::Printf で直接組み立てる(0.5秒に1回、数百バイトなので負荷は無視できる)
 */
void UDebugStatusSystem::WriteSample()
{
	if (!ExportWriter) return;	// 書き出し中でなければ何もしない
 
	FString Line;
	Line.Reserve(512);
 
	Line += FString::Printf(TEXT("{\"type\":\"sample\",\"t\":%.2f,"),ExportElapsedSeconds());
 
	Line += FString::Printf(TEXT("\"frame\":{\"avgMs\":%.2f,\"p95Ms\":%.2f,\"maxMs\":%.2f},"),
		ToFiniteFloat(AvgFrameMs),ToFiniteFloat(P95FrameMs),ToFiniteFloat(MaxFrameMs));
 
	Line += FString::Printf(TEXT("\"mem\":{\"workingSetMB\":%.2f,\"virtualMB\":%.2f,\"actors\":%d,\"uobjects\":%d},"),
		ToFiniteFloat(CurrentMemoryMB),ToFiniteFloat(CurrentVirtualMB),ActorCount,UObjectCount);
 
	// 登録された全プールを、配列として書く
	Line += TEXT("\"pools\":[");
	bool bFirst = true;
	for (const FPoolEntry& Entry : Pools)
	{
		const FDebugPoolStats S = Entry.Getter ? Entry.Getter() : FDebugPoolStats();
 
		if (!bFirst) Line += TEXT(",");	// 要素の間にだけカンマを入れる(末尾に付けるとJSONが壊れる)
		bFirst = false;
 
		Line += FString::Printf(
			TEXT("{\"name\":\"%s\",\"capacity\":%d,\"active\":%d,\"peak\":%d,\"requests\":%d,\"rejected\":%d}"),
			*JsonEscape(Entry.Name.ToString()),S.Capacity,S.Active,S.Peak,S.Requests,S.Rejected);
	}
	Line += TEXT("]}");
 
	WriteLine(Line);
}

/** event レコードを1行書く */
void UDebugStatusSystem::WriteEvent(const FString& Name)
{
	if (!ExportWriter) return;
 
	WriteLine(FString::Printf(TEXT("{\"type\":\"event\",\"t\":%.2f,\"name\":\"%s\"}"),
		ExportElapsedSeconds(),*JsonEscape(Name)));
}
 
/** GC完了の通知を受けて、event "GC" を書く */
void UDebugStatusSystem::OnPostGarbageCollect()
{
	WriteEvent(TEXT("GC"));
}

/**
 *	1行をファイルに書く
 *		- 行末に改行を付けて、1回の Serialize で書き切る(ビューアに書きかけの行が見えにくくなる)
 *		- 書いた直後に Flush() する。バッファに溜めたままだと、ビューアが最新の行を読めない
 *		- 文字コードはUTF-8(BOMなし)。UEの文字列(UTF-16)を変換して書く
 */
void UDebugStatusSystem::WriteLine(const FString& Line)
{
	if (!ExportWriter) return;
 
	const FString WithNewline = Line + TEXT("\n");
	FTCHARToUTF8 Utf8(*WithNewline);
	ExportWriter->Serialize((void*)Utf8.Get(),Utf8.Length());
	ExportWriter->Flush();
}

/** 書き出し開始からの経過秒(実時間)。ゲーム内時間ではなく実時間なので、一時停止中も進む */
double UDebugStatusSystem::ExportElapsedSeconds() const
{
	return FPlatformTime::Seconds() - ExportStartSeconds;
}

/**
 *	書き出しの終了
 *		デリゲートを解除し、最後に event "SessionEnd" を書いてファイルを閉じる
 *		何度呼んでも安全(2回目以降は何もしない)
 */
void UDebugStatusSystem::Shutdown()
{
	if (PostGCHandle.IsValid())
	{
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(PostGCHandle);
		PostGCHandle.Reset();
	}
 
	if (ExportWriter)
	{
		WriteEvent(TEXT("SessionEnd"));
		ExportWriter.Reset();	// TUniquePtrを空にすると、ファイルが閉じられる
	}
}
 
/** GCでこのオブジェクトが破棄される時。EndPlayで閉じ忘れていても、ここで必ず閉じる */
void UDebugStatusSystem::BeginDestroy()
{
	Shutdown();
	Super::BeginDestroy();
}