#pragma once

#include "../GameDefine.h"
#include "NetworkInfo.h"
#include "ThreadBase.h"

class STEAMCONNECT_API CReceiveThread : public CThreadBase
{
public:
	CReceiveThread();
	~CReceiveThread();

private:
	class CNetworkSession* mSession = nullptr;
	class CPacketQueue* mQueue = nullptr;

public:
	void SetSession(class CNetworkSession* Session)
	{
		mSession = Session;
	}

	void SetPacketQueue(class CPacketQueue* Queue)
	{
		mQueue = Queue;
	}

public:
	virtual bool Init();
	virtual uint32 Run();
	virtual void Stop();
	virtual void Exit();
};
