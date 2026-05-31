#include "NetworkManager.h"
#include "NetworkSession.h"


// 싱글톤으로 관리하기 위한 static 멤버변수
CNetworkManager* CNetworkManager::mInst = nullptr;


CNetworkManager::CNetworkManager()
{

}

CNetworkManager::~CNetworkManager()
{
	// 패킷 큐 맵내의 원소 제거
	for (auto& Queue : mPacketQueueMap)
	{
		delete Queue.Value;
	}

	// 세션들 연결 끊기
	for (auto& Session : mSessionMap)
	{
		Session.Value->Close();

		delete Session.Value;
	}
}

void CNetworkManager::Init()
{
}

bool CNetworkManager::CheckSession(const FString& Name)
{
	return mSessionMap.Contains(Name);
}

bool CNetworkManager::Connect(const FString& Name, const FString& IpAddr, int32 Port)
{
	CNetworkSession* Session = nullptr;

	// 해당하는 세션이 없을 경우
	if (CheckSession(Name) == false)
	{
		// 세션이 없을 경우 새로 생성한다.
		Session = new CNetworkSession;

		Session->SetName(Name);

		// 세션 추가
		mSessionMap.Emplace(Name, Session);
	}
	else
		Session = FindSession(Name);

	// 이미 세션에 연결되어있는 경우 방지
	if (Session->IsConnect() == true)
		return false;

	// 세션 연결 요청
	return Session->Connect(IpAddr, Port);
}

bool CNetworkManager::Close(const FString& Name)
{
	// 세션이 없다면,
	if (CheckSession(Name) == false)
		return false;

	CNetworkSession* Session = FindSession(Name);

	// 연결상태가 아니라면,
	if (Session->IsConnect() == false)
		return false;

	Session->Close();

	return true;
}

bool CNetworkManager::Receive(const FString& Name, int32& PacketHeader, int32& Size, uint8* Packet)
{
	// 세션이 없다면,
	if (CheckSession(Name) == false)
		return false;

	CNetworkSession* Session = FindSession(Name);

	// 연결상태가 아니라면,
	if (Session->IsConnect() == false)
		return false;

	return Session->Receive(PacketHeader, Size, Packet);
}

bool CNetworkManager::Send(const FString& Name, int32 PacketHeader, int32 Size, uint8* Packet)
{
	// 세션이 없다면,
	if (CheckSession(Name) == false)
		return false;

	CNetworkSession* Session = FindSession(Name);

	// 연결상태가 아니라면,
	if (Session->IsConnect() == false)
		return false;

	return Session->Send(PacketHeader, Size, Packet);
}

CNetworkSession* CNetworkManager::FindSession(const FString& Name)
{
	// 같은 이름이 없을 경우 nullptr을 반환
	if (mSessionMap.Contains(Name) == false)
		return nullptr;

	// 이름이 있을 경우 찾아서 동적할당한 Session의 주소를 반환
	return mSessionMap.FindRef(Name);
}

bool CNetworkManager::RemoveSession(const FString& Name)
{
	// 같은 이름이 없을 경우 nullptr을 반환
	if (mSessionMap.Contains(Name) == false)
		return false;

	CNetworkSession* Session = FindSession(Name);

	delete Session;

	mSessionMap.Remove(Name);

	return true;
}

bool CNetworkManager::CreatePacketQueue(const FString& Name)
{
	if (mPacketQueueMap.Contains(Name))
		return false;

	CPacketQueue* Queue = new CPacketQueue;

	mPacketQueueMap.Emplace(Name, Queue);

	return true;
}

CPacketQueue* CNetworkManager::FindPacketQueue(const FString& Name)
{
	if (!mPacketQueueMap.Contains(Name))
		return nullptr;

	return mPacketQueueMap.FindRef(Name);
}

bool CNetworkManager::SuspendThread(const FString& Name, bool Pause)
{
	// 같은 이름이 없을 경우 nullptr 반환
	if (mThreadMap.Contains(Name) == false)
		return false;

	mThreadMap.FindRef(Name)->Thread->Suspend(Pause);

	return true;
}

bool CNetworkManager::RemoveThread(const FString& Name)
{
	// 같은 이름이 없을 경우 nullptr 반화
	if (mThreadMap.Contains(Name) == false)
		return false;

	FThreadInfo* Info = mThreadMap.FindRef(Name);

	Info->Action->Exit();				// 끝내기
	Info->Thread->Kill();				// 쓰레드 삭제
	Info->Thread->WaitForCompletion();	// 완료될때까지 대기

	// 동적할당 제거 및 메모리 해제
	delete Info->Action;
	delete Info->Thread;
	delete Info;

	mThreadMap.Remove(Name);

	return true;
}
