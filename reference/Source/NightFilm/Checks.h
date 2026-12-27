#pragma once
#include "Run.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace Roof {
// Time-only replay. It never writes to player state.
inline constexpr int Periods[]={60,58,54};
inline constexpr int Lengths[3][4]={{48,48,48,55},{46,56,42,55},{49,48,54,55}};
inline bool NeedsShot(int r,int j){return j==0||j==2||(r==2&&j==1);}
inline Keys Reel(int r,int t){
    const int j=Clamp(t/Periods[r],0,3),u=t%Periods[r];
    return {u<Lengths[r][j]?1:0,u<19,u==39 && NeedsShot(r,j)};
}
// Change a single input edge, keeping all other input times fixed.
inline bool Timing(){
    FString rows=TEXT("roof,event,jump,offset,clear,film,endStep\n");
    constexpr int expected[3][3]={{160,152,152},{160,150,126},{150,148,147}};
    const TCHAR* names[]={TEXT("jump"),TEXT("release"),TEXT("right"),TEXT("stop"),TEXT("shutter")};
    bool ok=true;
    for(int r=0;r<3;++r){
        int count=0,clear=0,full=0;
        const int period=Periods[r];
        for(int event=0;event<5;++event)for(int jump=0;jump<4;++jump){
            if(event==4&&!NeedsShot(r,jump))continue;
            if(event==3&&(jump==3||Lengths[r][jump]>=period))continue;
            if(event==2&&jump>0&&Lengths[r][jump-1]>=period)continue;
            for(int offset=-5;offset<=5;++offset){
                if(!offset||(offset<0&&jump==0&&(event==0||event==2)))continue;
                Run a(r);
                for(int t=0;t<250&&!a.clear&&!a.falls;++t){
                    Keys k{};
                    for(int h=0;h<4;++h){
                        auto delta=[&](int e){return h==jump&&e==event?offset:0;};
                        int u=t-h*period;
                        k.jump|=u>=delta(0)&&u<19+delta(1);
                        k.dir|=u>=delta(2)&&u<Lengths[r][h]+delta(3);
                        k.flash|=u==39+delta(4)&&NeedsShot(r,h);
                    }
                    a.Step(k);
                }
                ++count;
                clear+=int(a.clear);
                full+=int(a.clear&&a.Total()==3);
                rows+=FString::Printf(TEXT("%d,%s,%d,%d,%d,%d,%d\n"),r+1,names[event],jump+1,offset,int(a.clear),a.Total(),a.elapsed);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("NF timing roof=%d variants=%d clear=%d full=%d"),r+1,count,clear,full);
        ok&=count==expected[r][0]&&clear==expected[r][1]&&full==expected[r][2];
    }
    return ok&&FFileHelper::SaveStringToFile(rows,*(FPaths::ProjectSavedDir()/TEXT("Timing.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
inline bool Checks(){
    bool ok=true;
    auto VerifyCase=[&](const TCHAR* name,bool result){
        ok&=result;
        UE_LOG(LogTemp,Display,TEXT("NF %s %s"),name,result?TEXT("PASS"):TEXT("FAIL"));
    };
    FString trace=TEXT("fire,step,x,feet16,deck,remaining,landed,flashInput,solid1,film,miss\n");
    int wins=0;
    bool sweep=true;
    for(int fire=0;fire<=60;++fire){
        Run a;
        const bool hits=fire>=37&&fire<=48;
        for(int t=1;t<=60;++t){
            a.Step({t<=48?1:0,true,t==fire});
            const bool grounded=hits&&t>=48;
            const int foot=3040+(grounded?0:t*(t-48));
            const int light=fire>0&&t>=fire&&t<fire+12?12+fire-t:0;
            bool justLanded=a.landed==t;
            const bool stepOk=a.x==48+2*FMath::Min(t,48)&&a.y==foot&&a.deck==(grounded?1:-1)
                &&a.Left()==light&&a.Solid(1)==(grounded||light>0)&&justLanded==(hits&&t==48)
                &&a.Total()==int(grounded);
            if(!stepOk&&sweep)UE_LOG(LogTemp,Display,TEXT("NF mismatch fire=%d t=%d foot=%d deck=%d"),fire,t,a.y,a.deck);
            sweep&=stepOk;
            trace+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n"),fire,t,a.x,a.y,a.deck,a.Left(),int(justLanded),int(t==fire),int(a.Solid(1)),a.Total(),a.miss);
        }
        if(a.deck==1)++wins;
    }
    UE_LOG(LogTemp,Display,TEXT("NF sweep cases=61 rows=3660 landed=%d expected=12"),wins);
    VerifyCase(TEXT("exposure-37-48"),sweep&&wins==12);
    VerifyCase(TEXT("trace-csv"),FFileHelper::SaveStringToFile(trace,*(FPaths::ProjectSavedDir()/TEXT("Trace.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    Run held,early,late,none,tap,buffered,repeat;
    for(int t=1;t<=49;++t){
        held.Step({1,true,t>=36});
        early.Step({1,true,t==30||t==44});
        late.Step({1,true,t==49});
        none.Step({1,true,false});
        tap.Step({1,t==1,false});
        buffered.Step({1,t<=19||t>=46,t>=40});
        repeat.Step({1,true,t>=40});
    }
    VerifyCase(TEXT("single-shot"),held.deck==-1&&held.shotAt==36&&held.miss==2&&early.shotAt==30&&early.deck==-1);
    VerifyCase(TEXT("miss-reasons"),none.miss==1&&late.miss==3&&late.deck==-1&&late.Left()==12);
    VerifyCase(TEXT("tap-height"),tap.shortJump&&tap.deck<0&&tap.y>none.y&&!none.shortJump);
    VerifyCase(TEXT("buffer"),buffered.landed==48&&buffered.air==1&&buffered.ready&&buffered.Left()==0&&buffered.cue==Cue::Jump);
    for(int t=0;t<19;++t)repeat.Step({0,true,true});
    VerifyCase(TEXT("rest-on-dark"),repeat.deck==1&&repeat.Solid(1)&&!repeat.Left()&&repeat.Total()==1);
    repeat.Step({0,false,true});repeat.Step({0,true,true});
    VerifyCase(TEXT("release-required"),repeat.ready&&repeat.shotAt==-1);
    Run walk;
    for(int t=0;t<25;++t)walk.Step({1,false,false});
    VerifyCase(TEXT("walk-off"),walk.deck<0&&walk.miss==5);
    Run grace=walk;grace.Step({1,true,false});
    for(int t=1;t<=5;++t)walk.Step({1,t==5,true});
    VerifyCase(TEXT("ledge-grace"),grace.ready&&grace.vy<0&&walk.shotAt==-1&&walk.vy>0);
    for(int t=0;t<100&&none.falls==0;++t)none.Step({});
    VerifyCase(TEXT("fall-reset"),none.falls==1&&none.deck==0&&none.x==StartX&&none.y==3040&&none.tick==0&&none.miss==1);
    for(int t=0;t<100&&repeat.falls==0;++t)repeat.Step({1,false,false});
    VerifyCase(TEXT("keep-film"),repeat.Total()==1&&repeat.falls==1&&repeat.deck==0);
    Run below;below.deck=-1;below.y=3050;below.vy=-22;below.Step({});
    VerifyCase(TEXT("one-way"),below.deck==-1&&below.y<3040);
    // Controlled collision fixtures, separate from the input-only routes.
    Run rising(1);rising.tick=2;rising.deck=-1;rising.x=240;rising.y=186*16-8;rising.vy=0;rising.Step({});
    Run sinking(1);sinking.tick=42;sinking.deck=-1;sinking.x=240;sinking.y=168*16;sinking.vy=8;sinking.Step({});
    VerifyCase(TEXT("relative-y"),rising.deck==2&&rising.y==185*16&&sinking.deck==-1);
    Run carry(1);carry.deck=1;carry.x=At(1,1,0).x+4;
    bool follows=true;
    for(int t=1;t<=301;++t){
        carry.Step({});follows&=carry.deck==1&&carry.x==At(1,1,t).x+4;
    }
    VerifyCase(TEXT("carry-reversal"),follows);
    constexpr int landing[3][4]={{48,104,168,224},{44,112,157,226},{44,100,154,205}};
    const int end[]={227,226,205};
    Run a;
    for(int r=0;r<3;++r){
        int n=0;bool path=true;
        if(r)a.Next();
        for(int t=0;t<250&&!a.clear;++t){
            a.Step(Reel(r,t));
            if(a.landed==a.tick){
                path&=n<4&&t+1==landing[r][n]&&a.deck==n+1&&a.y==At(r,a.deck,a.tick).y*16;
                ++n;
                UE_LOG(LogTemp,Display,TEXT("NF roof=%d land=%d tick=%d x=%d foot16=%d film=%d"),r+1,a.deck,t+1,a.x,a.y,a.Total());
            }
        }
        VerifyCase(*FString::Printf(TEXT("route-%d"),r+1),path&&n==4&&a.route==r&&a.clear&&a.tick==end[r]&&a.falls==0&&a.Total()==3*(r+1));
    }
    a.Step({-1,true,true});
    VerifyCase(TEXT("final"),a.clear&&a.elapsed==658&&a.Total()==9&&a.falls==0);
    a.Next();
    VerifyCase(TEXT("new-roll"),!a.clear&&a.elapsed==0&&a.Total()==0&&a.route==0);
    VerifyCase(TEXT("timing-470"),Timing());
    if(FParse::Param(FCommandLine::Get(),TEXT("NegativeControl")))VerifyCase(TEXT("intentional-negative"),false);
    return ok;
}
}

