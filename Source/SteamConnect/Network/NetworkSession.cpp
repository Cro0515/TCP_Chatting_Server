#include "NetworkSession.h"


CNetworkSession::CNetworkSession()
{
}

CNetworkSession::~CNetworkSession()
{
	// 전부 제거
	Close();
}

bool CNetworkSession::Connect(const FString& IpAddr, int32 Port)
{
    // PLATFORM_SOCKETSUBSYSTEM = 플랫폼별 소켓 서브시스템
    // NAME_Stream = 연결 지향형 (TCP)
    // NAME_Datagram = 비연결 지향형 (UDP)
    mSocket = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateSocket(NAME_Stream,
        TEXT("Default"), false);

    // 문자열로 들어온 주소를 실제 주소로 만들어줌
    FIPv4Address    ip;
    FIPv4Address::Parse(IpAddr, ip);

    // 객체생성 - IP와 Port를 합친 최종 주소를 만들기
    TSharedRef<FInternetAddr> Addr = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();

    // IP설정
    Addr->SetIp(ip.Value);
    Addr->SetPort(Port);

    // 접속 요청
    mConnect = mSocket->Connect(*Addr);

    return mConnect;
}

void CNetworkSession::Close()
{
    if (mConnect == true)
    {
        mSocket->Close();

        // FSocket은 언리얼 객체가 아니라 직접 메모리 관리
        delete mSocket;
        mSocket = nullptr;
        mConnect = false;
    }
}

bool CNetworkSession::Receive(int32& PacketHeader, int32& Size, uint8* Packet)
{
    if (mConnect == false)
        return false;

    // A
    int32 RecvSize = 0;

    // 상대방으로부터 패킷을 받는 명령
    // 동기화 방식이기 때문에 데이터가 언제 들어올지 모르기 때문에 미리 받아놓는 함수를 호출
    bool Result = mSocket->Recv(mReceivePacket, PACKET_SIZE, RecvSize, ESocketReceiveFlags::None);

    // Result가 false거나 Size가 0이라면, 데이터 전송받은것이 없거나 타임아웃
    // 연결된 상대방이 데이터를 보냈다면 아래줄로 넘어간다
    if (!Result || RecvSize == 0)
        return false;

    // A:최소한 헤더 8바이트는 넘어와야 한다.
    if (RecvSize < 8)
        return false;

    // C++의 memcpy, memset의 언리얼 버전 (FMemory를 통해 지원)
    FMemory::Memcpy(&PacketHeader, mReceivePacket, 4);
    FMemory::Memcpy(&Size, mReceivePacket + 4, 4);

    // A:패킷 데이터 크기 검증
    if (Size < 0 || Size > PACKET_SIZE - 8)
        return false;

    // A:실제 받은 크기보다 Size가 크면 아직 데이터가 덜 온 상태
    if (RecvSize < Size + 8)
        return false;


    FMemory::Memcpy(Packet, mReceivePacket + 8, Size);

    return true;
}

bool CNetworkSession::Send(int32 PacketHeader, int32 Size, uint8* Packet)
{
    if (mConnect == false)
        return false;

    if (Size < 0 || Size > PACKET_SIZE - 8)
        return false;

    FMemory::Memcpy(mSendPacket, &PacketHeader, 4);     // 패킷의 헤더부분 카피
    FMemory::Memcpy(mSendPacket + 4, &Size, 4);         // 패킷의 Size부분 카피
    FMemory::Memcpy(mSendPacket + 8, Packet, Size);     // 패킷의 데이터 부분 카피

    int32 TotalSize = Size + 8;
    int32 SentSize = 0;

    // 패킷의 전체크기 = 데이터 부분 크기 + Size 부분 크기 + PacketHeather부분 크기
    bool Result = mSocket->Send(mSendPacket, Size + 8, Size);

    if (!Result || SentSize != TotalSize)
        return false;

    return true;
}
