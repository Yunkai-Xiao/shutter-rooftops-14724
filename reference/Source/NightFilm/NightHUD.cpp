#include "NightHUD.h"
#include "PixelStage.h"
#include "Checks.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"

namespace Roof {
static void Play(UWorld* world,Cue id){
    if(id==Cue::Quiet||!world->GetAudioDevice().IsValid())return;
    auto* wave=NewObject<USoundWaveProcedural>();
    wave->SetSampleRate(24000);wave->NumChannels=1;
    const int n=id==Cue::Finish?9000:id==Cue::Fall?6400:3600;
    TArray<int16> data;data.SetNumUninitialized(n);
    FRandomStream noise(197);
    for(int i=0;i<n;++i){
        float u=float(i)/n,t=i/24000.f;
        float amp=(1-u)*(1-u)*FMath::Min(1.f,u*50);
        float f=id==Cue::Jump?320+420*u:id==Cue::Fall?380-180*u:id==Cue::Land?110-35*u:id==Cue::Film?980+100*u:520+300*u;
        float a=FMath::Sin(6.2831853f*t*f);
        if(id==Cue::Snap)a=noise.FRandRange(-1,1)*((u<.08f||(u>.28f&&u<.42f))?1:.04f);
        data[i]=int16(6500*amp*a);
    }
    wave->QueueAudio(reinterpret_cast<uint8*>(data.GetData()),n*2);
    if(auto* c=UGameplayStatics::SpawnSound2D(world,wave))c->FadeOut(n/24000.f+.02f,0);
}
static const TCHAR* Guidance(const Run& g,bool started,bool paused,bool demo,bool slow){
    if(!started)return TEXT("REACH THE GOLD DOOR. C FOR HALF SPEED.");
    if(paused)return TEXT("P TO RESUME. M FOR SOUND. ESC TO QUIT.");
    if(g.clear)return g.route==2?TEXT("THE ROLL IS SAFE. ENTER TO PLAY AGAIN."):TEXT("FRAME SAVED. ENTER TO CONTINUE.");
    if(demo)return TEXT("REPLAY     R  TAKE CONTROL");
    const TCHAR* fail[]={TEXT(""),TEXT("NO FLASH. PRESS X JUST BEFORE TOUCHDOWN."),
        TEXT("TOO EARLY. WAIT UNTIL YOUR PAWS ARE LOWER."),
        TEXT("TOO LATE. FLASH BEFORE YOUR PAWS CROSS."),
        TEXT("MISSED THE ROOF. HOLD SPACE AND STEER TOWARD THE FILM."),
        TEXT("WALKED OFF. RELEASE D WHEN YOU LAND. JUMP FROM THE MIDDLE.")};
    if(g.miss)return fail[g.miss];
    if(g.deck==4)return TEXT("WALK RIGHT TO THE GOLD DOOR.");
    if(g.deck>0){
        if(g.last.jump||g.tick-g.landed<12)return TEXT("LANDED! RELEASE D AND SPACE. THE ROOF WILL HOLD.");
        if(g.last.flash)return TEXT("RELEASE THE SHUTTER BEFORE THE NEXT JUMP.");
        const int dx=g.x-At(g.route,g.deck,g.tick).x;
        if(dx>12)return TEXT("TAP A TO MOVE BACK TO THE MIDDLE.");
        if(dx< -12)return TEXT("TAP D TO REACH THE MIDDLE.");
        if(g.route==1)return TEXT("RIDE THE ROOF. WATCH THE GOLD ARROW BEFORE YOU JUMP.");
        return Routes[g.route][g.deck+1].hidden?TEXT("NEXT DASHED ROOF. JUMP AGAIN AND FLASH ONCE."):
            TEXT("SOLID ROOF AHEAD. JUMP RIGHT WITHOUT A FLASH.");
    }
    if(g.deck==0)return g.route==1?TEXT("GOLD ARROWS SHOW WHERE THE ROOFS ARE MOVING."):
        g.route==2?TEXT("THREE DASHED ROOFS. ONE FRESH FLASH PER JUMP."):
        TEXT("JUMP WITH SPACE + D. RELEASE BOTH WHEN YOU LAND.");
    if(g.Left())return TEXT("AIM FOR THE MIDDLE. RELEASE D AND SPACE ON LANDING.");
    if(g.ready&&g.last.flash)return TEXT("RELEASE THE SHUTTER. TAP AGAIN ON DESCENT.");
    if(g.ready&&(g.route==0||slow))return TEXT("DASHED ROOF? TAP X WHEN YOU SEE X NOW.");
    return TEXT("FLASH LOW OVER DASHES. RELEASE D ON LANDING.");
}
// A gold arrow follows the actual direction, including after turnarounds.
static void Motion(Screen& s,const Deck& d,const Deck& next){
    if(!d.dx&&!d.dy)return;
    const int x=d.x,y=d.y+16;
    int dx=(next.x>d.x)-(next.x<d.x),dy=(next.y>d.y)-(next.y<d.y);
    s.B(x-8,y-8,17,17,s.ink,.94f);
    if(!dx&&!dy){s.Star(x,y,s.gold,2);return;}
    for(int j=-5;j<=5;++j)s.B(x+dx*j,y+dy*j,2,2,s.gold);
    for(int j=1;j<=4;++j)for(int k:{-1,1})
        s.B(x+dx*(5-j)+dy*j*k,y+dy*(5-j)+dx*j*k,2,2,s.gold);
}
static void Paint(Screen& s,const Run& g,int time,bool started,bool slow,bool paused,bool demo,bool sound){
    s.Sky(g.route,time);
    for(int i=0;i<Count;++i){
        Deck b=At(g.route,i,g.tick);
        s.Platform(b,i,g.Solid(i),time);
        Motion(s,b,At(g.route,i,g.tick+4));
        if(i>=1&&i<=3&&!(g.taken&(1<<(g.route*3+i-1)))){
            int y=b.y-16+int(2*FMath::Sin(time*.07f+i));s.Film(b.x,y,s.gold);
            if((time/15+i)%4==0)s.Star(b.x+8,y-4,s.cream,2);
        }
    }
    int y=g.y/16;
    if(g.tick-g.landed<12){
        int t=g.tick-g.landed;
        for(int k:{-1,1})for(int j=0;j<3;++j)
            s.B(g.x+k*(t+j*4),y-2-(t*(11-t)/5+j),2,2,s.ice);
    }
    s.Cat(g.x,y,g.face,g.deck<0?g.air:0,g.stride,g.last.dir!=0,time);
    if(g.ready && g.vy>0 && g.deck<0 && (slow||g.route==0)){
        Run test=g;bool good=false;
        for(int j=0;j<Window && test.deck<0;++j){
            test.Step({g.last.dir,g.last.jump,j==0});
            if(test.deck>=0 && Routes[g.route][test.deck].hidden)good=true;
        }
        if(good){
            s.B(g.x-18,y-40,37,12,s.ink);s.T(TEXT("X NOW"),g.x,y-38,s.ice,1,true);
        }
    }
    if(g.Left()>9)s.B(0,0,480,270,s.cream,(g.Left()-9)*.075f);
    const TCHAR* titles[]={TEXT("FIRST LIGHT"),TEXT("NIGHT SHIFT"),TEXT("LAST EXPOSURE")};
    s.B(0,0,480,26,s.ink,.88f);
    s.Camera(12,9,s.gold);
    s.T(FString::Printf(TEXT("0%d / 03"),g.route+1),34,10,s.gold);
    s.T(titles[g.route],88,10,s.cream);
    s.Film(337,13,s.gold);
    s.T(FString::Printf(TEXT("%d/9"),g.Total()),348,10,s.cream);
    s.T(FString::Printf(TEXT("FALLS %02d"),g.falls),384,10,s.dim);
    s.T(sound?TEXT("SFX"):TEXT("OFF"),450,10,sound?s.ice:s.dim);
    if(!started){
        s.T(TEXT("SHUTTER"),46,48,s.ink,3.7f);s.T(TEXT("SHUTTER"),45,46,s.cream,3.7f);
        s.T(TEXT("ROOFTOPS"),46,81,s.ink,3.7f);s.T(TEXT("ROOFTOPS"),45,79,s.gold,3.7f);
        s.B(45,114,151,14,s.ink,.92f);
        s.T(TEXT("PRESS SPACE TO START  >"),52,118,time%80<57?s.cream:s.ice);
    } else if(g.clear||paused){
        s.B(91,43,298,94,s.ink,.96f);s.B(91,43,298,2,s.gold);
        const bool final=g.route==2&&g.clear;
        s.T(paused?TEXT("PAUSED"):final?TEXT("ROLL COMPLETE"):TEXT("FRAME SAVED"),240,57,s.gold,2,true);
        s.T(paused?TEXT("P  RESUME     R  RETRY"):FString::Printf(TEXT("%d / 9 FILM     %d FALLS     %.1f S"),g.Total(),g.falls,g.elapsed/60.f),240,85,s.cream,1,true);
        s.T(paused?TEXT("C  PRACTICE    M  SOUND"):final?TEXT("ENTER  NEW ROLL"):TEXT("ENTER  NEXT ROOF"),240,111,s.ice,1,true);
    }else{
        s.B(12,35,109,24,s.ink,.87f);
        s.T(g.miss&&g.deck<0?TEXT("MISSED"):g.Left()?TEXT("EXPOSED"):g.last.flash?TEXT("RELEASE X"):g.ready||g.deck>=0?TEXT("SHUTTER READY"):TEXT("SHOT USED"),18,39,g.Left()?s.ice:s.cream);
        for(int j=0;j<12;++j)s.B(18+j*8,50,6,4,j<g.Left()?s.ice:0x525579);
        if(slow||demo){
            s.B(390,35,78,15,s.ink,.93f);
            s.T(demo?TEXT("REPLAY"):TEXT("HALF SPEED"),429,39,s.gold,1,true);
        }
    }
    s.B(0,224,480,46,s.ink);
    s.B(0,224,480,1,0x4b4964);
    s.T(Guidance(g,started,paused,demo,slow),240,232,g.miss?s.red:s.cream,1,true);
    s.T(TEXT("A D  MOVE    SPACE  JUMP    X  FLASH    C  SLOW    R  RETRY    P  PAUSE"),240,251,s.ice,1,true);
    s.Trim();
}
}
void ANightHUD::DrawHUD(){
    using namespace Roof;
    if(!Canvas||!Canvas->SizeX||!Canvas->SizeY||!LoadArt(Art))return;
    auto* pc=GetOwningPlayerController();if(!pc)return;
    if(++Frames==1){
        FParse::Value(FCommandLine::Get(),TEXT("ShotTick="),Replay);
        FParse::Value(FCommandLine::Get(),TEXT("Stage="),Scene);
        Scene=Clamp(Scene,0,2);Game=Run(Scene);
        Started=Replay>=0;Demo=FParse::Param(FCommandLine::Get(),TEXT("FilmDemo"));
        if(Demo)Started=true;
        Driving=FParse::Param(FCommandLine::Get(),TEXT("InputTest"));
        Gallery=FParse::Param(FCommandLine::Get(),TEXT("Gallery"));
        if(Gallery)Replay=0;
        if(Replay>=0){
            for(int i=0;i<Replay&&!Game.clear;++i){
                Keys k=Reel(Scene,i);
                if(FParse::Param(FCommandLine::Get(),TEXT("Miss")))k.flash=false;
                Game.Step(k);
            }
            if(Replay==0)Started=false;
        }
    }
    static const TCHAR* names[]={TEXT("title"),TEXT("hint"),TEXT("flash"),TEXT("land"),TEXT("miss"),TEXT("drift"),TEXT("relay"),TEXT("finish"),TEXT("pause"),TEXT("last"),TEXT("early"),TEXT("slow"),TEXT("ride"),TEXT("walkoff"),TEXT("late")};
    if(Gallery){
        constexpr int ticks[]={0,38,44,48,56,103,150,205,36,48,49,28,53,70,55};
        Replay=ticks[Panel];Scene=(Panel==5||Panel==12)?1:Panel==6||Panel==7?2:0;
        Started=Replay>0;Paused=Panel==8;Slow=Paused||Panel==11;
        Game=Run();
        for(int r=0;r<=Scene;++r){
            if(r)Game.Next();
            for(int i=0;i<(r==Scene?Replay:250)&&!Game.clear;++i){
                Keys k=Reel(r,i);if(Panel==4)k.flash=false;
                if(Panel==13)k={1,i<19,i==39};
                if(Panel==14)k.flash=i==48;
                if(Panel==9||Panel==10)k.flash=i==(Panel==9?36:35);
                Game.Step(k);
            }
        }
    }
    auto Press=[&](FKey key){return pc->WasInputKeyJustPressed(key);};
    auto Down=[&](FKey key){return pc->IsInputKeyDown(key);};
    if(Replay<0&&!AudioWait){
        if(Press(EKeys::Escape))FPlatformMisc::RequestExit(false);
        if(Press(EKeys::M))Sound=!Sound;
        if(Press(EKeys::C))Slow=!Slow;
        if(!Paused)Life+=GetWorld()->GetDeltaSeconds();
        if(Press(EKeys::R)){Game.Restart(false);Started=true;Demo=false;Paused=false;Hold=0;Bank=0;PendingJump=PendingSnap=false;}
        if(Press(EKeys::P)&&Started&&!Game.clear)Paused=!Paused;
        if(!Started){
            if(Press(EKeys::SpaceBar)||Press(EKeys::Enter)){Started=true;Game.last.jump=Down(EKeys::SpaceBar);}
        }else if(Game.clear){
            if(Press(EKeys::Enter)||(Demo&&++Hold>90)){Game.Next();DemoTick=Hold=0;Bank=0;}
        }else if(!Paused){
            Bank+=(Driving?1.:FMath::Min(.10f,GetWorld()->GetDeltaSeconds())*Hz)*(Slow?.5:1.);
            PendingJump|=Press(EKeys::SpaceBar);PendingSnap|=Press(EKeys::X)||Press(EKeys::LeftMouseButton);
            while(Bank>=1&&!Game.clear){
                int dir=int(Down(EKeys::D)||Down(EKeys::Right))-int(Down(EKeys::A)||Down(EKeys::Left));
                Keys k{dir,PendingJump||Down(EKeys::SpaceBar),PendingSnap||Down(EKeys::X)||Down(EKeys::LeftMouseButton)};
                PendingJump=PendingSnap=false;
                Game.Step(Demo?Reel(Game.route,DemoTick++):k);Bank-=1;
                if(Sound)Play(GetWorld(),Game.cue);
            }
        }
    }
    Screen screen(*this,Art,Canvas);
    Paint(screen,Game,Replay>=0?Replay+30:int(Life*60),Started,Slow,Paused,Demo,Sound);
    if(Driving){
        const bool record=FParse::Param(FCommandLine::Get(),TEXT("FilmFrames"));
        const bool audio=FParse::Param(FCommandLine::Get(),TEXT("AudioProof"));
        if(record){
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Frames")/FString::Printf(TEXT("%04d.png"),Frames)),false,false);
            if(Game.clear)UE_LOG(LogTemp,Display,TEXT("NF clear-frame=%d"),Frames);
        }
        if(audio&&Frames==8)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,18.f);
        // Submit events after drawing, for the controller's next input pass.
        auto send=[&](FKey key,bool down){
            pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),key,
                down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto issue=[&](Keys next,bool enter=false){
            if(next.dir!=Sent.dir)send(EKeys::D,next.dir>0);
            if(next.jump!=Sent.jump)send(EKeys::SpaceBar,next.jump);
            if(next.flash!=Sent.flash)send(Game.route==1?EKeys::LeftMouseButton:EKeys::X,next.flash);
            if(enter!=EnterDown)send(EKeys::Enter,enter);
            Sent=next;EnterDown=enter;
        };
        if(Frames==3||Frames==6)send(EKeys::M,true);
        if(Frames==4||Frames==7){
            InputOk&=Sound==(Frames==7);send(EKeys::M,false);
            UE_LOG(LogTemp,Display,TEXT("NF input sound=%d frame=%d"),Sound,Frames);
        }
        if(audio){
            // The deliberately missed jump is muted. Restore sound before the retry.
            if(Frames==18||Frames==86)send(EKeys::M,true);
            if(Frames==19||Frames==87){
                send(EKeys::M,false);
                InputOk&=Sound==(Frames==87);
                UE_LOG(LogTemp,Display,TEXT("NF audio enabled=%d frame=%d"),Sound,Frames);
            }
        }
        if(Frames==10)issue({},true);
        if(Frames==11){issue({});send(EKeys::P,true);}
        if(Frames==12){InputOk&=Started&&Paused;send(EKeys::P,false);}
        if(Frames==14){InputOk&=Game.tick==0;send(EKeys::P,true);send(EKeys::C,true);}
        if(Frames==15){send(EKeys::P,false);send(EKeys::C,false);}
        if(Frames==18){
            InputOk&=Slow&&!Paused&&Game.tick==2;
            UE_LOG(LogTemp,Display,TEXT("NF input start=%d pause-slow=%d tick=%d"),Started,InputOk,Game.tick);
            send(EKeys::C,true);send(EKeys::R,true);
        }
        if(Frames==19){send(EKeys::C,false);send(EKeys::R,false);issue({1,true,false});}
        if(Frames>=20&&Frames<98)issue({Frames<67?1:0,Frames<39,false});
        if(Frames==98){
            InputOk&=Game.falls==1&&Game.miss==1&&!Slow;
            UE_LOG(LogTemp,Display,TEXT("NF input first-miss falls=%d reason=%d"),Game.falls,Game.miss);
            send(EKeys::R,true);issue(Reel(0,0));
        }
        if(Frames==99)send(EKeys::R,false);
        if(Frames>=99){
            if((Game.clear&&Game.route==2)||Frames>850){
                const bool passed=InputOk&&Game.clear&&Game.route==2&&Game.Total()==9&&Game.falls==1;
                UE_LOG(LogTemp,Display,TEXT("NF input roof=%d film=%d falls=%d frame=%d"),Game.route+1,Game.Total(),Game.falls,Frames);
                UE_LOG(LogTemp,Display,TEXT("NIGHTFILM INPUT %s"),passed?TEXT("PASS"):TEXT("FAIL"));
                Driving=false;
                if(audio){
                    AudioWait=150;
                }else FPlatformMisc::RequestExitWithStatus(false,passed?0:2);
            }else if(Game.clear)issue({},true);
            else issue(Reel(Game.route,Game.tick));
        }
    }

    if(AudioWait==120){
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("NightFilm"),TEXT(""));
    }
    if(AudioWait>0&&--AudioWait==0)FPlatformMisc::RequestExit(false);
    if(Replay>=0&&Frames==8){
        FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/((Gallery?FString(names[Panel]):FString(TEXT("Frame")))+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(file,false,false);
        UE_LOG(LogTemp,Display,TEXT("NF FRAME stage=%d tick=%d foot=%d deck=%d film=%d clear=%d"),Scene,Game.tick,Game.y,Game.deck,Game.Total(),Game.clear);
    }
    if(Replay>=0&&Frames>11&&!FScreenshotRequest::IsScreenshotRequested()){
        if(Gallery&&Panel+1<UE_ARRAY_COUNT(names)){++Panel;Frames=1;}
        else {
            if(Gallery)UE_LOG(LogTemp,Display,TEXT("NIGHTFILM GALLERY PASS"));
            FPlatformMisc::RequestExitWithStatus(false,0);
        }
    }
}



