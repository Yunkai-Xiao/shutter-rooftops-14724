#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NightFilmMode.generated.h"

UCLASS()
class ANightFilmMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANightFilmMode();
    void StartPlay() override;
};

