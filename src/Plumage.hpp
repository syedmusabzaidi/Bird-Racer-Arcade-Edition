// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#pragma once

#include "Config.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <cmath>
#include <algorithm>

namespace plumage {
inline Color shade(Color c, float f) {
    auto scale = [f](unsigned char v) { return static_cast<unsigned char>(std::clamp(v*f,0.f,255.f)); };
    return {scale(c.r),scale(c.g),scale(c.b),255};
}

struct Frame {
    Vector3 origin, right, vertical, forward;
    float phase;
    float span = 1;
    bool distant = false;

    Vector3 point(float x, float y, float z) const {
        return Vector3Add(origin,Vector3Add(Vector3Scale(right,x),
            Vector3Add(Vector3Scale(vertical,y),Vector3Scale(forward,z))));
    }

    Vector3 wing(float sign, float u, float v, Species id) const {
        float edge = .26f + .26f*std::sin(PI*u) - .51f*u*u;
        float chord = .92f*(1-u*u*.96f)+.13f*std::sin(PI*u);
        float lift = .24f*std::sin(PI*u) - .18f*u*u - .12f*v;
        float reach=1.92f*span*u;
        switch(id) {
        case Species::Owl: chord*=.88f; lift+=.26f*u; break;
        case Species::Falcon: edge-=.84f*u; chord*=1.25f-u*.78f; lift+=u*.42f; break;
        case Species::Eagle: chord*=1.36f; lift+=.46f*u*u; break;
        case Species::Kingfisher: edge-=.48f*u; lift+=.36f*u; break;
        case Species::Sparrow: chord*=.56f; reach*=.87f; break;
        case Species::Hummingbird: lift+=u*(.36f+.22f*std::sin(phase*3.9f)); chord*=.45f; break;
        case Species::Raven: edge-=.45f*u; chord+=.29f*std::abs(std::sin(17*u)); lift+=.34f*u; break;
        case Species::Phoenix: lift+=u*(.45f+.1f*std::sin(phase+u*10)); edge-=.7f*u; break;
        case Species::Albatross: chord*=.36f; lift+=.37f*u; break;
        case Species::Pelican: chord*=1.13f; lift+=.19f*u; break;
        default: break;
        }
        return point(sign*(.12f+reach+.16f*v*std::sin(PI*u)),lift,edge-v*chord);
    }

    void car(Species id, float wheel, Color paint, Color trim, bool drift=false) {
        bool truck=id==Species::Pelican || id==Species::Owl;
        bool small=id==Species::Sparrow || id==Species::Hummingbird;
        float axle=small ? 1.f : truck ? 1.68f : 1.39f;
        float nose=axle+.54f;
        float width=id==Species::Falcon ? 1.28f : small ? 1.64f : 2.12f;
        Color dark{24,30,44,255}, steel{171,193,207,255};
        auto box=[&](float x,float y,float z,float w,float h,float d,Color c) {
            Vector3 p[8];
            for (int i=0;i<8;++i)
                p[i]=point(x+(i&1?w:-w)*.5f,y+(i&2?h:-h)*.5f,z+(i&4?d:-d)*.5f);
            auto face=[&](int a,int b,int c1,int d1,float light) {
                Color color=shade(c,light);
                rlColor4ub(color.r,color.g,color.b,paint.a);
                for (int i : {a,b,c1,d1}) rlVertex3f(p[i].x,p[i].y,p[i].z);
            };
            rlBegin(RL_QUADS);
            face(0,1,3,2,.74f); face(4,6,7,5,.95f);
            face(0,2,6,4,.65f); face(1,5,7,3,.85f);
            face(2,3,7,6,1.14f); face(0,4,5,1,.5f);
            rlEnd();
        };
        auto tube=[&](Vector3 a,Vector3 b,float r,Color c) {
            c.a=paint.a;
            DrawCylinderEx(a,b,r,r,12,c);
        };
        rlDisableBackfaceCulling();
        if(paint.a==255) {
            auto center=point(0,.07f,0);
            DrawCylinderEx(center,point(0,.078f,0),1.37f,1.38f,12,Fade(BLACK,.32f));
        }
        box(0,.38f,0,width,.25f,2*nose,dark);
        box(0,.68f,0,width,small?.34f:.54f,2*nose,paint);
        float seat=id==Species::Pelican ? .67f : 0.f;
        float floor=id==Species::Pelican ? 1.38f : small ? .86f : .98f;
        box(0,floor-.1f,seat,1.18f,.26f,1.42f,dark);
        box(0,floor+.17f,seat-.49f,.89f,.51f,.18f,dark);
        box(0,floor+.38f,seat-.49f,.8f,.07f,.19f,trim);
        for(float side:{-1.f,1.f}) {
            box(side*.56f,floor+.07f,seat,.16f,.32f,1.38f,paint);
            box(side*.56f,floor+.23f,seat,.17f,.05f,1.31f,trim);
        }
        box(0,floor+.09f,seat+.66f,1.13f,.26f,.22f,paint);
        tube(point(0,floor+.15f,seat+.58f),point(0,floor+.23f,seat+.51f),.21f,dark);
        box(0,floor+.26f,seat+.52f,.32f,.04f,.04f,steel);
        if(!small && id!=Species::Falcon) {
            box(0,.48f,nose,width,.13f,.16f,steel);
            box(0,.71f,nose,.78f,.28f,.09f,dark);
            for(int i=-2;i<=2;++i) box(.14f*i,.71f,nose+.054f,.035f,.21f,.02f,steel);
        }
        box(0,.32f,-nose,width+.12f,.14f,.14f,steel);
        box(0,.58f,-nose,width*.75f,.21f,.06f,dark);
        box(0,.63f,-nose-.04f,.49f,.22f,.04f,WHITE);
        for (float side:{-1.f,1.f}) {
            box(side*width*.36f,.71f,-nose,.36f,.17f,.08f,drift?ORANGE:RED);
            box(side*width*.36f,.71f,nose,.34f,.18f,.09f,RAYWHITE);
            box(side*width*.5f,.69f,0,.08f,.13f,axle,trim);
            for (float z:{-axle,axle}) {
                float x=side*(small?1.f:1.16f);
                auto hub=point(x+side*.24f,.44f,z);
                tube(point(x-side*.22f,.44f,z),hub,.44f,{19,21,27,255});
                tube(hub,point(x+side*.26f,.44f,z),.29f,steel);
                for (int i=0;i<3;++i) {
                    float a=wheel+i*2*PI/3;
                    tube(point(x+side*.27f,.44f,z),point(x+side*.27f,.44f+.25f*std::cos(a),z+.25f*std::sin(a)),.05f,dark);
                }
            }
        }
        if (id==Species::Raven || id==Species::Eagle || id==Species::Falcon) {
            for(float x:{-.33f,.33f}) box(x,.96f,1.32f,.14f,.04f,1.18f,trim);
        }
        switch(id) {
        case Species::Owl:
            box(0,.54f,nose+.23f,3,.89f,.27f,GOLD);
            for (int i=-3;i<=3;++i) box(i*.42f,.54f,nose+.37f,.068f,.82f,.06f,ORANGE);
            box(0,.16f,nose+.4f,3,.12f,.18f,steel);
            box(0,1.08f,-1.45f,2,.36f,1.25f,paint);
            for(float x:{-.82f,.82f}) box(x,1.37f,-1.45f,.23f,.22f,.24f,ORANGE);
            break;
        case Species::Falcon:
            box(0,.34f,nose,2.8f,.15f,.49f,trim);
            box(0,.92f,-1.6f,.36f,.8f,.25f,dark);
            box(0,1.32f,-1.6f,2.56f,.17f,.6f,trim);
            break;
        case Species::Eagle:
            box(0,1.02f,1.36f,.56f,.24f,.98f,dark);
            for (float x:{-.36f,.36f}) box(x,.97f,-1.4f,.23f,.05f,1,trim);
            break;
        case Species::Kingfisher:
            for(float x:{-.85f,.85f}) {
                box(x,1.14f,-.45f,.23f,.42f,1.42f,paint);
                box(x,1.46f,-.8f,.12f,.7f,.12f,steel);
            }
            box(0,1.81f,-.8f,1.82f,.12f,.12f,steel);
            box(0,1.13f,-1.39f,1.98f,.46f,.92f,paint);
            box(0,1.39f,-1.39f,1.82f,.12f,.88f,dark);
            for (int i=-1;i<2;++i) DrawSphereEx(point(i*.41f,.99f,1.8f),.18f,5,8,WHITE);
            break;
        case Species::Sparrow:
            box(0,.46f,-nose,2.5f,.2f,.3f,trim);
            box(.51f,1,-.99f,.54f,.42f,.56f,steel);
            break;
        case Species::Hummingbird:
            box(0,.86f,nose,1.49f,.08f,.12f,SKYBLUE);
            box(0,.79f,-nose,1.6f,.12f,.13f,SKYBLUE);
            box(0,.91f,1,1.5f,.22f,.94f,paint);
            break;
        case Species::Raven:
            for(float x:{-.81f,.81f}) box(x,1.12f,-1.63f,.1f,.64f,.21f,dark);
            box(0,1.44f,-1.63f,2.76f,.1f,.5f,trim);
            break;
        case Species::Phoenix:
            box(0,1.08f,1.33f,1.08f,.48f,1.04f,steel);
            for(float x:{-1.f,1.f}) for(int j=0;j<3;++j)
                tube(point(x,.8f,j*.35f),point(1.16f*x,1.42f,j*.35f-.3f),.125f,steel);
            break;
        case Species::Albatross:
            DrawCylinderEx(point(0,.79f,1),point(0,.62f,2.73f),.61f,.11f,10,paint);
            box(0,1.22f,-1.47f,.12f,.87f,1.05f,trim);
            break;
        case Species::Pelican:
            tube(point(0,1.22f,-2.24f),point(0,1.22f,-.51f),.81f,steel);
            for(float z:{-2.f,-.93f}) tube(point(0,1.22f,z),point(0,1.22f,z+.18f),.83f,trim);
            box(0,1.1f,.95f,2.06f,.55f,2.46f,paint);
            box(0,1.05f,nose,.99f,.58f,.12f,dark);
            for(int j=0;j<4;++j) box(0,.83f+j*.14f,nose+.08f,.94f,.055f,.05f,steel);
            for(float x:{-.9f,.9f}) box(x,1.51f,1.32f,.16f,.36f,1.4f,paint);
            break;
        default: break;
        }
        if (drift) for(float x:{-1.f,1.f}) for(int j=0;j<8;++j) {
            float u=std::fmod(phase*.29f+j*.125f,1.f);
            auto p=point(x*(1.2f+u),.13f+u*u,-axle-4*u);
            DrawSphereEx(p,.14f+u*.5f,4,6,Fade(LIGHTGRAY,.55f*(1-u)));
            DrawCylinderEx(point(x*1.22f,.09f,-axle-2*u),point(x*(1.3f+u*.44f),.18f+u*.32f,-axle-2*u-.46f),.047f,.008f,4,j%2?GOLD:ORANGE);
        }
        rlEnableBackfaceCulling();
        origin=point(0,floor+.29f,seat+.04f);
        span*=.36f;
        forward=Vector3Scale(forward,.78f);
        vertical=Vector3Scale(vertical,1.37f);
    }

    void draw(Color body, Color wings, Color scarf, float head=.30f, float bill=.34f, Species species=Species::Neutral, bool high=false) const {
        auto face = [body](Vector3 a,Vector3 b,Vector3 c,Color color) {
            rlColor4ub(color.r,color.g,color.b,body.a);
            rlVertex3f(a.x,a.y,a.z);
            rlVertex3f(b.x,b.y,b.z);
            rlVertex3f(c.x,c.y,c.z);
        };
        auto oval = [&](Vector3 center, float x,float y,float z,Color color) {
            int rows=distant ? 4 : high ? 12 : 9;
            int slices=distant ? 8 : high ? 24 : 16;
            Vector3 last[25]{};
            for (int i=0;i<=rows;++i) {
                float a = PI*(float(i)/rows-.5f);
                Vector3 prev{},old{};
                for(int j=0;j<=slices;++j) {
                    float b = j*2*PI/slices;
                    float nx=std::cos(a)*std::cos(b), ny=std::sin(a), nz=std::cos(a)*std::sin(b);
                    Vector3 p=Vector3Add(center,Vector3Subtract(point(nx*x,ny*y,nz*z),origin));
                    Color c=shade(color,.78f+.28f*ny-.16f*nx-.07f*nz);
                    if(i && j) {
                        face(prev,p,last[j],c);
                        face(prev,last[j],old,c);
                    }
                    old=last[j];
                    last[j]=prev=p;
                }
            }
        };
        rlDrawRenderBatchActive();
        rlDisableBackfaceCulling();
        rlBegin(RL_TRIANGLES);
        for (float sign : {-1.f,1.f}) {
            int sections=distant ? 8 : 24;
            for (int i=0;i<sections;++i) {
                float u=float(i)/sections, end=float(i+1)/sections;
                for (int j=0;j<3;++j) {
                    float v=j*.29f, back=j==2 ? 1.f : v+.35f;
                    auto a=wing(sign,u,v,species), b=wing(sign,end,v,species);
                    auto c=wing(sign,u,back,species), d=wing(sign,end,back,species);
                    auto tip=wing(sign,(u+end)*.5f,back+.09f,species);
                    auto ridge=Vector3Add(wing(sign,(u+end)*.5f,v+.04f,species),Vector3Scale(vertical,.025f));
                    Color base=shade(j==0 ? body : wings,(1.05f-.18f*u)*(i%4==0?.87f:1.f));
                    face(a,b,ridge,base);
                    face(a,ridge,c,shade(base,.81f));
                    face(ridge,tip,c,shade(base,.92f));
                    face(ridge,b,d,base);
                    face(ridge,d,tip,shade(base,1.19f));
                }
            }
        }
        int id=int(species);
        constexpr float tail[]{1,.86f,1.58f,1.26f,1.04f,.71f,1.32f,1.72f,1.83f,1.37f,.91f};
        for(int i=-6;i<=6;++i) {
            float x=i*.057f, z=-tail[id]+x*x*1.26f;
            if (species==Species::Raven) z+=1.1f-3.1f*std::abs(x);
            if (species==Species::Falcon || species==Species::Hummingbird) x*=.54f;
            if (species==Species::Eagle) x*=1.5f;
            auto root=point(x*.28f,-.06f,-.28f);
            auto tip=point(x,-.16f,z-.045f);
            auto mid=point(x*.86f,-.085f,z+.13f);
            for(float sign:{-1.f,1.f}) {
                auto edge=point(x+sign*.052f,-.14f,z+.035f);
                Color c=shade(wings,sign>0?1.1f:.79f);
                face(root,mid,edge,c);
                face(edge,mid,tip,shade(body,.9f));
            }
        }
        constexpr Vector3 shape[]{{.27f,.26f,.68f},{.43f,.39f,.47f},{.28f,.25f,.76f},
            {.46f,.4f,.66f},{.28f,.31f,.59f},{.26f,.25f,.29f},{.2f,.23f,.44f},
            {.33f,.3f,.65f},{.31f,.34f,.6f},{.27f,.25f,.72f},{.38f,.32f,.51f}};
        auto chest=shape[id];
        oval(origin,chest.x,chest.y,chest.z,body);
        if (species==Species::Phoenix || species==Species::Raven || species==Species::Kingfisher) {
            for(int i=-2;i<=2;++i) {
                float h=(species==Species::Phoenix?.86f:.63f)-.08f*std::abs(i);
                auto a=point(i*.075f-.09f,.31f,.4f);
                auto b=point(i*.075f+.09f,.31f,.4f);
                auto c=point(i*.13f,h,.01f+.06f*i);
                face(a,b,c,i%2?wings:scarf);
                face(a,c,point(i*.075f,.35f,.08f),body);
            }
        }
        if (!distant && species!=Species::Sparrow && species!=Species::Hummingbird) for(int i=-3;i<=3;++i)
            oval(point(i*.051f,.207f-.011f*i*i,-.23f),.038f,.04f,.32f,shade(wings,1.15f));
        oval(point(0,.18f,.46f),head,head,head,body);
        oval(point(0,.15f,.29f),head+.035f,.265f,.12f,scarf);
        oval(point(0,.18f,.46f),head+.012f,.089f,head+.013f,scarf);
        for(float side:{-1.f,1.f}) {
            auto eye=point(side*head*.58f,.20f,.46f+head*.80f);
            oval(eye,.073f,.076f,.055f,GOLD);
            oval(Vector3Add(eye,Vector3Scale(forward,.035f)),.049f,.056f,.045f,BLACK);
            oval(Vector3Add(eye,Vector3Scale(forward,.077f)),.014f,.014f,.012f,WHITE);
            Vector3 a=point(.16f,.18f,.23f), b=a;
            for (int i=1;i<=14;++i) {
                float f=i/14.f;
                float y=.18f+f*(.17f+.1f*std::sin(phase*1.5f-f*8)+.07f*side);
                float x=.16f+f*(.47f+side*.055f+.09f*std::cos(phase-f*4));
                float z=.23f-f*(1.12f+side*.13f);
                auto c=point(x-.065f,y,z),d=point(x+.065f,y+.055f,z);
                face(a,b,c,scarf);
                face(b,c,d,shade(scarf,1.14f));
                a=c;b=d;
            }
        }
        if (species==Species::Phoenix) {
            for (int i=-2; i<=2; ++i) {
                float x=i*.12f;
                face(point(x-.09f,0,-.65f),point(x+.09f,0,-.65f),
                     point(x*2,.16f*std::sin(phase+i),-2.1f+std::abs(x)*2),i%2 ? ORANGE : GOLD);
            }
        }
        if (species==Species::Pelican)
            oval(point(0,.045f,.46f+head+bill*.38f),.24f,.21f,bill*.57f,ORANGE);
        rlEnd();
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
        Color beak=species==Species::Hummingbird || species==Species::Kingfisher ? DARKPURPLE :
                   species==Species::Raven ? VIOLET : species==Species::Eagle ? GOLD : ORANGE;
        constexpr float base[]{.1f,.1f,.115f,.16f,.086f,.08f,.031f,.14f,.091f,.075f,.17f};
        beak.a=body.a;
        DrawCylinderEx(point(0,.12f,.46f+head*.78f),point(0,.065f,.46f+head+bill),base[id],.008f,8,beak);
    }
};
}
