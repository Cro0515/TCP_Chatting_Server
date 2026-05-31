#pragma once

#include "EngineMinimal.h"
#include "Engine.h"

#include "Networking.h"				// 언리얼 네트워킹 관련 헤더 (TCP/UDP)
#include "Sockets.h"				// 소켓 사용하기위한 헤더
#include "SocketSubsystem.h"		// 플랫폼별 소켓 시스템
#include "HAL/Runnable.h"			// 언리얼 스레드 사용시 필요 (작업 클래스)
#include "HAL/RunnableThread.h"		// 언리얼 스레드 사용시 필요 (생성/실행)

//#include "Runtime/Online/HTTP/Public/Http.h"	// Http 통신의 경우