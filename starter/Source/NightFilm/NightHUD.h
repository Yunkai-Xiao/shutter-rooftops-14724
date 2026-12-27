#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NightHUD.generated.h"
UCLASS()
class ANightHUD: public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Art;
    int32 Stage=0, X=48, Face=1, Tick=0, Frames=0;
    double Accumulator=0;
    bool Paused=false, Slow=false;
};
