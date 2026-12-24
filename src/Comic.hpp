// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#pragma once
#include <raylib.h>
#include <cmath>
#include <string>
#include <algorithm>

namespace comic {
inline constexpr Color purple{41,16,67,255}, plum{75,35,105,255}, cream{255,242,201,255};
inline constexpr Color orange{255,119,43,255}, yellow{255,198,61,255}, dark{24,10,45,255};
inline Font font{};

inline void open() {
    std::string path=std::string(GetApplicationDirectory())+"assets/font/Pitlane.fnt";
    font=LoadFont(path.c_str());
    SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
}

inline void close() {
    if(font.texture.id && font.texture.id!=GetFontDefault().texture.id) UnloadFont(font);
    font={};
}

inline int width(const char* text,int size) {
    return int(MeasureTextEx(font,text,float(size),size*.025f).x+.5f);
}

inline void text(const char* str,int x,int y,int size,Color color) {
    if (color.r==255 && color.g==255 && color.b==255) color={cream.r,cream.g,cream.b,color.a};
    DrawTextEx(font,str,{float(x),float(y)},float(size),size*.025f,color);
}

inline void middle(const char* str,int x,int y,int size,Color c) {
    text(str,x-width(str,size)/2,y,size,c);
}

inline void title(const char* str,int x,int y,int size,Color color) {
    int edge=std::max(2,size/16);
    middle(str,x+edge,y+edge*2,size,dark);
    for(int i=0;i<8;++i)
        middle(str,x+int(edge*std::cos(i*PI/4)),y+int(edge*std::sin(i*PI/4)),size,purple);
    middle(str,x,y,size,color);
}

inline void panel(Rectangle r,Color fill,bool active=false) {
    float curve=active?.95f:.45f;
    DrawRectangleRounded({r.x-3,r.y+2,r.width+7,r.height+7},curve,8,dark);
    DrawRectangleRounded({r.x-3,r.y-3,r.width+6,r.height+6},curve,8,active?cream:purple);
    DrawRectangleRounded(r,curve,8,fill);
    if(active) {
        DrawCircle(int(r.x+14),int(r.y+r.height*.5f),4,purple);
        DrawCircle(int(r.x+r.width-14),int(r.y+r.height*.5f),4,purple);
    }
}

inline void paper(float x,float y) {
    ClearBackground(purple);
    DrawRectangleGradientV(0,0,1280,720,plum,purple);
    for(int i=0;i<19;++i) {
        float a=i*2*PI/19;
        DrawTriangle({x,y},{x+1550*std::cos(a+.15f),y+1550*std::sin(a+.15f)},
                     {x+1550*std::cos(a),y+1550*std::sin(a)},Fade(orange,.15f));
    }
    for(int j=0;j<720;j+=19) for(int i=(j/19%2)*10;i<1280;i+=20)
        if (i<275 || i>1005) DrawCircle(i,j,2.3f,Fade(cream,.14f));
}

inline void checks(int x,int y,int cols,int unit) {
    for(int j=0;j<2;++j) for(int i=0;i<cols;++i)
        DrawRectangle(x+i*unit,y+j*unit,unit,unit,(i+j)%2?cream:purple);
}

inline void wipe(float f) {
    if(f<=0) return;
    float x=1580*f-300;
    if (x>-140) DrawRectangleRec({0,0,x+140,720},purple);
    for(int j=0;j<24;++j){
        int edge=int(x+30*(j%2)+118);
        DrawRectangle(edge,30*j,90,30,orange);
        checks(edge,30*j,4,15);
    }
}
}
