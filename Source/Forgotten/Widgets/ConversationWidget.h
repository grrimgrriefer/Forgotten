// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "ConversationWidget.generated.h"

class UProgressBar;
class UButton;
class UEditableTextBox;
class UScrollBox;
class UTextBlock;
class UWidgetAnimation;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnConversationTextSubmitted, const FText&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTranscriptEntryCompleted, const FString&);
DECLARE_MULTICAST_DELEGATE(FOnChatFocusLost);

/**
 * Toggleable Widget that displays the current status of the ongoing conversation.
 * Also handles manual textmessage entry.
 */
UCLASS(Abstract, Blueprintable)
class FORGOTTEN_API UConversationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnConversationTextSubmitted m_OnTextSubmitted;
	FOnTranscriptEntryCompleted m_OnTranscriptEntryCompleted;
	FOnChatFocusLost m_OnChatFocusLost;

	void UpdateLoadingProgress(const FText& statusText, float progress);
	void OnChatSessionStarted() const;
	void AddTranscriptEntry(const FText& speakerName, const FText& messageText);
	void AppendTranscriptChunk(const FText& speakerName, const FString& messageId, const FString& chunkText);
	void FinalizeTranscriptEntry(const FString& messageId);

	void SetTranscriptVisibility(bool isVisible);
	void FocusInput();
	void UnfocusInput();
	bool IsInputFocused() const;
	void SetOutOfRangeFeedbackVisibility(bool isVisible);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& myGeometry, float inDeltaTime) override;
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* animation) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> m_loadingStatusTextBlock;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> m_loadingProgressBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> m_transcriptScrollBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> m_inputTextBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> m_outOfRangeTextBlock;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> m_fadeOutAnimation;
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> m_fadeInAnimation;

	UPROPERTY(EditAnywhere, Category = "UI effects")
	float m_fadeDelay = 3.5f;
	UPROPERTY(EditAnywhere, Category = "UI effects")
	float m_unfocusedInputOpacity = 0.4f;

	UPROPERTY(EditAnywhere, Category = "UI Streaming")
	float m_streamingFlushInterval = 0.066f;
	UPROPERTY(EditAnywhere, Category = "UI Streaming")
	int32 m_maxTranscriptHistory = 100;

	UPROPERTY(EditAnywhere, Category = "UI Localization")
	FText m_outOfRangeMessage;

private:
	const ESlateVisibility m_visibleValue = ESlateVisibility::SelfHitTestInvisible;
	const ESlateVisibility m_hiddenValue = ESlateVisibility::Collapsed;

	void StartFadeTimer();
	void ClearFadeTimer();
	void OnFadeTimerExpired();
	void SubmitCurrentInputText(const FText& text);
	void ClearInputFieldAndSetLowOpacity() const;
	void ResetStreamingState();
	void FlushStreamingText();
	UTextBlock* AcquireTextBlock();

	UFUNCTION()
	void OnInputTextCommitted(const FText& text, ETextCommit::Type commitMethod);

	FTimerHandle m_fadeTimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> m_activeStreamingTextBlock = nullptr;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> m_textBlockPool;

	FString m_activeStreamingMessageId;
	FString m_activeStreamingAccumulatedText;
	FText m_activeStreamingSpeakerName;

	float m_streamingTimeSinceLastFlush = 0.0f;
	bool m_isStreamingDirty = false;
};
