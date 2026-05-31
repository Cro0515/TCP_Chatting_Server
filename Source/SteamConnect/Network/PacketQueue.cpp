#include "PacketQueue.h"

CPacketQueue::CPacketQueue()
{
}

CPacketQueue::~CPacketQueue()
{
}


void CPacketQueue::Push(int32 Header, int32 Size, uint8* Packet)
{
    FScopeLock  lock(&mCrt);

    if (mSize == PacketQueue_Size - 1)
        return;

    mTail = (mTail + 1) % PacketQueue_Size;

    mQueue[mTail].Header = Header;
    mQueue[mTail].Size = Size;

    FMemory::Memcpy(mQueue[mTail].Data, Packet, Size);

    ++mSize;
}

void CPacketQueue::Pop(int32& Header, int32& Size, uint8* Packet)
{
    FScopeLock  lock(&mCrt);

    if (mSize == 0)
        return;

    mHead = (mHead + 1) % PacketQueue_Size;

    Header = mQueue[mHead].Header;
    Size = mQueue[mHead].Size;

    FMemory::Memcpy(Packet, mQueue[mHead].Data, Size);

    --mSize;
}

bool CPacketQueue::Empty()
{
    // 다른 스레드가 큐를 사용중일 수 있으므로 Lock
    FScopeLock lock(&mCrt);
    return mSize == 0;
}

int32 CPacketQueue::Size()
{
    // 다른 스레드가 큐를 사용중일 수 있으므로 Lock
    FScopeLock lock(&mCrt);
    return mSize;
}

void CPacketQueue::Clear()
{
    // 다른 스레드가 큐를 사용중일 수 있으므로 Lock
    FScopeLock lock(&mCrt);

    mSize = 0;
    mHead = 0;
    mTail = 0;
}
