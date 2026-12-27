#pragma once
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "GameFramework/HUD.h"
#include "Route.h"

namespace Roof {
using Pictures=TArray<TObjectPtr<UTexture2D>>;
inline bool LoadArt(Pictures& assets){
    if(!assets.Num()){
        for(const TCHAR* name:{TEXT("Sky0"),TEXT("Sky1"),TEXT("Sky2"),TEXT("House"),TEXT("Cat"),TEXT("Letters")}){
            auto path=FPaths::ProjectContentDir()/TEXT("Art")/(FString(name)+TEXT(".png"));
            auto* t=FImageUtils::ImportFileAsTexture2D(path);
            if(t){t->Filter=TF_Nearest;t->UpdateResource();}
            else UE_LOG(LogTemp,Error,TEXT("Missing art: %s"),name);
            assets.Add(t);
        }
    }
    for(auto& t:assets)if(!t)return false;
    return true;
}
struct Screen {
    AHUD& hud; Pictures& art;
    float scale,ox,oy;
    const int ink=0x111329,cream=0xffefcc,ice=0x76f4e2,red=0xff906f,gold=0xffcd70,dim=0xb2adcf;
    Screen(AHUD& h,Pictures& a,UCanvas* c):hud(h),art(a){
        scale=FMath::Min(c->SizeX/480.f,c->SizeY/270.f);
        ox=(c->SizeX-480*scale)/2;oy=(c->SizeY-270*scale)/2;
    }
    static FLinearColor Color(int p,float alpha=1){
        auto c=FLinearColor::FromSRGBColor(FColor((p>>16)&255,(p>>8)&255,p&255));
        c.A=alpha;return c;
    }
    void B(float x,float y,float w,float h,int p,float alpha=1){
        hud.DrawRect(Color(p,alpha),ox+x*scale,oy+y*scale,w*scale,h*scale);
    }
    void Pic(int i,float x,float y,float w,float h,float u=0,float v=0,float du=1,float dv=1,int p=0xffffff,float alpha=1){
        hud.DrawTexture(art[i],ox+x*scale,oy+y*scale,w*scale,h*scale,u,v,du,dv,Color(p,alpha));
    }
    void T(const FString& text,float x,float y,int p,float size=1,bool center=false){
        if(center)x-=.5f*(text.Len()*6-1)*size;
        for(TCHAR ch:text){
            int i=int(ch);
            if(i>32 && i<128)Pic(5,x,y,5*size,7*size,((i%16)*8+1)/128.f,((i/16)*10+1)/80.f,5/128.f,7/80.f,p);
            x+=6*size;
        }
    }
    void Star(int x,int y,int c,int r){
        B(x-r,y,2*r+1,1,c);B(x,y-r,1,r*2+1,c);
    }
    void Camera(int x,int y,int col){
        B(x+2,y-2,5,3,col);B(x,y,15,10,col);B(x+4,y+2,7,6,ink);B(x+5,y+3,5,4,col);
        B(x+6,y+4,3,2,ink);B(x+12,y+1,2,2,cream);
    }
    void Film(int x,int y,int c){
        B(x-5,y-4,11,9,ink);B(x-4,y-4,9,9,c);B(x-3,y-2,7,5,ink);
        for(int j=-3;j<=3;j+=3){B(x+j,y-4,1,1,ink);B(x+j,y+4,1,1,ink);}
        B(x-1,y-1,3,3,c);
    }
    void Sky(int r,int clock){
        Pic(r,0,0,480,270);
        for(int j=0;j<27;++j){
            int x=(j*133+clock/(4+j%5))%480;
            int y=32+(j*67)%104+int(3*FMath::Sin(.035f*clock+j));
            if((clock+j*16)%113<7)Star(x,y,cream,1);
            else B(x,y,1,1,cream,.52f);
        }
        int x=490-(clock/3)%540;
        B(x,53,7,1,cream);B(x+4,51,2,2,cream);B(x+1,54,1,1,red);
        B(x+9,53,22,1,cream,.24f);
    }
    void Platform(const Deck& d,int i,bool solid,int clock){
        int l=d.x-d.half,w=2*d.half,y=d.y;
        if(!d.hidden){
            Pic(3,l,y,w,120,0,0,w/100.f,1);
            B(l-2,y,w+4,2,gold);B(l,y+7,2,100,0x10122d);
            if(i==0){
                B(21,y-24,2,24,ink);B(17,y-24,10,2,ink);
                B(18,y-22,8,8,ink);B(19,y-21,6,5,gold);
                for(int j=0;j<5;++j)B(4+j*4,y-5-j%3,3,6,0x36606a);
            }
            if(i==4){
                B(423,y-39,34,39,ink);B(421,y-41,38,3,0x6b405a);
                B(420,y-42,40,1,gold);B(428,y-33,20,33,0x8b4d5e);
                B(430,y-31,16,31,gold);B(431,y-31,12,31,cream);
                B(433,y-29,8,26,0xffcf7d);B(440,y-17,2,2,ink);
                B(428,y-54,21,10,ink);T(TEXT("LAB"),430,y-53,red);
                B(427,y-2,24,2,gold);
            }
        }else{
            B(l,y,w,7,ink,.82f);
            for(int a=0;a<w;a+=7)B(l+a,y,FMath::Min(4,w-a),2,ice,solid?1:.85f);
            if(solid){
                B(l,y,w,2,cream);B(l,y+2,w,4,ice);B(l+2,y+6,w-4,2,0x358ea2);
                for(int j=0;j<w;j+=5)B(l+j,y+8,2,3+(clock+j)%6,ice,.38f);
            }
            for(int a:{l,l+w-2}){B(a,y-2,2,10,ice);B(a-1,y+2,4,2,ice);}
        }
        if(d.dx||d.dy){
            for(int k=-1;k<=1;k+=2)for(int j=0;j<3;++j){
                int u=k*((d.dx?10:6)-j),v=j;
                B(d.x+(d.dx?u:v),y+11+(d.dx?v:u),2,1,cream);
                B(d.x+(d.dx?u:-v),y+11+(d.dx?-v:u),2,1,cream);
            }
        }
    }
    void Cat(int x,int y,int face,int air,int phase,bool run,int clock){
        int step=run?(phase/5)%4:0;
        int base=y-24-(step%2 && !air?1:0);
        auto P=[&](int u,int v,int w,int h,int c){B(face==1?x+u:x-u-w,base+v,w,h,c);};
        for(int j=0;j<12;++j){
            int h=16-int(7*FMath::Sin(j*.23f+clock*.06f)*j/12)-j/3;
            P(-10-j,h,4,4,0x101123);
            if(j==11)P(-10-j,h,2,2,0x544671);
        }
        for(int i:{-1,1}){
            int dx=air?(air<23?3:1):run?(step-1)*2:0;
            P(-3+i*(5+dx),19,4,air?4:5,0x101123);
            P(-2+i*(5+dx),air?22:23,4,1,0x101123);
        }
        Pic(4,x-16,base,32,26,face==1?0:1,0,float(face),1);
        for(int a:{2,8}){
            int h=clock%189<6?1:3;P(a,12,3,h,gold);
            if(h==3)P(a+1,12,1,2,ink);
        }
        P(6,15,1,1,red);P(-10,17,9,2,0xfe6d54);
        P(-14,16+(clock/10)%2,5,2,0xfe6d54);P(-2,18,6,5,0x604267);P(0,19,3,3,ice);
    }
    void Trim(){
        if(ox>.1f){B(-ox/scale,0,ox/scale,270,ink);B(480,0,ox/scale,270,ink);}
        if(oy>.1f){B(0,-oy/scale,480,oy/scale,ink);B(0,270,480,oy/scale,ink);}
    }
};
}

