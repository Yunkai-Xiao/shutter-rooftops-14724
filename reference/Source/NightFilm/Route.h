#pragma once
namespace Roof {
constexpr int Hz=60, Window=12, Count=5, StartX=48;
struct Deck { int x,y,half,dx,dy,period,phase; bool hidden; };
inline constexpr Deck Routes[3][Count]={
 {{48,190,48},{144,190,31,0,0,0,0,true},{240,177,32},{336,177,28,0,0,0,0,true},{442,164,44}},
 {{48,186,48},{144,174,26,22,0,150,14,true},{240,182,27,0,15,120,20},{336,169,23,18,0,124,62,true},{442,180,44}},
 {{48,193,48},{144,181,22,0,0,0,0,true},{240,173,21,16,0,140,0,true},{336,166,20,0,10,100,25,true},{442,156,44}}
};
inline Deck At(int route,int id,int tick){
    Deck d=Routes[route][id];
    if(d.period){
        const int t=(tick+d.phase)%d.period;
        const int phase=d.period-4*(t<d.period/2?t:d.period-t);
        d.x+=d.dx*phase/d.period;
        d.y+=d.dy*phase/d.period;
    }
    return d;
}
struct Keys { int dir=0; bool jump=false, flash=false; };
inline int Clamp(int a,int lo,int hi){return a<lo?lo:(a>hi?hi:a);}
}
