#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"

#include "TitleWidget.generated.h"


/**
 *	タイトルレベル用のウィジェット
 *		スタート、操作説明、ゲーム終了のボタンとそれを押したときの処理
 */
UCLASS()
class PROTECT_API UTitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 *	選択するボタンの上下移動
	 *		Directionが -1 で上、+1 で下
	 *		 @param Direction 
	 */
	UFUNCTION(BlueprintCallable,Category = "Title")
	void MoveSelection(int32 Direction);

	/**
	 *	現在選択しているボタンについて決定する
	 */
	UFUNCTION(BlueprintCallable,Category = "Title")
	void ConfirmSelection();

	/**
	 *	ポップアップでのページめくり
	 *		@param Direction 
	 */
	UFUNCTION(BlueprintCallable,Category = "TitleUI")
	void MovePopupPage(int32 Direction);
	
protected:
	virtual void NativeConstruct() override;
	
	// ---------------------------------------------------
	// ボタン群
	//	WBPで同名のButtonを配置することで、自動的にバインドされる
	// ---------------------------------------------------
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> StartButton;	// ゲームスタートボタン
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> HowToPlayButton;	// ポップアップ表示用ボタン 
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> QuitButton;		// ゲーム終了ボタン
	
	// 選択状態が変わったときの見た目更新
	UFUNCTION(BlueprintImplementableEvent, Category = "TitleUI")
	void OnSelectionChanged(int32 NewIndex);
	
	// WBP内に配置するポップアップ用のパネル（Overlay や Border、または別Widget）
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidget> HowToPlayPopup;
	
	// WBP内の WidgetSwitcher と自動バインド
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> HowToPlaySwitcher;

	// ページが変わったときにページ番号テキストなどを更新したい場合用
	UFUNCTION(BlueprintImplementableEvent, Category = "TitleUI")
	void OnPopupPageChanged(int32 NewPageIndex, int32 MaxPages);

private:
	TArray<TObjectPtr<UButton>> MenuButtons;	// ボタンを紐づけ
	int32 SelectedIndex;	// 現在選択しているボタンのインデックス
	
	bool bIsPopupOpen = false;	// ポップアップが開いているか
	void SetPopupOpen(bool bOpen);	// ポップアップが開いているかの状態変更

	int32 PageIndex; // 現在のページのインデックス
};
