#include "NightHUD.h"
#include "PixelStage.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void ANightHUD::DrawHUD(){
    using namespace Roof;
    if(!Canvas||!Canvas->SizeX||!Canvas->SizeY||!LoadArt(Art))return;
    auto* pc=GetOwningPlayerController();if(!pc)return;
    auto press=[&](FKey key){return pc->WasInputKeyJustPressed(key);};
    auto held=[&](FKey key){return pc->IsInputKeyDown(key);};
    if(press(EKeys::Escape))FPlatformMisc::RequestExit(false);
    if(press(EKeys::P))Paused=!Paused;
    if(press(EKeys::C))Slow=!Slow;
    if(press(EKeys::One))Stage=0;
    if(press(EKeys::Two))Stage=1;
    if(press(EKeys::Three))Stage=2;
    if(press(EKeys::R)){X=StartX;Tick=0;}
    Keys input{int(held(EKeys::D)||held(EKeys::Right))-int(held(EKeys::A)||held(EKeys::Left)),
               held(EKeys::SpaceBar),held(EKeys::X)||held(EKeys::LeftMouseButton)};
    if(!Paused)Accumulator+=FMath::Min(.1f,GetWorld()->GetDeltaSeconds())*Hz*(Slow?.5:1.);
    while(Accumulator>=1){
        // Preview only. Replace this cursor with your own simulation and event handling.
        Accumulator-=1;++Tick;
        if(input.dir)Face=input.dir;
        X=Clamp(X+input.dir*2,8,471);
    }
    Screen s(*this,Art,Canvas);s.Sky(Stage,Tick);
    for(int i=0;i<Count;++i){
        Deck d=At(Stage,i,Tick);s.Platform(d,i,!d.hidden||input.flash,Tick);
        if(i>0&&i<4)s.Film(d.x,d.y-16,s.gold);
    }
    s.Cat(X,At(Stage,0,Tick).y-(input.jump?25:0),Face,input.jump?12:0,Tick,input.dir!=0,Tick);
    s.B(0,0,480,26,s.ink);s.Camera(12,9,s.gold);
    s.T(FString::Printf(TEXT("ART PREVIEW   /   ROOF 0%d    /    %s"),Stage+1,Paused?TEXT("PAUSED"):Slow?TEXT("SLOW"):TEXT("NORMAL")),36,10,s.cream);
    s.B(0,224,480,46,s.ink);
    s.T(TEXT("1 2 3   CHANGE ROOF     A D   MOVE     SPACE   POSE     X   LIGHT"),240,233,s.gold,1,true);
    s.T(TEXT("STARTER   /   NO PHYSICS OR SCORING"),240,251,s.ice,1,true);s.Trim();
    if(FParse::Param(FCommandLine::Get(),TEXT("Gallery"))){
        if(++Frames==8)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("starter.png")),false,false);
        if(Frames>11&&!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("NIGHTFILM GALLERY PASS"));
            FPlatformMisc::RequestExitWithStatus(false,0);
        }
    }
}

