#include <iostream>
#include <WinSock2.h>
#include <process.h>
#include <list>
#include <mutex>

#pragma comment(lib, "ws2_32.lib")

// 크리티컬 섹션
CRITICAL_SECTION gUserCS;

// 스레드 리스트
std::list<HANDLE> gThreadList;

//접속된 유저들의 소켓들을 저장할 리스트
std::list<SOCKET> gUserList;


unsigned int ReceiveThread(void* Param)
{
	SOCKET	Socket = (SOCKET)Param;

	while (true)
	{
		char	Msg[1024] = {};

		//리시브를 하면 데이터가 들어올때까지 멈춤
		//멈춰있는동안 다른작업을 할 수 없기 때문에 스레드를 이용 (멀티스레드)

		//데이터를 전송받으면 Msg부분에 들어옴
		int Size = recv(Socket, Msg, 1024, 0);

		// 클라이언트 종료 || 에러 발생시
		if (Size == 0 || Size == SOCKET_ERROR)
			break;

		// cmd에 메세지 출력
		std::cout << Msg << std::endl;


		// 크리티컬 섹션 - 락
		EnterCriticalSection(&gUserCS);

		// 멀티스레드이기 때문에 다른 스레드에서 gUserList를 접근하면 문제가 생길 수 있음
		std::list<SOCKET>::iterator iter = gUserList.begin();
		std::list<SOCKET>::iterator iterEnd = gUserList.end();

		for (; iter != iterEnd; ++iter)
		{
			// 모든 유저한테 전달
			int SendSize = send(*iter, Msg, Size, 0);

			if (SendSize == SOCKET_ERROR)
			{
				// 전송 실패 처리
				std::cout << "Message Send Failed" << std::endl;
			}
		}

		// 크리티컬 섹션 - 언락
		LeaveCriticalSection(&gUserCS);
	}

	// 크리티컬 섹션 - 락
	EnterCriticalSection(&gUserCS);

	// 유저 목록에서 제거
	gUserList.remove(Socket);

	// 크리티컬 섹션 - 언락
	LeaveCriticalSection(&gUserCS);




	// 소켓 끊기
	closesocket(Socket);

	std::cout << Socket << " Client Disconnect" << std::endl;

	return 0;
}

int main()
{
	WSADATA wsaData;

	// 윈도우 소켓 사용시
	// WSAStartup과 WSACleanup 사이에 소켓 코드	를 작성하면 된다.
	WSAStartup(MAKEWORD(2, 2), &wsaData);

	// 크리티컬 섹션 객체 초기화
	InitializeCriticalSection(&gUserCS);


	SOCKET ListenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	SOCKADDR_IN ListenAddr = {};		

	// 주소체계
	ListenAddr.sin_family = PF_INET;				
	// 포트지정
	ListenAddr.sin_port = htons(1920);									
	// IP주소 셋팅			
	ListenAddr.sin_addr.s_addr = htonl(INADDR_ANY);


	// ListenSocket에 설정들을 묶어주기
	bind(ListenSocket, (SOCKADDR*)&ListenAddr, sizeof(ListenAddr));

	// 대기열
	listen(ListenSocket, 5);

	// 루프를 계속 돌면서 Listen 소켓으로 접속요청을 받기
	while (true)
	{
		SOCKADDR_IN ClientAddr = {};
		int ClientAddrSize = sizeof(ClientAddr);
		
		// 접속요청이 있을때까지 여기서 대기
		SOCKET ClientSocket = accept(ListenSocket, (SOCKADDR*)&ClientAddr, &ClientAddrSize);

		std::cout << ClientSocket << " Client Connect" << std::endl;


		// 크리티컬 섹션 - 락
		EnterCriticalSection(&gUserCS);

		//유저 저장
		gUserList.push_back(ClientSocket);

		// 크리티컬 섹션 - 언락
		LeaveCriticalSection(&gUserCS);

		HANDLE hThread = (HANDLE)_beginthreadex(
			0,
			0,
			ReceiveThread,
			(void*)ClientSocket,
			0,
			0
		);

		// 스레드 핸들 리소스 정리
		CloseHandle(hThread);


		//스레드 저장
		gThreadList.push_back(hThread);
	}

	// 크리티컬 섹션 객체 제거
	DeleteCriticalSection(&gUserCS);

	WSACleanup();

	return 0;
}