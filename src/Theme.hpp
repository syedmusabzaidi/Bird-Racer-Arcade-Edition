// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#pragma once
#include <raylib.h>
#include <rlgl.h>
#include <cmath>
#include <string>
#include <algorithm>

namespace neon {
inline constexpr Color night{11,14,36,255}, surface{30,39,78,255}, frost{232,240,255,255};
inline constexpr Color cyan{42,224,255,255}, gold{255,204,72,255}, dark{5,7,20,255};
inline constexpr Color pink{255,66,161,255}, violet{138,92,255,255}, mist{150,166,210,255};
inline Font font{};

inline void open() {
    std::string dir=std::string(GetApplicationDirectory())+"assets/font/";
    font=LoadFontEx((dir+"Rajdhani-Bold.ttf").c_str(),96,nullptr,0);
    if (!font.texture.id || font.texture.id==GetFontDefault().texture.id)
        font=LoadFont((dir+"Pitlane.fnt").c_str());
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture,TEXTURE_FILTER_TRILINEAR);
}

inline void close() {
    if(font.texture.id && font.texture.id!=GetFontDefault().texture.id) UnloadFont(font);
    font={};
}

// Rajdhani sits small in its em box, so it is drawn a little larger.
inline int width(const char* text,int size) {
    return int(MeasureTextEx(font,text,size*1.08f,size*.015f).x+.5f);
}

inline void text(const char* str,int x,int y,int size,Color color) {
    if (color.r==255 && color.g==255 && color.b==255) color={frost.r,frost.g,frost.b,color.a};
    DrawTextEx(font,str,{float(x),float(y)},size*1.08f,size*.015f,color);
}

inline void middle(const char* str,int x,int y,int size,Color c) {
    text(str,x-width(str,size)/2,y,size,c);
}

inline Color blend(Color a,Color b,float t) {
    t=std::clamp(t,0.f,1.f);
    auto mix=[t](unsigned char x,unsigned char y){ return static_cast<unsigned char>(x+(y-x)*t); };
    return {mix(a.r,b.r),mix(a.g,b.g),mix(a.b,b.b),mix(a.a,b.a)};
}

inline void title(const char* str,int x,int y,int size,Color color) {
    float off=std::max(2.f,size/22.f);
    for(int i=0;i<12;++i) {
        float a=i*PI/6;
        middle(str,x+int(off*3*std::cos(a)),y+int(off*3*std::sin(a)),size,Fade(violet,.07f));
    }
    middle(str,x-int(off),y,size,Fade(cyan,.85f));
    middle(str,x+int(off),y+int(off*.5f),size,Fade(pink,.85f));
    middle(str,x,y+int(off*1.8f),size,Fade(dark,.7f));
    middle(str,x,y,size,color);
}

inline float round(Rectangle r,float radius) {
    float side=std::max(1.f,std::min(r.width,r.height));
    return std::min(1.f,2*radius/side);
}

// Glass card: soft shadow, tinted body, top sheen and a gradient rim.
inline void panel(Rectangle r,Color fill,bool active=false) {
    float radius=std::min(14.f,r.height*.3f);
    auto grow=[&](float g,float dy) { return Rectangle{r.x-g,r.y-g+dy,r.width+2*g,r.height+2*g}; };
    for(int i=3;i>0;--i) {
        auto s=grow(i*3.f,5);
        DrawRectangleRounded(s,round(s,radius+i*3),8,Fade(BLACK,.11f));
    }
    if(active) for(int i=3;i>0;--i) {
        auto s=grow(i*3.f,0);
        DrawRectangleRounded(s,round(s,radius+i*3),8,Fade(cyan,.11f));
    }
    auto rim=grow(2,0);
    DrawRectangleRounded(rim,round(rim,radius+2),8,active ? frost : Color{84,104,190,230});
    DrawRectangleRounded(r,round(r,radius),8,fill);
    Rectangle sheen{r.x+3,r.y+3,r.width-6,r.height*.42f};
    DrawRectangleRounded(sheen,round(sheen,radius-3),8,Fade(WHITE,active ? .22f : .045f));
    float inset=radius+4;
    if(r.width>2*inset) {
        DrawRectangleGradientH(int(r.x+inset),int(r.y-2),int(r.width/2-inset),3,Fade(cyan,0),cyan);
        DrawRectangleGradientH(int(r.x+r.width/2),int(r.y-2),int(r.width/2-inset),3,cyan,Fade(pink,0));
    }
    if(active) {
        DrawRectangleRounded({r.x+7,r.y+r.height*.24f,5,r.height*.52f},1,4,pink);
        DrawRectangleRounded({r.x+r.width-12,r.y+r.height*.24f,5,r.height*.52f},1,4,violet);
    }
}

// Animated dusk sky, striped sun on (x,y) and a perspective grid floor.
inline void paper(float x,float y) {
    float t=float(GetTime());
    ClearBackground(night);
    DrawRectangleGradientV(0,0,1280,460,dark,{46,26,88,255});
    DrawRectangleGradientV(0,460,1280,260,{24,16,58,255},dark);
    for(int i=0;i<110;++i) {
        float sx=std::fmod(i*197.3f,1280.f), sy=std::fmod(i*83.7f,420.f);
        DrawCircleV({sx,sy},i%9 ? 1.f : 1.8f,Fade(frost,.25f+.2f*std::sin(t*1.3f+i)));
    }
    float horizon=460, sun=std::min(y+150,400.f);
    DrawCircleGradient(int(x),int(sun),300,Fade(pink,.24f),Fade(pink,0));
    for(int j=0;j<150;j+=3) {
        if(j>70 && (j/3)%4==0) continue;
        float half=std::sqrt(150.f*150.f-float((150-j)*(150-j)));
        DrawRectangle(int(x-half),int(sun-150+j*2),int(half*2),6,Fade(blend(gold,pink,j/150.f),.16f));
    }
    DrawRectangleGradientV(0,int(horizon)-40,1280,40,Fade(violet,0),Fade(violet,.35f));
    DrawRectangle(0,int(horizon),1280,2,Fade(cyan,.7f));
    for(int i=-16;i<=16;++i)
        DrawLineEx({640+i*34.f,horizon},{640+i*190.f,720},1.5f,Fade(violet,.42f));
    for(int i=0;i<9;++i) {
        float u=std::fmod(i/9.f+t*.06f,1.f);
        DrawRectangle(0,int(horizon+260*u*u),1280,2,Fade(violet,.15f+.4f*u));
    }
}

// Decorative slanted light bars.
inline void accents(int x,int y,int cols,int unit) {
    for(int i=0;i<cols/2+1;++i) {
        float left=x+i*unit*1.5f;
        Color c=Fade(blend(cyan,pink,i/float(cols/2+1)),1.f-.09f*i);
        DrawLineEx({left+unit*.7f,float(y)},{left,float(y+unit*1.6f)},unit*.45f,c);
    }
}

inline void wipe(float f) {
    if(f<=0) return;
    for(int i=0;i<8;++i) {
        float local=std::clamp(f*1.45f-i*.06f,0.f,1.f);
        float w=1500*local, top=i*90.f, x=i%2 ? 1280-w+90 : -90;
        DrawRectangleGradientH(int(x),int(top),int(w),91,i%2 ? surface : night,i%2 ? night : surface);
        if(local<1) DrawRectangle(int(i%2 ? x-5 : x+w),int(top),5,91,i%2 ? pink : cyan);
    }
}
}
