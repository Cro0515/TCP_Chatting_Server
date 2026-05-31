// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "NetworkInfo.h"
#include "../GameDefine.h"


class STEAMCONNECT_API CNetworkSession
{
	// NetworkManager에서만 세션을 생성 할 수 있게끔 friend 처리
	friend class CNetworkManager;

public:
	CNetworkSession();
	~CNetworkSession();

private:
	FString	mName;						// 세션 이름
	FSocket* mSocket = nullptr;			// 소켓의 주소
	bool	mConnect = false;			// 세션 연결 상태

	// Send와 Receive 했을때 저장해둘 버퍼
	uint8	mReceivePacket[PACKET_SIZE] = {};
	uint8	mSendPacket[PACKET_SIZE] = {};


public:
	// 연결 여부 확인 함수
	bool IsConnect()	const
	{
		return mConnect;
	}

	// 소켓 이름 가져오는 함수
	const FString& GetName()	const
	{
		return mName;
	}

	// 소켓 이름 지정
	void SetName(const FString& Name)
	{
		mName = Name;
	}

public:
	// 접속요청 함수
	bool Connect(const FString& IpAddr, int32 Port);

	// 연결되어있는 소켓 접속 끊기
	void Close();

	// 패킷을 받는 함수
	bool Receive(int32& PacketHeader, int32& Size, uint8* Packet);
	
	// 패킷을 보내는 함수
	bool Send(int32 PacketHeader, int32 Size, uint8* Packet);


};
