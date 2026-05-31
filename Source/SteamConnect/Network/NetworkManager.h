#pragma once

#include "../GameDefine.h"
#include "NetworkInfo.h"
#include "PacketQueue.h"
#include "ThreadBase.h"

class CNetworkSession;

struct FThreadInfo
{
	CThreadBase* Action;
	FRunnableThread* Thread;	// 실제 쓰레드
};


// 서버랑 연결되는 소켓과 소켓을 동작시키기 위한 스레드를 만들고 사용
class STEAMCONNECT_API CNetworkManager
{
public:
	CNetworkManager();
	~CNetworkManager();

private:
	TMap<FString, class CNetworkSession*> mSessionMap;
	TMap<FString, FThreadInfo*> mThreadMap;
	TMap<FString, class CPacketQueue*>	mPacketQueueMap;

public:
	void Init();

	bool CheckSession(const FString& Name);
	bool Connect(const FString& Name, const FString& IpAddr, int32 Port);
	bool Close(const FString& Name);

	bool Receive(const FString& Name, int32& PacketHeader, int32& Size, uint8* Packet);
	bool Send(const FString& Name, int32 PacketHeader, int32 Size, uint8* Packet);
	
	class CNetworkSession* FindSession(const FString& Name);
	bool RemoveSession(const FString& Name);

	bool CreatePacketQueue(const FString& Name);
	class CPacketQueue* FindPacketQueue(const FString& Name);

public:
	bool SuspendThread(const FString& Name, bool Pause);
	bool RemoveThread(const FString& Name);

	template <typename T>
	FThreadInfo* CreateThread(const FString& Name)
	{
		if (mThreadMap.Contains(Name))
			return nullptr;

		FThreadInfo* Info = new FThreadInfo;

		Info->Action = new T;

		Info->Action->SetName(Name);

		Info->Action->Init();

		// FRunnableThread::Create = 언리얼 쓰레드 생성 함수
		Info->Thread = FRunnableThread::Create(Info->Action, *Name);
		Info->Thread->Suspend();

		// 삭제를 위해 쓰레드를 맵에다 담아놓기
		mThreadMap.Emplace(Name, Info);

		return Info;
	}

private:
	static CNetworkManager* mInst;

public:

	// 인스턴스 가져오는 함수
	static CNetworkManager* GetInst()
	{
		if (mInst == nullptr)
			mInst = new CNetworkManager;

		return mInst;
	}

	// 인스턴스 삭제 함수
	static void DestroyInst()
	{
		if (mInst != nullptr)
		{
			delete mInst;
			mInst = nullptr;
		}
	}


public:

};
