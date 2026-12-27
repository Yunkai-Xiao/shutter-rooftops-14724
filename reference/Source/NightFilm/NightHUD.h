#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Run.h"
#include "NightHUD.generated.h"
UCLASS()
class ANightHUD: public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Art;
    Roof::Run Game;
    Roof::Keys Sent;
    bool Driving=false, EnterDown=false, InputOk=true;
    int32 AudioWait=0, Frames=0, Replay=-1, Hold=0, DemoTick=0, Scene=0, Panel=0;
    bool Gallery=false, Started=false, Slow=false, Paused=false, Sound=true, Demo=false, PendingJump=false, PendingSnap=false;
    double Bank=0, Life=0;
};


