#pragma once

#include "GameDefine.h"
#include "GameFramework/GameModeBase.h"
#include "TitleGameMode.generated.h"

UCLASS()
class STEAMCONNECT_API ATitleGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	ATitleGameMode();


protected:
	// Title 게임모드가 제거될때 실행
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason);

};
