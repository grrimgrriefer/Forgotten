// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "ConversationWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Forgotten/Utils/AssertMacros.h"
#include "Framework/Application/SlateApplication.h"
#include "TimerManager.h"
#include "Components/ProgressBar.h"

void UConversationWidget::UpdateLoadingProgress(const FText& statusText, float progress)
{
	SetTranscriptVisibility(true);

	if (m_loadingStatusTextBlock)
	{
		m_loadingStatusTextBlock->SetText(statusText);
		m_loadingStatusTextBlock->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	if (m_loadingProgressBar)
	{
		m_loadingProgressBar->SetPercent(progress / 100.0f);
		m_loadingProgressBar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}
void UConversationWidget::OnChatSessionStarted() const
{
	if (m_loadingStatusTextBlock)
	{
		m_loadingStatusTextBlock->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (m_loadingProgressBar)
	{
		m_loadingProgressBar->SetVisibility(ESlateVisibility::Collapsed);
	}
}
void UConversationWidget::AddTranscriptEntry(const FText& speakerName, const FText& messageText)
{
	ResetStreamingState();

	const FText formattedText = FText::Format( NSLOCTEXT("Conversation", "TranscriptFormat", "{0}: {1}"), speakerName, messageText);

	UTextBlock* newEntry = AcquireTextBlock();
	ASSERT_CHECK(newEntry);
	newEntry->SetText(formattedText);

	ASSERT_CHECK(m_transcriptScrollBox);
	m_transcriptScrollBox->ScrollToEnd();

	SetTranscriptVisibility(true);
}
void UConversationWidget::AppendTranscriptChunk(const FText& speakerName, const FString& messageId, const FString& chunkText)
{
	if (chunkText.IsEmpty())
	{
		return;
	}

	if (!m_activeStreamingTextBlock || m_activeStreamingMessageId != messageId)
	{
		ResetStreamingState();

		UTextBlock* newEntry = AcquireTextBlock();
		ASSERT_CHECK(newEntry);

		m_activeStreamingTextBlock = newEntry;
		m_activeStreamingMessageId = messageId;
		m_activeStreamingSpeakerName = speakerName;
		m_activeStreamingAccumulatedText = chunkText;
		m_isStreamingDirty = true;

		FlushStreamingText();
	}
	else
	{
		m_activeStreamingAccumulatedText += chunkText;
		m_isStreamingDirty = true;
	}

	SetTranscriptVisibility(true);
}
void UConversationWidget::FinalizeTranscriptEntry(const FString& messageId)
{
	if (m_activeStreamingMessageId == messageId)
	{
		FlushStreamingText();
		ResetStreamingState();
	}

	if (!messageId.IsEmpty())
	{
		m_OnTranscriptEntryCompleted.Broadcast(messageId);
	}
}
void UConversationWidget::SetTranscriptVisibility(const bool isVisible)
{
	if (isVisible)
	{
		if (GetVisibility() != m_visibleValue)
		{
			SetVisibility(m_visibleValue);
			ASSERT_CHECK(m_fadeInAnimation);
			if (m_fadeInAnimation && !IsAnimationPlaying(m_fadeInAnimation))
			{
				PlayAnimation(m_fadeInAnimation);
			}
		}

		if (IsInputFocused())
		{
			ClearFadeTimer();
		}
		else
		{
			StartFadeTimer();
		}
	}
	else
	{
		ClearFadeTimer();
		ASSERT_CHECK(m_fadeOutAnimation);
		PlayAnimation(m_fadeOutAnimation);
	}
}
void UConversationWidget::FocusInput()
{
	if (IsInputFocused())
	{
		return;
	}
	SetOutOfRangeFeedbackVisibility(false);

	SetVisibility(m_visibleValue);

	ClearFadeTimer();
	ASSERT_CHECK(m_fadeInAnimation);
	PlayAnimation(m_fadeInAnimation);

	ASSERT_CHECK(m_inputTextBox);
	m_inputTextBox->SetRenderOpacity(1.0f);
	m_inputTextBox->SetKeyboardFocus();
}
void UConversationWidget::UnfocusInput()
{
	if (!IsInputFocused())
	{
		return;
	}
	ClearInputFieldAndSetLowOpacity();

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().ClearUserFocus(0);
	}
	m_OnChatFocusLost.Broadcast();

	StartFadeTimer();
}
bool UConversationWidget::IsInputFocused() const
{
	return m_inputTextBox && m_inputTextBox->HasKeyboardFocus();
}
void UConversationWidget::SetOutOfRangeFeedbackVisibility(bool isVisible)
{
	if (isVisible)
	{
		SetTranscriptVisibility(true);
		ClearInputFieldAndSetLowOpacity();

		ASSERT_CHECK(m_outOfRangeTextBlock);
		m_outOfRangeTextBlock->SetText(m_outOfRangeMessage);
		m_outOfRangeTextBlock->SetVisibility(m_visibleValue);

		StartFadeTimer();
	}
	else
	{
		ASSERT_CHECK(m_outOfRangeTextBlock);
		m_outOfRangeTextBlock->SetVisibility(m_hiddenValue);
	}
}
void UConversationWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ASSERT_CHECK(m_transcriptScrollBox);
	ASSERT_CHECK(m_inputTextBox);

	m_outOfRangeMessage = NSLOCTEXT("Conversation", "OutOfRange", "You are out of range to talk.");

	m_inputTextBox->SetRenderOpacity(m_unfocusedInputOpacity);
	m_inputTextBox->OnTextCommitted.RemoveDynamic(this, &UConversationWidget::OnInputTextCommitted);
	m_inputTextBox->OnTextCommitted.AddDynamic(this, &UConversationWidget::OnInputTextCommitted);

	SetOutOfRangeFeedbackVisibility(false);
	SetVisibility(m_hiddenValue);
}
void UConversationWidget::NativeDestruct()
{
	ClearFadeTimer();
	ResetStreamingState();

	if (m_inputTextBox)
	{
		m_inputTextBox->OnTextCommitted.RemoveAll(this);
	}

	m_textBlockPool.Empty();

	Super::NativeDestruct();
}
void UConversationWidget::NativeTick(const FGeometry& myGeometry, float inDeltaTime)
{
	Super::NativeTick(myGeometry, inDeltaTime);

	if (m_isStreamingDirty)
	{
		m_streamingTimeSinceLastFlush += inDeltaTime;
		if (m_streamingTimeSinceLastFlush >= m_streamingFlushInterval)
		{
			FlushStreamingText();
		}
	}
}
void UConversationWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* animation)
{
	Super::OnAnimationFinished_Implementation(animation);
}
void UConversationWidget::StartFadeTimer()
{
	const UWorld* world = GetWorld();
	if (!IsValid(world))
	{
		return;
	}

	world->GetTimerManager().SetTimer(
		m_fadeTimerHandle,
		this,
		&UConversationWidget::OnFadeTimerExpired,
		m_fadeDelay,
		false
	);
}
void UConversationWidget::ClearFadeTimer()
{
	const UWorld* world = GetWorld();
	if (IsValid(world))
	{
		world->GetTimerManager().ClearTimer(m_fadeTimerHandle);
	}
}
void UConversationWidget::OnFadeTimerExpired()
{
	SetTranscriptVisibility(false);
}
void UConversationWidget::SubmitCurrentInputText(const FText& text)
{
	ASSERT_CHECK(m_inputTextBox);
	if (!text.IsEmptyOrWhitespace())
	{
		m_OnTextSubmitted.Broadcast(text);
	}
	m_inputTextBox->SetText(FText::GetEmpty());
	UnfocusInput();
}
void UConversationWidget::ClearInputFieldAndSetLowOpacity() const
{
	ASSERT_CHECK(m_inputTextBox);
	m_inputTextBox->SetText(FText::GetEmpty());
	m_inputTextBox->SetRenderOpacity(m_unfocusedInputOpacity);
}
void UConversationWidget::ResetStreamingState()
{
	if (m_isStreamingDirty)
	{
		FlushStreamingText();
	}

	m_activeStreamingTextBlock = nullptr;
	m_activeStreamingMessageId.Empty();
	m_activeStreamingAccumulatedText.Empty();
	m_activeStreamingSpeakerName = FText::GetEmpty();
	m_isStreamingDirty = false;
	m_streamingTimeSinceLastFlush = 0.0f;
}
void UConversationWidget::FlushStreamingText()
{
	if (!m_isStreamingDirty || !m_activeStreamingTextBlock)
	{
		return;
	}

	const FText formattedText = FText::Format(
		NSLOCTEXT("Conversation", "TranscriptFormat", "{0}: {1}"),
		m_activeStreamingSpeakerName,
		FText::FromString(m_activeStreamingAccumulatedText)
	);

	m_activeStreamingTextBlock->SetText(formattedText);

	ASSERT_CHECK(m_transcriptScrollBox);
	m_transcriptScrollBox->ScrollToEnd();

	m_isStreamingDirty = false;
	m_streamingTimeSinceLastFlush = 0.0f;
}
UTextBlock* UConversationWidget::AcquireTextBlock()
{
	ASSERT_CHECK_RETURN(m_transcriptScrollBox, nullptr);

	if (m_maxTranscriptHistory > 0 && m_transcriptScrollBox->GetChildrenCount() >= m_maxTranscriptHistory)
	{
		if (UWidget* oldestWidget = m_transcriptScrollBox->GetChildAt(0))
		{
			m_transcriptScrollBox->RemoveChildAt(0);
			if (UTextBlock* oldestTextBlock = Cast<UTextBlock>(oldestWidget))
			{
				oldestTextBlock->SetText(FText::GetEmpty());
				m_textBlockPool.Add(oldestTextBlock);
			}
		}
	}

	UTextBlock* textBlock = nullptr;
	if (m_textBlockPool.Num() > 0)
	{
		textBlock = m_textBlockPool.Pop();
		textBlock->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		ASSERT_CHECK_RETURN(WidgetTree, nullptr);
		textBlock = WidgetTree->ConstructWidget<UTextBlock>();
		ASSERT_CHECK_RETURN(textBlock, nullptr);
		textBlock->SetAutoWrapText(true);
	}

	m_transcriptScrollBox->AddChild(textBlock);
	return textBlock;
}
void UConversationWidget::OnInputTextCommitted(const FText& text, ETextCommit::Type commitMethod)
{
	if (commitMethod == ETextCommit::OnEnter)
	{
		SubmitCurrentInputText(text);
	}
	else if (commitMethod == ETextCommit::OnCleared || commitMethod == ETextCommit::OnUserMovedFocus)
	{
		UnfocusInput();
	}
}
