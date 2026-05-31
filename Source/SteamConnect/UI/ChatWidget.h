// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "../GameDefine.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"

#include "Animation/WidgetAnimation.h"

#include "Blueprint/UserWidget.h"
#include "ChatWidget.generated.h"

/**
 * 
 */
UCLASS()
class STEAMCONNECT_API UChatWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	UScrollBox*			mChatMsg;
	UEditableTextBox*	mChatInput;
	UButton*			mSendButton;

	class CNetworkSession* mChatSession = nullptr;
	class CPacketQueue* mMsgQueue = nullptr;

protected:
	virtual void NativeOnInitialized();
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime);

protected:
	UFUNCTION()
	void SendButtonClick();

	UFUNCTION()
	void OnTextCommit(const FText& Text, ETextCommit::Type Method);

	void SendMsg(const FString& msg);
};
