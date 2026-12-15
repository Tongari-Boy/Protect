#include "Screen/Title/TitleWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"


void UTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	// ボタンの追加
	MenuButtons.Empty();	// 一度空にしてから上から順に追加する
	if (StartButton)	 MenuButtons.Add(StartButton);
	if (HowToPlayButton) MenuButtons.Add(HowToPlayButton);
	if (QuitButton)		 MenuButtons.Add(QuitButton);
	
	SetPopupOpen(false);	// ポップアップをここでも閉じておく
	
	// 一番上(スタートボタン)からスタート
	SelectedIndex = 0;
	OnSelectionChanged(SelectedIndex);	// スタートボタンの見た目更新(最初のみ)
}

void UTitleWidget::MoveSelection(int32 Direction)
{
	// ポップアップ表示中はタイトルボタンの選択移動を無効化
	if (bIsPopupOpen) return;
	
	if (MenuButtons.Num() == 0) return;
	
	// ループするインデックス計算(一番下から一番上になるように)
	SelectedIndex = (SelectedIndex + Direction + MenuButtons.Num()) % MenuButtons.Num();
	OnSelectionChanged(SelectedIndex);
}

void UTitleWidget::ConfirmSelection()
{
	// ポップアップ表示中に決定キーが押されたらポップアップを閉じる
	if (bIsPopupOpen)
	{
		SetPopupOpen(false);
		return;
	}
	
	if (!MenuButtons.IsValidIndex(SelectedIndex)) return;
	
	if (SelectedIndex == 0) // ゲームスタート(一番上)
	{
		UGameplayStatics::OpenLevel(this,FName("Lvl_Play"));
	}
	else if (SelectedIndex == 1) // 操作説明(真ん中)
	{
		SetPopupOpen(true);
	}
	else if (SelectedIndex == 2) // ゲーム終了(一番下)
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}
}

void UTitleWidget::SetPopupOpen(bool bOpen)
{
	bIsPopupOpen = bOpen;
	
	// 操作説明のポップアップの状態変更
	if (HowToPlayPopup)
	{
		HowToPlayPopup->SetVisibility(bOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	
	// ポップアップの初期化
	if (bIsPopupOpen && HowToPlaySwitcher)
	{
		PageIndex = 0;	// 1ページ目からスタートする
		HowToPlaySwitcher->SetActiveWidgetIndex(PageIndex);
		OnPopupPageChanged(PageIndex,HowToPlaySwitcher->GetNumWidgets());
	}
}

void UTitleWidget::MovePopupPage(int32 Direction)
{
	// ポップアップが開いていない時は無視
	if (!bIsPopupOpen || !HowToPlaySwitcher) return;
	
	int32 NumPages = HowToPlaySwitcher->GetNumWidgets();
	if (NumPages <= 1) return;
	
	// ループしてページを切り替え
	PageIndex = (PageIndex + Direction + NumPages) % NumPages;
	HowToPlaySwitcher->SetActiveWidgetIndex(PageIndex);

	OnPopupPageChanged(PageIndex, NumPages);
}
