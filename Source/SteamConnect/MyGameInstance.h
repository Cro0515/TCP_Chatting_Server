#pragma once

#include "GameDefine.h"
#include "Engine/GameInstance.h"
#include "MyGameInstance.generated.h"



UCLASS()
class STEAMCONNECT_API UMyGameInstance : public UGameInstance
{
	GENERATED_BODY()

private:
	FString NickName;


public:
	UMyGameInstance();
	~UMyGameInstance();

public:
	virtual void Init();

public:
	void SetNickName(FString nickname);
	FString GetNickName();
};
