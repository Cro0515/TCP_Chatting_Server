#pragma once


#define PACKET_SIZE 1024	// 패킷 사이즈

#define CHAT_PORT 1920		// 채팅서버 포트번호 지정


// 클라이언트 <-> 서버 공용 패킷헤더
namespace EChatPacketHeader
{
	enum  Type
	{
		ChatMsg,	// 채팅 메세지
		ErrorMsg,	// 에러	메세지
	};
}

struct FPacketData
{
	int32	Header;		// 4바이트
	int32	Size;		// 4바이트
	uint8	Data[1024];	//
};


struct FPacktPos
{
	int32	Header;
	int32	Size;
	FVector	Pos;
};
