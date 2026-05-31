#include "ReceiveThread.h"
#include "NetworkSession.h"
#include "PacketQueue.h"

CReceiveThread::CReceiveThread()
{
}

CReceiveThread::~CReceiveThread()
{
}

bool CReceiveThread::Init()
{
	return true;
}

uint32 CReceiveThread::Run()
{
	uint8	Packet[PACKET_SIZE] = {};
	int32	Header = 0;
	int32	Size = 0;

	// mLoop가 false여도 초기 한번은 실행되어야 하기 때문에
	// do wile을 사용
	do
	{
		if (mSession != nullptr)
		{
			if (mSession->Receive(Header, Size, Packet) == false)
				return 0;

			// 패킷 큐에 데이터를 추가
			mQueue->Push(Header, Size, Packet);
		}
	} while (mLoop);


	return 0;
}

void CReceiveThread::Stop()
{
}

void CReceiveThread::Exit()
{
}