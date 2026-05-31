#pragma once

#include "NetworkInfo.h"
#include "../GameDefine.h"

// 패킷큐의 Head부분과 Tail부분이 만나는 부분으로 인해 실제 사이즈+1 해주어야 함.
#define PacketQueue_Size 201


class STEAMCONNECT_API CPacketQueue
{
public:
	CPacketQueue();
	~CPacketQueue();

private:
	FCriticalSection	mCrt;

	FPacketData		mQueue[PacketQueue_Size] = {};
	int32			mHead = 0;
	int32			mTail = 0;
	int32			mSize = 0;

public:
	void Push(int32 Header, int32 Size, uint8* Packet);
	void Pop(int32& Header, int32& Size, uint8* Packet);
	bool Empty();
	int32 Size();
	void Clear();
};

