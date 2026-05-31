// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "SteamSessionSubsystem.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)	
class STEAMCONNECT_API USteamSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	

public:
	// 온라인 세션 인터페이스
	TSharedPtr<class IOnlineSession, ESPMode::ThreadSafe> OnlineSessionInterface;


private:
	// 세션 생성 성공시 호출 될 델리게이트
	FOnCreateSessionCompleteDelegate OnCreateSessionCompleteDelegate;

	// 세션 초대 수락시 호출 될 델리게이트
	FOnSessionUserInviteAcceptedDelegate OnSessionInviteAcceptedDelegate;

	// 세션 참가 성공시 호출 될 델리게이트
	FOnJoinSessionCompleteDelegate OnJoinSessionCompleteDelegate;

	// 세션 제거 성공 델리게이트
	FOnDestroySessionCompleteDelegate OnDestroySessionCompleteDelegate;


	///////////////////// 추가 /////////////////////

	// 방 코드
	FString mRoomCode;

	// 입력받은 세션ID 저장용 변수
	FString mInputSessionId;



	// 검색 할 세션
	TSharedPtr<FOnlineSessionSearch> SessionSearch;
	// 세션 검색 성공시 델리게이트 등록 할 핸들
	FDelegateHandle OnFindSessionsCompleteHandle;

	////////////////////////////////////////////////






public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;


public:
	// 세션 생성 함수
	UFUNCTION(BlueprintCallable)
	void CreateGameSession(FString _SessionName, bool _PrivateType);
	

	UFUNCTION(BlueprintCallable)
	void PrintSusbsystemName();




	///////////////////// 추가 /////////////////////
	
	// 게임 세션 제거
	UFUNCTION(BlueprintCallable)
	void DestroyGameSession();

	// 게임 세션 참가
	UFUNCTION(BlueprintCallable)
	void JoinGameSession(FString _RoomCode);

	// 게임 세션 목록 찾기
	UFUNCTION(BlueprintCallable)
	void FindGameSessionList();

	// 세션 입장/퇴장시 현재 세션셋팅 그대로 업데이트하여 인원수 갱신
	UFUNCTION(BlueprintCallable)
	void JustUpdateSession();

	// 세션 입장/퇴장시 현재 세션셋팅 그대로 업데이트하여 인원수 갱신
	UFUNCTION(BlueprintCallable)
	void UpdateSession_Private(bool _private);

	///////////////////////////////////////////////




private:
	// 세션 생성 콜백 함수
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);

	// 세션 초대 수락 콜백 함수
	void OnSessionInviteAccepted(const bool bWasSuccessful, int32 ControllerId, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& InviteResult);

	// 초대장을 통한 세션 참가 성공시 콜백 함수
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);





	///////////////////// 추가 /////////////////////
	// 세션 제거 성공시 콜백 함수
	void OnSessionDestroyComplete(FName SessionName, bool bWasSuccessful);

	// 세션 검색 성공시 호출 될 델리게이트 함수
	void OnFindSessionComplete_ListSearch(bool bWasSuccessful);

	// 세션 참가용 검색 성공시 호출 될 델리게이트 함수
	void OnFindSessionComplete_JoinSession(bool bWasSuccessful);
	///////////////////////////////////////////////

};
