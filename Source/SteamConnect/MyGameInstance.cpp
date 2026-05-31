// Fill out your copyright notice in the Description page of Project Settings.


#include "MyGameInstance.h"
#include "Network/NetworkManager.h"


UMyGameInstance::UMyGameInstance()
{
}

UMyGameInstance::~UMyGameInstance()
{
	// 네트워크 매니저 제거
	CNetworkManager::DestroyInst();
}

void UMyGameInstance::Init()
{
	Super::Init();

	// 네트워크 매니저 초기화
	CNetworkManager::GetInst()->Init();
}

void UMyGameInstance::SetNickName(FString nickname)
{
	NickName = nickname;
}

FString UMyGameInstance::GetNickName()
{
	return NickName;
}
