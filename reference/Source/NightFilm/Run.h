#pragma once
#include "Route.h"
namespace Roof {
enum class Cue { Quiet, Jump, Snap, Land, Film, Fall, Finish };
struct Run {
    int route=0, tick=0, x=StartX, y=0, vy=0, deck=0, face=1, stride=0;
    int air=0, buffer=0, grace=0, expiry=-1, landed=-100, taken=0, falls=0;
    int miss=0, feedback=0, elapsed=0, shotAt=-1;
    bool ready=false, shortJump=false, clear=false;
    Keys last{};
    Cue cue=Cue::Quiet;
    explicit Run(int r=0):route(r),y(At(r,0,0).y*16){}
    int Left() const {return Clamp(expiry-tick,0,Window);}
    bool Solid(int i) const {return !Routes[route][i].hidden || i==deck || Left()>0;}
    int Total() const {int n=0;for(int i=0;i<9;++i)n+=(taken>>i)&1;return n;}
    void Next(){
        if(!clear)return;
        Run n((route+1)%3);
        if(route<2){n.taken=taken;n.elapsed=elapsed;n.falls=falls;}
        *this=n;
    }
    void Restart(bool fell){
        Run n(route);n.taken=taken;n.elapsed=elapsed;n.falls=falls+(fell?1:0);
        n.last=last;
        if(fell){n.miss=miss?miss:4;n.feedback=126;n.cue=Cue::Fall;}
        *this=n;
    }
    void Step(Keys key){
        cue=Cue::Quiet;
        if(clear)return;
        const bool up=key.jump&&!last.jump, flash=key.flash&&!last.flash;
        last=key;
        ++elapsed;++tick;
        if(feedback>0 && --feedback==0)miss=0;
        if(up)buffer=7;
        else if(buffer>0)--buffer;
        if(deck>=0){
            Deck d=At(route,deck,tick);
            x+=d.x-At(route,deck,tick-1).x;
            y=d.y*16;
            grace=5;
        }else if(grace>0)--grace;
        if(buffer && (deck>=0||grace>0)){
            deck=-1;grace=buffer=0;air=0;vy=-47;
            ready=true;expiry=-1;shotAt=-1;shortJump=false;
            cue=Cue::Jump;feedback=miss=0;
        }
        if(key.dir){face=key.dir;++stride;}
        x=Clamp(x+2*key.dir,8,471);
        if(deck>=0){
            const Deck d=At(route,deck,tick);
            if(x<d.x-d.half || x>d.x+d.half){deck=-1;vy=1;air=0;ready=false;expiry=-1;miss=5;feedback=100;}
        }
        if(deck<0){
            ++air;
            if(!key.jump && vy<-24){vy=-24;shortJump=true;}
            if(flash && ready){if(miss==1)miss=3;ready=false;expiry=tick+Window;shotAt=air;cue=Cue::Snap;}
            const int prev=y;
            y+=vy;vy+=2;
            // Compare both feet and roof in the previous and current step. No catch from below.
            for(int i=0;i<Count;++i){
                const Deck b=At(route,i,tick),a=At(route,i,tick-1);
                if(x<b.x-b.half || x>b.x+b.half)continue;
                if(prev>=a.y*16 || y<b.y*16 || (y-prev)<=(b.y-a.y)*16)continue;
                if(!Solid(i)){
                    miss=shotAt<0?1:2;feedback=100;continue;
                }
                deck=i;y=b.y*16;vy=0;ready=false;landed=tick;
                cue=Cue::Land;miss=feedback=0;
                break;
            }
        }
        if(deck>=1 && deck<=3){
            const int mask=1<<(route*3+deck-1);
            const int dx=x-At(route,deck,tick).x;
            if(!(taken&mask) && dx>=-12 && dx<=12){
                taken|=mask;cue=Cue::Film;
            }
        }
        if(deck==4 && x>=429){clear=true;cue=Cue::Finish;}
        if(y>270*16){Restart(true);}
    }
};
}


