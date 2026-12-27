#include "NightFilmMode.h"
#include "Modules/ModuleManager.h"
#include "NightHUD.h"
#include "Checks.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, NightFilm, "NightFilm");
ANightFilmMode::ANightFilmMode(){
    HUDClass=ANightHUD::StaticClass();
    DefaultPawnClass=nullptr;
}
void ANightFilmMode::StartPlay(){
    Super::StartPlay();
    if(FParse::Param(FCommandLine::Get(),TEXT("FilmTest"))){
        bool ok=Roof::Checks();
        UE_LOG(LogTemp,Display,TEXT("NIGHTFILM TEST %s"),ok?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,ok?0:2);
    }
}
