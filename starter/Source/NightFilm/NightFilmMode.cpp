#include "NightFilmMode.h"
#include "Modules/ModuleManager.h"
#include "NightHUD.h"
#include "PixelStage.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, NightFilm, "NightFilm");
ANightFilmMode::ANightFilmMode(){
    HUDClass=ANightHUD::StaticClass();
    DefaultPawnClass=nullptr;
}
void ANightFilmMode::StartPlay(){
    Super::StartPlay();
    if(FParse::Param(FCommandLine::Get(),TEXT("FilmTest"))){
        bool ok=Roof::Count==5 && Roof::Hz==60 && Roof::Window==12;
        for(const TCHAR* asset:{TEXT("Sky0"),TEXT("Sky1"),TEXT("Sky2"),TEXT("House"),TEXT("Cat"),TEXT("Letters")})
            ok&=FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Art")/(FString(asset)+TEXT(".png")));
        UE_LOG(LogTemp,Display,TEXT("NIGHTFILM STARTER %s"),ok?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,ok?0:2);
    }
}
