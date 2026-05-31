#include "ChatWidget.h"
#include "../MyGameInstance.h"
#include "../Network/NetworkManager.h"
#include "../Network/NetworkSession.h"
#include "../Network/ReceiveThread.h"
#include "../Network/PacketQueue.h"

void UChatWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	mChatMsg = Cast<UScrollBox>(GetWidgetFromName(TEXT("ChatMsg")));
	mChatInput = Cast<UEditableTextBox>(GetWidgetFromName(TEXT("ChatInput")));
	mSendButton = Cast<UButton>(GetWidgetFromName(TEXT("SendButton")));

	// 클릭 함수 바인딩
	mSendButton->OnClicked.AddDynamic(this, &UChatWidget::SendButtonClick);

	mChatInput->OnTextCommitted.AddDynamic(this, &UChatWidget::OnTextCommit);

	// 채팅 세션이 있는지 체크
	mChatSession = CNetworkManager::GetInst()->FindSession(TEXT("Chat"));

	if (mChatSession == nullptr)
	{
		// 채팅서버 연결
		// 첫번째 인자 - 세션명
		// 두번째 인자 - IP주소
		//
		// Server가 실행되고 있는 IP주소로 넣어주어야함.
		//
		bool bConnected = CNetworkManager::GetInst()->Connect(TEXT("Chat"), TEXT("172.00.0.00"), CHAT_PORT);
		mChatSession = CNetworkManager::GetInst()->FindSession(TEXT("Chat"));

		if (!bConnected || mChatSession == nullptr || !mChatSession->IsConnect())
		{
			UE_LOG(LogTemp, Error, TEXT("Chat session connect failed"));
			return;
		}

		// 채팅 서버와 통신 할 쓰레드 생성
		FThreadInfo* Info = CNetworkManager::GetInst()->CreateThread<CReceiveThread>(TEXT("ChatReceive"));

		if (Info == nullptr || Info->Action == nullptr)
		{
			UE_LOG(LogTemp, Error, TEXT("Chat receive thread create failed"));
			return;
		}
		// ReceiveThread에서 사용 할 Session을 넣기
		((CReceiveThread*)Info->Action)->SetSession(CNetworkManager::GetInst()->FindSession(TEXT("Chat")));

		// 채팅용 큐 생성
		CNetworkManager::GetInst()->CreatePacketQueue(TEXT("ChatQueue"));
		// 채팅용 큐 지정
		((CReceiveThread*)Info->Action)->SetPacketQueue(CNetworkManager::GetInst()->FindPacketQueue(TEXT("ChatQueue")));


		// 준비가 끝났으면 쓰레드 실행
		CNetworkManager::GetInst()->SuspendThread(TEXT("ChatReceive"), false);
	}

	mMsgQueue = CNetworkManager::GetInst()->FindPacketQueue(TEXT("ChatQueue"));

	if (mMsgQueue == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("ChatQueue not found"));
		return;
	}
}

void UChatWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	//비어있지 않다면,
	if (mMsgQueue->Empty() == false)
	{
		int32 Header = 0, Size = 0;
		uint8 Packet[PACKET_SIZE] = {};

		mMsgQueue->Pop(Header, Size, Packet);

		switch (Header)
		{
		case EChatPacketHeader::ChatMsg:
		{
			TCHAR   Msg[PACKET_SIZE] = {};

			FMemory::Memcpy(Msg, Packet, Size);

			UTextBlock* NewText = NewObject<UTextBlock>(mChatMsg);
			NewText->SetText(FText::FromString(Msg));

			mChatMsg->AddChild(NewText);

			//스크롤뷰 강제로 내림
			mChatMsg->ScrollToEnd();

		}
		break;
		}
	}

}

void UChatWidget::SendButtonClick()
{
	SendMsg(mChatInput->GetText().ToString());
}

void UChatWidget::OnTextCommit(const FText& Text, ETextCommit::Type Method)
{
	switch (Method)
	{
	case ETextCommit::OnEnter:
		SendMsg(Text.ToString());
		break;
	}
}

void UChatWidget::SendMsg(const FString& msg)
{
	// 닉네임 가져오기
	UMyGameInstance* GI = Cast<UMyGameInstance>(GetGameInstance());
	FString NickName = TEXT("Unknown");
	if (GI != nullptr)
		NickName = GI->GetNickName();

	// 최종 메세지 만들기
	FString Message = NickName + TEXT(" : ") + msg;

	// 세션 가져오기
	if (mChatSession == nullptr)
		mChatSession = CNetworkManager::GetInst()->FindSession(TEXT("Chat"));

	// C++ 서버로 메세지 보내기
	// 언리얼 엔진에서 사용하는 문자열 FString = TCHAR = WIDECHAR = 2바이트
	// 글자 하나당 2바이트를 사용하기 때문에 메세지 길이*2를 해주어야 함
	int32	SendSize = Message.Len() * 2;

	uint8	Packet[PACKET_SIZE] = {};
	FMemory::Memcpy(Packet, *Message, SendSize);

	// 서버로 메세지 보내기
	mChatSession->Send(EChatPacketHeader::ChatMsg, SendSize, Packet);

	mChatInput->SetText(FText::GetEmpty());
}
