#include "TitleGameMode.h"
#include "Network/NetworkManager.h"


ATitleGameMode::ATitleGameMode()
{
	// 타이틀용 Playercontroller 지정
	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerBPClass
	(TEXT("/Game/Controller/BP_TitleController.BP_TitleController_C"));
	if (PlayerControllerBPClass.Class != NULL)
		PlayerControllerClass = PlayerControllerBPClass.Class;

	// 타이틀용 Pawn Calss 지정
	DefaultPawnClass = nullptr;

}


void ATitleGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	
}
