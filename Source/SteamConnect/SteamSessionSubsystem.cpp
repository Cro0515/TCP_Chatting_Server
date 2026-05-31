#include "SteamSessionSubsystem.h"

#include "GameFramework/GameSession.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/GameplayStatics.h"

///////////// 추가 //////////////
#include "Online/OnlineSessionNames.h"

#include <iostream>
#include <string>
#include <unordered_map>
#include <cstdint>

#include "MyGameInstance.h"
/////////////////////////////////





///////////// 추가 //////////////

// Base62 문자 집합 (대문자/소문자/숫자 조합)
const std::string BASE62 = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

// FString → Base62
FString FStringToBase62(const FString& InStr)
{
	// FString -> uint64
	uint64 NumericID = FCString::Strtoui64(*InStr, nullptr, 10);

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("FStringToBase62 - SessionID (int) : %llu"), NumericID));


	if (NumericID == 0)
	{
		return FString(TEXT("0"));
	}

	std::string result;
	while (NumericID > 0)
	{
		result.insert(result.begin(), BASE62[NumericID % 62]);
		NumericID /= 62;
	}

	return UTF8_TO_TCHAR(result.c_str());
}

// Base62 → FString
FString Base62ToFString(const FString& InBase62)
{
	// Base62 맵 초기화
	static std::unordered_map<char, int> charToValue;
	if (charToValue.empty())
	{
		for (int i = 0; i < 62; ++i)
		{
			charToValue[BASE62[i]] = i;
		}
	}

	// FString -> std::string
	std::string inputStr = TCHAR_TO_UTF8(*InBase62);

	uint64 value = 0;
	for (char c : inputStr)
	{
		auto it = charToValue.find(c);
		if (it == charToValue.end())
		{
			throw std::invalid_argument("잘못된 Base62 문자");
		}
		value = value * 62 + it->second;
	}

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("Base62ToFString - SessionID (int) : %llu"), value));

	// uint64 → FString (10진수 문자열)
	return FString::Printf(TEXT("%llu"), value);
}



// 저장용: FString -> UTF8 바이트 -> Base64 문자열
static FString String_To_Base64_Encode(const FString& In)
{
	FTCHARToUTF8 Conv(*In);
	return FBase64::Encode(reinterpret_cast<const uint8*>(Conv.Get()), Conv.Length());
}

// 복원용: Base64 -> UTF8 바이트 -> FString
static FString Base64_To_String_Decode(const FString& In)
{
	TArray<uint8> Bytes;
	if (!FBase64::Decode(In, Bytes))
	{
		return In; // 디코드 실패 시 원문 반환(방어코드)
	}

	FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
	return FString(Conv.Length(), Conv.Get());
}

/////////////////////////////////



void USteamSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);


	// ======= 온라인 서브시스템 인터페이스 가져오기
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (OnlineSubsystem == nullptr)
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("Init() - 온라인 서브시스템이 존재하지 않습니다.")));

		return;
	}

	OnlineSessionInterface = OnlineSubsystem->GetSessionInterface();
	// ======= 온라인 서브시스템 인터페이스 가져오기



	// ======= 델리게이트 바인딩
	if (OnlineSessionInterface.IsValid())
	{
		// 세션 생성 델리게이트 바인딩
		OnCreateSessionCompleteDelegate = FOnCreateSessionCompleteDelegate::CreateUObject(this, &USteamSessionSubsystem::OnCreateSessionComplete);
		OnlineSessionInterface->AddOnCreateSessionCompleteDelegate_Handle(OnCreateSessionCompleteDelegate);

		// 세션 초대 수락 델리게이트 바인딩
		OnSessionInviteAcceptedDelegate = FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &USteamSessionSubsystem::OnSessionInviteAccepted);
		OnlineSessionInterface->AddOnSessionUserInviteAcceptedDelegate_Handle(OnSessionInviteAcceptedDelegate);

		// 세션 참가 델리게이트 바인딩
		OnJoinSessionCompleteDelegate = FOnJoinSessionCompleteDelegate::CreateUObject(this, &USteamSessionSubsystem::OnJoinSessionComplete);
		OnlineSessionInterface->AddOnJoinSessionCompleteDelegate_Handle(OnJoinSessionCompleteDelegate);

		// 세션 제거 델리게이트 바인딩
		OnDestroySessionCompleteDelegate = FOnDestroySessionCompleteDelegate::CreateUObject(this, &USteamSessionSubsystem::OnSessionDestroyComplete);
		OnlineSessionInterface->AddOnDestroySessionCompleteDelegate_Handle(OnDestroySessionCompleteDelegate);
	}
	else
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("Init() - 세션 인터페이스가 존재하지 않습니다.")));

		return;
	}
	// ======= 델리게이트 바인딩


	// 현재 서브시스템 이름 출력
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("Subsystem %s"), *OnlineSubsystem->GetSubsystemName().ToString()));


	IOnlineIdentityPtr IdentityInterface = OnlineSubsystem->GetIdentityInterface();

	if (IdentityInterface.IsValid())
	{
		FString SteamNickName = IdentityInterface->GetPlayerNickname(0);

		UMyGameInstance* GI = Cast<UMyGameInstance>(GetGameInstance());

		if (GI)
		{
			GI->SetNickName(SteamNickName);
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				15.f,
				FColor::Green,
				FString::Printf(TEXT("Steam NickName: %s"), *SteamNickName)
			);
		}
	}

}



void USteamSessionSubsystem::Deinitialize()
{

}



void USteamSessionSubsystem::CreateGameSession(FString _SessionName, bool _PrivateType)
{
	// 온라인 세션 인터페이스가 존재하지 않을 경우
	if (!OnlineSessionInterface.IsValid())
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("CreateGameSession() - SessionInterface가 존재하지 않습니다.")));

		return;
	}

	// 이전 세션 있으면 제거 후 리턴처리
	FNamedOnlineSession* ExistingSession = OnlineSessionInterface->GetNamedSession(NAME_GameSession);
	if (ExistingSession)
	{
		OnlineSessionInterface->DestroySession(NAME_GameSession);
	
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("CreateGameSession - 이미 세션이 존재합니다.")));
		return;
	}


	// 세션 설정
	TSharedPtr<FOnlineSessionSettings> SessionSettings = MakeShareable(new FOnlineSessionSettings());
	SessionSettings->bIsLANMatch = false;				// LAN(로컬) 세션인지 여부		        // Steam, EOS 사용 시 false
	SessionSettings->NumPublicConnections = 5;			// 세션에 참가할 수 있는 플레이어 수
	SessionSettings->bAllowJoinInProgress = true;		// 게임 중도참가 허용 여부	
	SessionSettings->bShouldAdvertise = true;			// 세션 노출/검색 가능 여부 (공개/비공개)
	SessionSettings->bUsesPresence = true;				// 프레즌스 기반 세션 여부		        // Steam에서는 true
	SessionSettings->bAllowJoinViaPresence = true;		// 친구목록을 통해 참가 여부				// Steam에서는 true
	SessionSettings->bUseLobbiesIfAvailable = true;		// 로비 기반 세션 여부			        // Steam에서는 true
	// UE5에서 세션을 찾을 수 없다면 bUseLobbiesIfAvailable 옵션을 추가해야 한다.



	////////////////////// 추가 /////////////////////////////
	
	// 커스텀 키 저장
	// 방 제목 인코딩 변환(Base64)
	FString EncodeRoomName = String_To_Base64_Encode(_SessionName);

	// 방 제목 (커스텀 키) 저장
	SessionSettings->Set(FName("ROOM_NAME"), EncodeRoomName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	// EOnlineDataAdvertisementType::ViaOnlineServiceAndPing => 다른 클라이언트들이 FindSessions 했을 때 보이도록 광고(advertise)

	// 방 공개여부
	SessionSettings->Set(FName("PRIVATE_TYPE"), _PrivateType, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	////////////////////////////////////////////////////////



	// 세션 생성 호출
	OnlineSessionInterface->CreateSession(0, NAME_GameSession, *SessionSettings);
}



void USteamSessionSubsystem::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	// CreateSession 결과가 True라면,
	if (bWasSuccessful)
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
				FString::Printf(TEXT("%s 세션 생성 성공"), *SessionName.ToString()));


		// 세션 정보 가져오기
		FNamedOnlineSession* CreatedSession = OnlineSessionInterface->GetNamedSession(SessionName);
		if (CreatedSession && CreatedSession->SessionInfo.IsValid())
		{
			// TODO : [UI] 해당 세션 ID를 방코드로 사용하면 됨. 추후 숫자, 알파벳 소문자, 알파벳 대문자로 이루어진 코드로 변환 예정
			// 로비에서 해당 세션ID 및 코드를 출력하고, 복사 버튼을 통해 클립보드에 복사기능 지원해주어야 함.

			// 세션 ID 출력
			FString SessionIdStr = CreatedSession->SessionInfo->GetSessionId().ToString();
			if (GEngine)
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
					FString::Printf(TEXT("세션 고유 ID: %s"), *SessionIdStr));

			// 방 코드 변환
			FString RoomCode = FStringToBase62(SessionIdStr);
			if (GEngine)
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
					FString::Printf(TEXT("RoomCode : %s"), *RoomCode));


			// 방 코드 저장
			mRoomCode = RoomCode;
		}

		// 맵을 리슨서버로 열기
		UWorld* World = GetWorld();

		if (World)
		{
			bool bOpenListen = World->ServerTravel(TEXT("/Game/ThirdPerson/Maps/ThirdPersonMap?listen"));

			if (bOpenListen)
			{
				if (GEngine)
					GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
						FString::Printf(TEXT("리슨 서버로 레벨 전환!!")));
			}
			else
			{
				if (GEngine)
					GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
						FString::Printf(TEXT("리슨 서버로 레벨을 전환하지 못하였음!!")));
			}
		}
	}
	else
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("%s 세션 생성 실패!!"), *SessionName.ToString()));
	}
}



void USteamSessionSubsystem::DestroyGameSession()
{
	// 세션 인터페이스 체크
	if (OnlineSessionInterface.IsValid())
	{
		FNamedOnlineSession* ExistingSession = OnlineSessionInterface->GetNamedSession(NAME_GameSession);
		// NAME_GameSession으로 된 세션이 존재하는지 체크
		// 있다면,
		if (ExistingSession != nullptr)
		{
			if (GEngine)
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
					FString::Printf(TEXT("세션 존재!! 세션 제거 함수 호출")));

			// 세션 제거
			OnlineSessionInterface->DestroySession(NAME_GameSession);
		}
		// 없다면,
		else
		{
			if (GEngine)
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
					FString::Printf(TEXT("세션 존재하지 않습니다!! 타이틀 레벨로 전환")));
			// 타이틀 레벨로 전환
			UGameplayStatics::OpenLevel(GetWorld(), FName("/Game/ThirdPerson/Maps/Title.Title"));
		}
	}
	else
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
				FString::Printf(TEXT("세션 인터페이스가 존재하지 않습니다.")));
	}
}



void USteamSessionSubsystem::OnSessionDestroyComplete(FName SessionName, bool bWasSuccessful)
{
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
			FString::Printf(TEXT("세션 제거 성공!! 타이틀 레벨로 전환")));
	mRoomCode = "";

	// 타이틀 레벨로 전환
	UGameplayStatics::OpenLevel(GetWorld(), FName("/Game/ThirdPerson/Maps/Title.Title'"));
}


void USteamSessionSubsystem::OnSessionInviteAccepted(const bool bWasSuccessful, int32 ControllerId, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& InviteResult)
{
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
			TEXT("OnSessionInviteAccepted() - 세션수락 함수 호출"));


	// 세션 참가 수락 && 온라인 세션 인터페이스가 존재할때
	if (bWasSuccessful && OnlineSessionInterface.IsValid())
	{
		if (!InviteResult.IsValid())
		{
			if (GEngine)
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
					TEXT("OnSessionInviteAccepted() - InviteResult가 존재하지 않습니다."));
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, FString::Printf(TEXT("ControllerId : %d"), ControllerId));

			FString SessionNameString = FName(NAME_GameSession).ToString();
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, FString::Printf(TEXT("NAME_GameSession: %s"), *SessionNameString));
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, FString::Printf(TEXT("OwningUserName: %s"), *InviteResult.Session.OwningUserName));
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, FString::Printf(TEXT("Ping: %d ms"), InviteResult.PingInMs));

			const FOnlineSessionSettings& Settings = InviteResult.Session.SessionSettings;
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, FString::Printf(TEXT("NumPublicConnections: %d"), Settings.NumPublicConnections));
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, FString::Printf(TEXT("bIsLANMatch: %s"), Settings.bIsLANMatch ? TEXT("True") : TEXT("False")));

		}

		// 세션 참가 수락 여부
		bool bJoinStarted = OnlineSessionInterface->JoinSession(ControllerId, NAME_GameSession, InviteResult);
	}
}


void USteamSessionSubsystem::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 30.f, FColor::Green,
			FString::Printf(TEXT("OnJoinSessionComplete() - SessionName: %s, Result: %d"),
				*SessionName.ToString(), Result)
		);


	FString ResultStr;
	switch (Result)
	{
	case EOnJoinSessionCompleteResult::Success: ResultStr = "Success"; break;
	case EOnJoinSessionCompleteResult::SessionIsFull: ResultStr = "Session Is Full"; break;
	case EOnJoinSessionCompleteResult::SessionDoesNotExist: ResultStr = "Session Does Not Exist"; break;
	case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress: ResultStr = "Could Not Retrieve Address"; break;
	case EOnJoinSessionCompleteResult::AlreadyInSession: ResultStr = "Already In Session"; break;
	default: ResultStr = "Unknown"; break;
	}

	GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
		FString::Printf(TEXT("JoinSession Result: %s"), *ResultStr));

	if (!OnlineSessionInterface.IsValid())
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 30.f, FColor::Green,
				FString::Printf(TEXT("OnJoinSessionComplete() - 세션 인터페이스가 존재하지 않습니다."),
					*SessionName.ToString(), Result)
			);
		return;
	}

	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 30.f, FColor::Green,
				FString::Printf(TEXT("OnJoinSessionComplete() - 세션 참가 실패"),
					*SessionName.ToString(), Result)
			);
		return;
	}


	FString ConnectString;
	if (OnlineSessionInterface->GetResolvedConnectString(SessionName, ConnectString))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
				ConnectString);

			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
				FString::Printf(TEXT("OnJoinSessionComplete() - 멀티플레이 연결 시도")));
		}

		// 멀티플레이 연결
		APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
		if (Controller)
			Controller->ClientTravel(ConnectString, ETravelType::TRAVEL_Absolute);
	}
	else
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
				FString::Printf(TEXT("연결 실패 - %s"), *SessionName.ToString()));
	}

}


void USteamSessionSubsystem::PrintSusbsystemName()
{
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("Subsystem %s"), *OnlineSubsystem->GetSubsystemName().ToString()));

}







/////////////////////// 추가 ///////////////////////
// 게임 수동 참가 (초대장X)
void USteamSessionSubsystem::JoinGameSession(FString _RoomCode)
{
	if (!OnlineSessionInterface.IsValid())
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("FindGameSessions() - SessionInterface가 존재하지 않습니다.")));
		return;
	}

	// 입력된 세션 ID 저장
	mInputSessionId = Base62ToFString(_RoomCode);

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
			FString::Printf(TEXT("SessionID : %s"), *mInputSessionId));

	// 세션 검색 옵션
	SessionSearch = MakeShareable(new FOnlineSessionSearch());
	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;
	SessionSearch->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);
	SessionSearch->QuerySettings.Set(SEARCH_DEDICATED_ONLY, false, EOnlineComparisonOp::Equals); // 리슨 서버만 검색


	// 참가용 세션 검색 델리게이트 바인딩
	OnFindSessionsCompleteHandle = OnlineSessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &USteamSessionSubsystem::OnFindSessionComplete_JoinSession)
	);


	// 세션 검색 호출 (0은 로컬 사용자 인덱스)
	bool bSucces = OnlineSessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
}



void USteamSessionSubsystem::OnFindSessionComplete_JoinSession(bool bWasSuccessful)
{
	// 델리게이트 해제
	OnlineSessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(OnFindSessionsCompleteHandle);

	if (!bWasSuccessful || !OnlineSessionInterface.IsValid() || !SessionSearch.IsValid())
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("OnFindSessionComplete - 세션 검색 실패")));
		return;
	}

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
			FString::Printf(TEXT("OnFindSessionComplete() - 세션 검색 완료, %d개 발견"), SessionSearch->SearchResults.Num()));


	// 입력받은 SessionId와 매칭
	for (const FOnlineSessionSearchResult& Result : SessionSearch->SearchResults)
	{
		FString FoundId = Result.GetSessionIdStr();
		if (FoundId == mInputSessionId)
		{
			if (GEngine)
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
					FString::Printf(TEXT("세션 ID 매칭됨 → JoinSession 시도: %s"), *FoundId));


			if (!Result.IsValid() || !Result.Session.SessionInfo.IsValid())
			{
				UE_LOG(LogTemp, Error, TEXT("Invalid session search result"));
				continue;
			}



			if (Result.Session.SessionInfo->GetSessionId().ToString() == mInputSessionId)
			{
				bool bJoinStarted = OnlineSessionInterface->JoinSession(0, NAME_GameSession, Result);

				if (!bJoinStarted)
				{
					if (GEngine)
						GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
							FString::Printf(TEXT("OnFindSessionComplete() - 세션 참가 실패")));
				}
				return;
			}
		}
	}

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("JoinGameSession() - 입력한 ID(%s)와 일치하는 세션을 찾지 못했습니다."), *mInputSessionId));
}



// 세션 목록 검색
void USteamSessionSubsystem::FindGameSessionList()
{
	if (!OnlineSessionInterface.IsValid())
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("FindGameSessions() - SessionInterface가 존재하지 않습니다.")));
		return;
	}

	// 세션 검색 설정
	SessionSearch = MakeShareable(new FOnlineSessionSearch());
	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;
	SessionSearch->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);
	SessionSearch->QuerySettings.Set(SEARCH_DEDICATED_ONLY, false, EOnlineComparisonOp::Equals); // 리슨 서버만 검색

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
			FString::Printf(TEXT("세션 검색 시작")));

	// 세션 검색용 델리게이트 바인딩
	OnFindSessionsCompleteHandle = OnlineSessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &USteamSessionSubsystem::OnFindSessionComplete_ListSearch));


	// 세션 검색 호출 (0은 로컬 사용자 인덱스)
	bool bSucces = OnlineSessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
}


// 세션 목록 검색 완료시 호출되는 델리게이트 함수
void USteamSessionSubsystem::OnFindSessionComplete_ListSearch(bool bWasSuccessful)
{
	// 델리게이트 해제
	OnlineSessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(OnFindSessionsCompleteHandle);

	if (!OnlineSessionInterface.IsValid() || !SessionSearch.IsValid())
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("OnFindSessionsComplete() - 유효하지 않은 인터페이스 또는 검색 객체")));
		return;
	}

	if (GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("FindSessionList %s"), bWasSuccessful ? TEXT("성공") : TEXT("실패")));

	if (bWasSuccessful && SessionSearch->SearchResults.Num() > 0)
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
				FString::Printf(TEXT("검색된 세션 수: %d"), SessionSearch->SearchResults.Num()));

		for (int32 i = 0; i < SessionSearch->SearchResults.Num(); ++i)
		{
			const FOnlineSessionSearchResult& Result = SessionSearch->SearchResults[i];
			const FString ServerName = Result.GetSessionIdStr();
			const FString HostName = Result.Session.OwningUserName;
			const int32 MaxPlayers = Result.Session.SessionSettings.NumPublicConnections;
			const int32 CurrentPlayers = MaxPlayers - Result.Session.NumOpenPublicConnections;

			// 방 이름 가져오기
			FString Encoded;
			FString RoomName;

			if (Result.Session.SessionSettings.Get(FName("ROOM_NAME"), Encoded))
			{
				RoomName = Base64_To_String_Decode(Encoded);
			}

			// 방 공개여부 가져오기
			bool bPrivateType;
			Result.Session.SessionSettings.Get(FName("PRIVATE_TYPE"), bPrivateType);

			// 방이 공개 상태일때
			//if (bPrivateType == true)
			//{
				if (GEngine)
					GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
						FString::Printf(TEXT("[%d] 세션ID: %s | 방 제목 : %s | 호스트: %s | 플레이어: %d/%d | 공개여부 : %s"),
							i + 1, *ServerName, *RoomName, *HostName, CurrentPlayers, MaxPlayers, bPrivateType ? TEXT("True") : TEXT("False")));
			//}
		}
	}
	else
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
				FString::Printf(TEXT("세션이 검색되지 않았습니다.")));
	}
}


// 세션 업데이트 (인원 수 새로고침용)
void USteamSessionSubsystem::JustUpdateSession()
{
	GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green,
		FString::Printf(TEXT("플레이어 수 새로고침")));


	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	FOnlineSessionSettings* SessionSettings = SessionInterface->GetSessionSettings(NAME_GameSession);

	SessionInterface->UpdateSession(NAME_GameSession, *SessionSettings, true);
}


// 세션 활성/비활성 업데이트
void USteamSessionSubsystem::UpdateSession_Private(bool _private)
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	FOnlineSessionSettings* SessionSettings = SessionInterface->GetSessionSettings(NAME_GameSession);

	// 커스텀 필드값 방 공개여부
	// 세션 목록에만 안보이고 초대 및 참가 가능
	SessionSettings->Set(FName("PRIVATE_TYPE"), _private, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	// 초대 및 참가도 불가능하게 변경
	//SessionSettings->bAllowJoinInProgress = _private;		// 참가 막기
	//SessionSettings->bShouldAdvertise = _private;			// 세션 목록
	//SessionSettings->bAllowJoinViaPresence = _private;	//친구 참가

	if (_private)
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue,
			FString::Printf(TEXT("세션 공개")));
	else
		GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red,
			FString::Printf(TEXT("세션 비공개")));

	SessionInterface->UpdateSession(NAME_GameSession, *SessionSettings, true);
}

////////////////////////////////////////////////////
