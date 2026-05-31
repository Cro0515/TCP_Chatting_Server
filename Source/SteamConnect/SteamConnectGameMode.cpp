#include "SteamConnectGameMode.h"
#include "SteamConnectCharacter.h"
#include "UObject/ConstructorHelpers.h"

ASteamConnectGameMode::ASteamConnectGameMode()
{
	// 인 게임용 Playercontroller 지정
	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerBPClass
	(TEXT("/Game/Controller/BP_TestContoller.BP_TestContoller_C"));
	if (PlayerControllerBPClass.Class != NULL)
		PlayerControllerClass = PlayerControllerBPClass.Class;

	// 인 게임용 Pawn Calss 지정
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass
	(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (PlayerPawnBPClass.Class != NULL)
		DefaultPawnClass = PlayerPawnBPClass.Class;
}
