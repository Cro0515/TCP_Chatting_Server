#pragma once
#include "../GameDefine.h"

class STEAMCONNECT_API CThreadBase : public FRunnable
{
public:
	CThreadBase();
	~CThreadBase();

protected:
	bool	mLoop = true;		// 루프 여부
	FString	mName;				// 스레드 이름

public:
	// 스레드 이름 설정 함수
	void SetName(const FString& Name)
	{
		mName = Name;
	}

	// 루프 설정 함수
	void SetLoop(bool Loop)
	{
		mLoop = Loop;
	}

public:
	virtual bool Init();
	virtual uint32 Run();		// 순수가상함수
	virtual void Stop();
	virtual void Exit();
};

