// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#include "Theme.hpp"
#include "UI.hpp"
#include "Roster.hpp"
#include "Renderer.hpp"
#include "Plumage.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>

namespace {
constexpr Color ink=neon::night, panel=neon::surface, slate{58,72,132,255};
constexpr Color accent=neon::cyan, muted=neon::mist, gold=neon::gold;
constexpr Color courseTint[]{{64,214,190,255},{255,170,92,255},{214,156,108,255},{178,120,255,255},{120,205,255,255},
    {96,220,104,255},{190,235,255,255},{255,88,62,255},{255,140,196,255},{255,196,84,255}};

constexpr Rectangle startBox{778,526,452,68};
constexpr Rectangle choices[]{{778,277,452,66},{778,357,452,66},{778,437,452,66}};
constexpr Rectangle backBox{48,628,226,54};
constexpr Rectangle changeBox{778,139,452,112};
constexpr Rectangle resultBoxes[]{{110,550,250,62},{920,550,250,62},{380,550,250,62},{650,550,250,62}};
constexpr const char* levels[]{"EASY","MEDIUM","HARD"};
constexpr const char* places[]{"1ST PLACE","2ND PLACE","3RD PLACE","4TH PLACE",
                               "5TH PLACE","6TH PLACE","7TH PLACE","8TH PLACE","9TH PLACE","10TH PLACE","11TH PLACE"};

// Cards are laid out in number-key order, 1 to 0.
Rectangle mapButton(int course) {
    int slot=(course+5)%Track::Count;
    return {48+139.f*(slot%5),458.f+73*(slot/5),130,63};
}
Rectangle card(int i) { return {48 + 139.f*(i%5), 458.f+73*(i/5), 130, 63}; }
Rectangle row(int i) { return {410, 175 + 68.0f*i, 460, 62}; }

void box(Rectangle r, Color c) {
    neon::panel(r,c);
}

void center(const char* text, int x, int y, int size, Color c) {
    neon::text(text, x - neon::width(text, size)/2, y, size, c);
}

void button(Rectangle r, const char* text, bool active) {
    neon::panel(r, active ? accent : slate,active);
    center(text, static_cast<int>(r.x+r.width/2), static_cast<int>(r.y+r.height/2)-12,
           23, active ? ink : WHITE);
}

const char* clockText(double seconds) {
    int ticks = static_cast<int>(std::lround(seconds * 100));
    return TextFormat("%02d:%02d.%02d", ticks/6000, ticks/100%60, ticks%100);
}

void meter(float x,float y,float w,float h,float value,Color from,Color to) {
    DrawRectangleRounded({x,y,w,h},1,6,Fade(neon::dark,.85f));
    float fill=w*std::clamp(value,0.f,1.f);
    if(fill<1) return;
    DrawRectangleRounded({x,y,std::max(fill,h),h},1,6,from);
    DrawRectangleGradientH(int(x+h/2),int(y),int(std::max(0.f,fill-h)),int(h),from,to);
    DrawCircleV({x+std::max(fill,h)-h/2,y+h/2},h/2,to);
}

void gauge(Vector2 c,float radius,float speed,bool fast) {
    float value=std::clamp(speed*3.6f/320,0.f,1.f);
    DrawCircleV(c,radius+9,Fade(neon::dark,.78f));
    DrawRing(c,radius-9,radius,135,405,64,Fade(slate,.8f));
    int parts=36;
    for(int i=0;i<int(parts*value+.5f);++i) {
        float a=135+270.f*i/parts;
        DrawRing(c,radius-9,radius,a,a+6,3,neon::blend(accent,neon::pink,i/float(parts)));
    }
    DrawRing(c,radius+5,radius+7,135,405,64,Fade(fast ? neon::pink : accent,.7f));
    int size=int(radius*.64f);
    center(TextFormat("%.0f",speed*3.6f),int(c.x),int(c.y-size*.62f),size,fast ? gold : WHITE);
    center("KM/H",int(c.x),int(c.y+size*.42f),int(radius*.24f),accent);
}

void italic(const char* label,int x,int y,int size,Color color,float anchor=0) {
    const float skew[]{.96f,0,0,0, -.10f,1,0,0, 0,0,1,0, x+size*.06f,float(y),0,1};
    rlPushMatrix();
    rlMultMatrixf(skew);

    int start=-int(neon::width(label,size)*anchor);
    neon::text(label,start+2,3,size,Fade(ink,color.a/300.f));
    neon::text(label,start,0,size,color);
    if(size>=42) {
        neon::text(label,start+2,0,size,color);
        neon::text(label,start+1,-1,size,color);
    }
    rlPopMatrix();
}
}

void UI::dress(Renderer& renderer) const {
    const auto& b=birds[selected];
    renderer.body=b.body;
    renderer.wings=b.wings;
    renderer.scarf=b.scarf;
    renderer.span=b.span;
    renderer.species=b.stats.species;
    renderer.headSize=b.head;
    renderer.bill=b.beak;
}

UI::UI(Audio& sound) : audio(sound) {}

UI::~UI() {
    if (preview.id) UnloadRenderTexture(preview);
}

config::Ratings UI::stats(int index) {
    return birds[std::clamp(index,0,birdCount-1)].stats;
}

config::Ratings UI::ratings() const {
    return stats(selected);
}

void UI::reset() {
    pad.reset();
    cached = -1;
    hover = -1;
    focus = 0;
    drag = -1;
    for (auto& m : messages) m.clear();
}

Action UI::controls(Screen screen) {
    Vector2 pos = menuMouse();
    bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool moved = pos.x != mouse.x || pos.y != mouse.y;
    mouse = pos;
    auto over = [&](Rectangle rect) { return CheckCollisionPointRec(pos, rect); };
    bool enter = menuEnter() || pad.accept;
    int dx = horizontal();
    int dy = (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) -
             (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W));
    if (screen == Screen::TRACK_SELECT) {
        if (pad.y) focus = (focus + pad.y + 3) % 3;
        if (pad.x) {
            if (focus == 0) dx = pad.x;
            if (focus == 1) dy = -pad.x;
            if (focus == 2) countdown = pad.x > 0;
        }
    } else {
        if (pad.x) dx = pad.x;
        if (pad.y) dy = pad.y;
    }
    auto command = [&](Action a) {
        if (a == Action::Resume || screen == Screen::CHARACTER_SELECT) audio.play(Cue::Click);
        hover = -1;
        focus = 0;
        drag = -1;
        return a;
    };

    int target = -1;
    if (screen == Screen::TRACK_SELECT || screen == Screen::CHARACTER_SELECT) {
        if (screen == Screen::CHARACTER_SELECT) {
            for (int i=0; i<birdCount; ++i) if (over(card(i))) target = i;
        } else {
            for (int i=0; i<3; ++i) if (over(choices[i])) target = 10+i;
            for (int i=0; i<Track::Count; ++i) if (over(mapButton(i))) target = 15+i;
            if (over(changeBox)) target = 25;
        }
        if (over(startBox)) target = 26;
        if (over(backBox)) target = 27;
    } else if (screen == Screen::PAUSED) {
        for (int i=0; i<6; ++i) if (over(row(i))) target = 8+i;
    } else if (screen == Screen::RESULTS) {
        for (int i=0; i<(cup ? 2 : 4); ++i) if (over(resultBoxes[i])) target = 13+i;
    }
    if (moved && !pressed && drag < 0 && target >= 0 && target != hover)
        audio.play(Cue::Hover);
    hover = target;

    if (screen == Screen::TRACK_SELECT || screen == Screen::CHARACTER_SELECT) {
        if (enter || (pressed && over(startBox))) return command(Action::Start);
        if (pressed && over(backBox)) return command(Action::Back);
        if (screen==Screen::CHARACTER_SELECT) {
            selected=(selected+dx+5*dy+birdCount)%birdCount;
            if (pressed && target>=0 && target<birdCount) selected=target;
            if (dx || dy || (pressed && target>=0)) audio.play(Cue::Click);
            return Action::None;
        }
        if (dy) difficulty = (difficulty - dy + 3) % 3;
        bool tab = IsKeyPressed(KEY_TAB);
        bool toggle = IsKeyPressed(KEY_C);
        if (tab) dx = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? -1 : 1;
        if (pressed && over(choices[0])) dx = pos.x<1035 ? -1 : 1;
        course=(course+dx+Track::Count)%Track::Count;
        for(int i=0;i<Track::Count;i++) {
            int key = i==9 ? KEY_ZERO : KEY_ONE+i;
            if(IsKeyPressed(key)) course=(i+5)%Track::Count;
        }
        if (pressed && target>=15 && target<15+Track::Count) course=target-15;
        if (toggle || (pressed && over(choices[2]))) countdown = !countdown;
        if (pressed && over(changeBox)) return command(Action::Back);
        if (pressed && over(choices[1])) difficulty = (difficulty + (pos.x<1035 ? 2 : 1)) % 3;
        if (dx || dy || tab || toggle || (pressed && target >= 0)) audio.play(Cue::Click);
    } else if (screen == Screen::PAUSED) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P) || pad.start || pad.back) return command(Action::Resume);
        if (pressed || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) drag = -1;
        if (dy && drag < 0) {
            focus = (focus + dy + 6) % 6;
            audio.play(Cue::Hover);
        }
        for (int i = 0; i < 6; ++i) {
            if (drag < 0 && (moved || pressed) && over(row(i))) focus = i;
        }
        bool activate = pressed && over(row(focus));
        if (focus >= 2 && focus <= 4) {
            if (activate && pos.x>=598 && pos.x<=808) drag = focus;
            float& v = focus == 4 ? music : volume[focus-2];
            float before = v;
            if (drag >= 0) v = std::clamp((pos.x-608)/190, 0.0f, 1.0f);
            else v = std::clamp(v + dx*.05f, 0.0f, 1.0f);
            if (before != v) {
                audio.setLevels(volume[0],volume[1]);
                double now = GetTime();
                if (dx || pressed || now-lastTick >= .085) {
                    audio.play(Cue::Click);
                    lastTick = now;
                }
            }
        } else if (activate || enter) {
            if (focus == 0) return command(Action::Resume);
            if (focus == 1) return command(Action::Start);
            return command(Action::Menu);
        }
    } else if (screen == Screen::RESULTS) {
        if (IsKeyPressed(KEY_ESCAPE) || pad.back) return command(Action::Menu);
        if (IsKeyPressed(KEY_R)) return command(Action::Start);
        if (dx || dy) {
            int order[]{0,2,3,1};
            int i=0;
            while (i<4 && order[i]!=focus) ++i;
            focus = cup ? 1-focus : order[(i+4+(dx ? dx : dy))%4];
            audio.play(Cue::Hover);
        }
        for (int i = 0; i < (cup ? 2 : 4); ++i)
            if ((moved || pressed) && over(resultBoxes[i])) focus = i;
        if (enter || (pressed && over(resultBoxes[focus])))
            return command(focus==2 ? Action::ChangeBird : focus==3 ? Action::ChangeTrack :
                           focus ? Action::Menu : Action::Start);
    }
    return Action::None;
}

void UI::select(Renderer& renderer, int player, int total, bool trial) {
    const auto& b = birds[selected];
    if (!triedPreview) {
        triedPreview = true;
        preview = loadSurface(1280,720);
        if (preview.id) SetTextureFilter(preview.texture,TEXTURE_FILTER_BILINEAR);
    }
    if (preview.id && player) {
        cached = -1;
        float t = float(GetTime());
        BeginTextureMode(preview);
        ClearBackground(panel);
        DrawRectangleGradientV(0,0,1280,720,neon::blend(ink,b.wings,.35f),neon::dark);
        DrawCircleGradient(640,360,520,Fade(b.body,.38f),Fade(b.body,0));
        for(int i=-12;i<=12;++i) DrawLineEx({640+i*40.f,440},{640+i*150.f,720},2,Fade(accent,.3f));
        for(int i=0;i<6;++i) DrawRectangle(0,440+i*i*9+i*14,1280,2,Fade(accent,.25f));
        Camera3D camera{{5.f,3.25f,7.85f},{0,1,0},{0,1,0},32,CAMERA_PERSPECTIVE};
        BeginMode3D(camera);
        plumage::Frame model{{0,0,0},{1,0,0},{0,1,0},{0,0,1},t*3.2f,b.span};
        model.car(b.stats.species,t*2,plumage::shade(b.wings,1.3f),b.scarf);
        model.draw(b.body,b.wings,b.scarf,b.head,b.beak,b.stats.species);
        EndMode3D();
        EndTextureMode();
    } else if (preview.id && cached != (course+Track::Count*difficulty)*birdCount+selected) {
        Track route(course,trial,difficulty);
        rings = route.ringCount;
        Bird demo(ratings());
        demo.current.distance=50;
        dress(renderer);
        renderer.scenic=false;
        renderer.reset(route,demo);
        auto original=renderer.target;
        renderer.target=preview;
        renderer.draw(route,demo,1,nullptr);
        EndTextureMode();
        renderer.target=original;
        renderer.scenic=true;
        cached=(course+Track::Count*difficulty)*birdCount+selected;
    }
    if (renderer.target.id) BeginTextureMode(renderer.target);
    neon::paper(390,120);
    neon::panel({754,106,492,502},Fade(ink,.94f));
    neon::panel({48,112,686,329},neon::dark);
    neon::title(player ? "PICK YOUR DRIVER" : "CHOOSE A TRACK",640,20,56,WHITE);
    neon::accents(48,44,8,16);
    neon::panel({1042,32,204,46},ink);
    center(player ? TextFormat("PLAYER %d / %d",player,total) : "RACE SETUP",1144,43,22,accent);
    if (preview.id) DrawTexturePro(preview.texture,{0,53,1280,-614},{48,112,686,329},{},0,WHITE);
    if (!preview.id) {
        box({48,112,686,329},panel);
        center("Preview unavailable",391,264,22,muted);
    }
    if (player) {
        for (int i=0; i<birdCount; ++i) {
            auto r=card(i);
            bool on=selected==i;
            if(on) r.y-=4;
            neon::panel(r,on ? accent : hover==i ? slate : ink,on);
            DrawRectangleRounded({r.x+34,r.y+11,38,8},1,6,birds[i].body);
            DrawRectangleRounded({r.x+76,r.y+11,20,8},1,6,birds[i].wings);
            center(birds[i].name,int(r.x)+65,int(r.y)+28,21,on ? ink : WHITE);
        }
        neon::title(b.name,1000,111,38,WHITE);
        constexpr const char* cars[]{"Snowplow","Formula car","Muscle car","Rally hatchback","Go-kart",
                                     "Micro EV","Drift coupe","Hot rod","Streamliner","Tanker truck"};
        center(cars[selected],1000,152,20,accent);
        const char* labels[]{"Speed","Acceleration","Handling","Boost capacity","Drift skill","Weight"};
        auto r=b.stats;
        int bars[]{r.speed,r.acceleration,r.handling,r.capacity,r.drift,r.weight};
        for (int i=0; i<6; ++i) {
            int y=186+38*i;
            neon::text(labels[i],778,y,22,muted);
            for (int j=0; j<5; ++j) {
                Rectangle cell{975.f+51*j,float(y+4),43,14};
                DrawRectangleRounded(cell,1,6,j<bars[i] ? neon::blend(accent,neon::pink,j/4.f) : Fade(slate,.55f));
                if(j<bars[i]) DrawRectangleRounded({cell.x+4,cell.y+2,35,4},1,4,Fade(WHITE,.4f));
            }
        }
        neon::panel({775,421,448,85},panel);
        neon::text("PERK",792,435,18,accent);
        neon::text(b.perk,856,433,19,WHITE);
        neon::text("FLAW",792,473,18,gold);
        neon::text(b.flaw,856,471,19,WHITE);
        button(startBox,player==total ? "CHOOSE TRACK" : "NEXT PLAYER",true);
        center("Arrows to browse     /     Enter to confirm",753,647,20,muted);
    } else {
        DrawRectangleGradientV(48,340,686,101,Fade(ink,0),Fade(ink,.96f));
        neon::text(best[course] ? TextFormat("BEST   %.3f s",best[course]) : "BEST   --",65,354,21,gold);
        italic(Track::names[course],65,387,38,WHITE);
        if (preview.id) italic(TextFormat("%d RINGS",rings),710,399,18,accent,1);
        for (int i=0; i<Track::Count; ++i) {
            auto rect=mapButton(i);
            bool on=course==i;
            if(on) rect.y-=4;
            box(rect,on ? accent : hover==15+i ? slate : ink);
            int x=int(rect.x), y=int(rect.y);
            DrawRectangleRounded({rect.x+34,rect.y+12,rect.width-46,7},1,4,courseTint[i]);
            neon::text(TextFormat("%d",(i+6)%10),x+14,y+6,19,on ? ink : accent);
            int size=21;
            while (size>10 && neon::width(Track::names[i],size)>106) --size;
            center(Track::names[i],x+65,y+31,size,on ? ink : WHITE);
        }
        box(changeBox,hover==25 ? slate : panel);
        neon::text("CHANGE DRIVER",798,157,17,accent);
        neon::text(b.name,798,192,29,WHITE);
        const char* labels[]{"Track","Difficulty","Countdown"};
        const char* options[]{Track::names[course],levels[difficulty],countdown ? "ON" : "OFF"};
        for (int i=0;i<3;++i) {
            auto r=choices[i];
            int y=int(r.y);
            box(r,focus==i || hover==10+i ? slate : panel);
            neon::text(labels[i],796,y+22,19,focus==i ? accent : muted);
            center(options[i],1070,y+22,18,WHITE);
            neon::text("<",941,y+19,23,accent);
            neon::text(">",1197,y+19,23,accent);
        }
        button(startBox,"START RACE    [ENTER]",true);
        center("Left / Right   Track      Up / Down   Difficulty      C   Countdown",768,647,19,muted);
    }
    button(backBox,"Back   [Esc]",hover==27);
}

void UI::notice(const char* text, bool status) {
    std::string label=text;
    if (label.find_first_of("abcdefghijklmnopqrstuvwxyz")==std::string::npos)
        for (size_t i=1;i<label.size();++i) label[i]=char(std::tolower(static_cast<unsigned char>(label[i])));
    auto& queue=messages[status];
    if (!queue.empty() && queue.back().text==label) return;
    // Keep the visible popup and the newest pending one so messages stay current.
    if (queue.size()>=2) queue.pop_back();
    queue.push_back({label,1.5f});
}

void UI::tick(float dt) {
    for (auto& queue : messages) {
        if (queue.empty()) continue;
        queue.front().remaining-=dt;
        if (queue.front().remaining<=0) queue.pop_front();
    }
}

void UI::callouts(int x) const {
    for (int i = 0; i < 2; ++i) {
        if (messages[i].empty()) continue;
        const auto& m = messages[i].front();
        float age = 1.5f - m.remaining;
        float opacity = std::min({1.0f, age*12, m.remaining*4});
        float scale = 1 + .30f*std::exp(-age*9)*std::sin(age*23);
        int size = static_cast<int>((i ? 26 : 40) * scale);
        int y = 120 + 66*i - static_cast<int>(age*6);
        while (size>14 && neon::width(m.text.c_str(),size)>(x==320 ? 264 : 564)) --size;
        int w=neon::width(m.text.c_str(),size)+42;
        Rectangle r{float(x-w/2),float(y),float(w),float(size+16)};
        Color tone=i ? gold : accent;
        DrawRectangleRounded({r.x-4,r.y-4,r.width+8,r.height+8},.95f,8,Fade(tone,.25f*opacity));
        DrawRectangleRounded(r,.95f,8,Fade(tone,opacity));
        DrawRectangleRounded({r.x+3,r.y+3,r.width-6,r.height-6},.95f,8,Fade(ink,.93f*opacity));
        center(m.text.c_str(),x,y+8,size,Fade(tone,opacity));
    }
}

static void drawCharge(const Bird& b, int x, int y) {
    if (b.pullTime > 0 || b.slow > 0)
        neon::text(b.slow > 0 ? "SLOWED" : "MAGNET",x,y-53,17,b.slow > 0 ? ORANGE : SKYBLUE);
    if (b.charge <= 0) return;
    Color color = b.charge < .35f ? SKYBLUE : (b.charge < .75f ? ORANGE : PINK);
    neon::text(TextFormat("DRIFT  %.0f%%",100*b.charge),x,y-24,17,color);
    DrawRectangle(x,y,174,6,slate);
    float end = x+174*b.charge;
    DrawRectangle(x,y,int(174*b.charge),6,color);
    for (int i = 0; i < 12; ++i) {
        float age = std::fmod(float(GetTime())*3+i*.37f,1.f);
        Vector2 start{end+age*(i-5)*5,y+3-age*(14+i%4*6)};
        DrawLineEx(start,{start.x-3,start.y+6},2,Fade(color,1-age));
    }
}

// Each item has its own silhouette so it reads without relying on color.
void drawItem(Powerup item,int x,int y) {
    Color c=itemColor(item);
    Color lit=neon::blend(c,WHITE,.6f);
    float px=float(x), py=float(y);
    auto v=[&](float dx,float dy) { return Vector2{px+dx,py+dy}; };
    auto tri=[&](Vector2 a,Vector2 b,Vector2 d,Color color) { DrawTriangle(a,b,d,color); DrawTriangle(a,d,b,color); };
    switch (item) {
    case Powerup::Shield: {
        auto crest=[&](float s,Color color) {
            Vector2 p[]{v(-14*s,-13*s),v(0,-17*s),v(14*s,-13*s),v(12*s,5*s),v(0,17*s),v(-12*s,5*s)};
            for(int i=0;i<6;++i) tri(v(0,0),p[i],p[(i+1)%6],color);
        };
        crest(1,c); crest(.68f,neon::dark); crest(.4f,lit);
        break;
    }
    case Powerup::Boost:
        tri(v(0,-19),v(8,-6),v(-8,-6),lit);
        DrawRectangle(x-8,y-6,16,16,c);
        tri(v(-8,0),v(-16,13),v(-8,10),neon::pink);
        tri(v(8,0),v(16,13),v(8,10),neon::pink);
        tri(v(-6,11),v(6,11),v(0,21),{255,130,40,255});
        DrawCircle(x,y-1,4,neon::dark);
        break;
    case Powerup::Dirt:
        DrawCircle(x,y+2,11,c);
        for(int i=0;i<7;++i) {
            float a=i*2*PI/7+.3f;
            DrawCircleV(v(15*std::cos(a),2+13*std::sin(a)),i%2 ? 3.f : 5.f,c);
        }
        DrawCircle(x-4,y-1,3,lit);
        break;
    case Powerup::Magnet:
        DrawRing(v(0,1),7,16,0,180,24,c);
        for (float side : {-16.f,7.f}) {
            DrawRectangle(int(px+side),y-9,9,11,c);
            DrawRectangle(int(px+side),y-17,9,8,WHITE);
        }
        break;
    case Powerup::Teleport:
        for(int i=0;i<3;++i) DrawRing(v(0,0),7.f+i*5,10.f+i*5,i*125.f,i*125.f+250,28,i==1 ? lit : c);
        DrawCircle(x,y,4,WHITE);
        break;
    case Powerup::Pulse: {
        Vector2 a[]{v(4,-19),v(-11,3),v(-1,2),v(-5,19),v(11,-5),v(1,-4)};
        tri(a[0],a[1],a[5],c); tri(a[1],a[2],a[5],c); tri(a[2],a[4],a[5],c); tri(a[2],a[3],a[4],lit);
        DrawRing(v(0,0),19,21,-35,35,12,c);
        DrawRing(v(0,0),19,21,145,215,12,c);
        break;
    }
    default: break;
    }
}

static void powerSlot(const Bird& b,int x,int y) {
    bool empty=b.stored==Powerup::None;
    Color c=empty ? Fade(muted,.55f) : itemColor(b.stored);
    Vector2 p{float(x),float(y)};
    float pulse=empty ? 0.f : std::max(0.f,1-b.itemAge*1.6f);
    DrawCircleV(p,39,Fade(c,empty ? .08f : .24f));
    DrawCircleV(p,34,neon::dark);
    DrawRing(p,28,32+6*pulse,0,360,48,c);
    if(!empty) {
        float spin=float(GetTime())*120;
        for(int i=0;i<3;++i) DrawRing(p,35,38,spin+i*120,spin+i*120+55,10,c);
    }
    if (pulse>0) DrawRing(p,39+10*(1-pulse),42+10*(1-pulse),0,360,48,Fade(c,pulse));
    drawItem(b.stored,x,y);
    box({p.x-58,p.y+38,116,25},ink);
    center(itemName(b.stored),x,y+41,18,empty ? muted : c);
}

static void drawMap(const RaceView& race,bool split) {
    const auto& track=race.track;
    float w=split ? 144 : 204;
    float h=w*.77f;
    float x=(split ? 640 : 1280)-w-20;
    float y=115;
    box({x,y,w,h},Fade(ink,.83f));
    for(int i=1;i<6;++i) DrawRectangle(int(x+w*.65f*i/6),int(y+4),1,int(h-8),Fade(neon::violet,.22f));
    const auto& points=track.map;
    float left=track.mapMin.x,right=track.mapMax.x;
    float top=track.mapMin.y,bottom=track.mapMax.y;
    float route=w*.65f;
    float scale=std::min((route-20)/(right-left),(h-26)/(bottom-top));
    auto project=[&](Vector2 p) {
        return Vector2{x+route*.5f+(p.x-(left+right)*.5f)*scale,
                       y+h*.5f+(p.y-(top+bottom)*.5f)*scale};
    };
    for (int i=1;i<=120;++i)
        DrawLineEx(project(points[i-1]),project(points[i]),3,
                   track.length()*(i-1)/120<race.bird.current.distance ? accent : muted);
    for (auto r:track.mapRings) DrawCircleV(project(r),1.5f,WHITE);
    for (auto cp:track.checkpoints) DrawCircleV(project(cp),3,ORANGE);
    DrawRing(project(points[0]),3,5,0,360,16,accent);
    auto dot=[&](const Bird& b) {
        auto p=track.sample(b.current.distance).position;
        return project({p.x,p.z});
    };
    float mid=x+(route+w)*.5f;
    DrawLineEx({x+route,y+8},{x+route,y+h-8},1,muted);
    DrawLineEx({mid,y+9},{mid,y+h-9},1,Fade(muted,.45f));
    auto nearby=[&](const Bird& b,Color color) {
        float gap=b.current.distance-race.bird.current.distance;
        if (gap < -18 || gap > 43) return;
        Vector2 pos{mid+b.current.side*(w-route-12)/(2*Track::width),y+h*.72f-gap*h/90};
        DrawCircleV(pos,5,ink);
        DrawCircleV(pos,3.5f,color);
    };
    center("NEAR",int(mid),int(y+4),split ? 11 : 14,WHITE);
    float nearest=track.length()+1;
    auto finish=project(points[120]);
    DrawRectangle(int(finish.x)-4,int(finish.y)-4,8,8,WHITE);
    for (int i=0;i<race.field.count;++i) {
        auto p=dot(*race.field.racers[i].bird);
        float gap=race.field.racers[i].bird->current.distance-race.bird.current.distance;
        if (std::abs(gap)<std::abs(nearest)) nearest=gap;
        DrawCircleV(p,6,ink);
        Color color=i<race.field.bots ? GOLD : SKYBLUE;
        DrawCircleV(p,4,color);
        nearby(*race.field.racers[i].bird,color);
    }
    nearby(race.bird,accent);
    auto p=dot(race.bird);
    DrawCircleV(p,7,ink);
    DrawCircleV(p,5,accent);
    auto t=track.sample(race.bird.current.distance).tangent;
    DrawTriangle({p.x+12*t.x,p.y+12*t.z},{p.x+5*t.z,p.y-5*t.x},
                 {p.x-5*t.z,p.y+5*t.x},WHITE);
    if (race.field.count) {
        box({x,y+h,w,23},Fade(ink,.88f));
        center(TextFormat("Rival %.0f m %s",std::abs(nearest),nearest>=0 ? "ahead" : "back"),
               int(x+w*.5f),int(y+h+3),split ? 13 : 16,WHITE);
    }
}

void UI::hud(const RaceView& race, float countdownLeft) const {
    const auto& b=race.bird;
    int rank=race.field.place(b, race.finish);
    int total = race.field.count + 1;
    if (race.player && total - race.field.bots > 2) {
        neon::panel({18,18,250,150},Fade(ink,.88f));
        neon::text(TextFormat("P%d",race.player),40,30,52,accent);
        neon::text(TextFormat("%d / %d",rank,total),40,90,66,rank==1 ? gold : WHITE);
        neon::panel({470,18,340,92},Fade(ink,.88f));
        center(clockText(race.time),640,32,58,WHITE);
        meter(470,126,340,16,b.current.distance/race.track.length(),accent,neon::pink);
        powerSlot(b,1190,80);
        neon::panel({22,612,430,88},Fade(ink,.88f));
        neon::text(b.shield ? "BOOST  +  SHIELD" : "BOOST",42,620,36,gold);
        meter(42,666,390,24,b.energy,gold,neon::pink);
        gauge({1160,590},108,b.speed,b.fast());
        if (countdownLeft > 0) neon::title(TextFormat("%d",int(std::ceil(countdownLeft))),640,270,170,WHITE);
        drawCharge(b,42,580);
        callouts(640);
        return;
    }
    drawMap(race,race.player && total-race.field.bots==2);
    if (race.player && total - race.field.bots == 2) {
        neon::panel({12,12,111,83},ink);
        neon::panel({163,10,314,80},ink);
        neon::panel({492,12,135,83},ink);
        DrawRectangleGradientV(0,555,640,165,Fade(ink,0),ink);
        neon::text(TextFormat("P%d",race.player),28,22,28,accent);
        neon::text(TextFormat("%d / %d",rank,total),28,54,30,rank==1 ? gold : WHITE);
        center(clockText(race.time),320,20,28,WHITE);
        center(race.track.name(),320,64,17,muted);
        float progress = std::min(1.f,b.current.distance/race.track.length());
        meter(194,53,252,8,progress,accent,neon::pink);
        neon::text("LAP 1/1",510,24,22,WHITE);
        neon::text(b.assist ? "ASSIST ON" : "ASSIST OFF",510,58,16,b.assist ? accent : muted);
        neon::text(TextFormat("BOOST  %.0f%%",100*b.energy),24,632,19,gold);
        meter(24,658,200,14,b.energy,gold,neon::pink);
        meter(24,678,200,5,b.draft,accent,accent);
        powerSlot(b,320,643);
        if (b.shield) center("SHIELD ACTIVE",320,575,18,SKYBLUE);
        gauge({572,646},54,b.speed,b.fast());
        if (countdownLeft > 0) center(TextFormat("%d",int(std::ceil(countdownLeft))),320,282,104,accent);
        drawCharge(b,24,603);
        callouts(320);
        return;
    }
    neon::panel({17,13,250,86},Fade(ink,.86f));
    neon::panel({468,12,344,77},Fade(ink,.86f));
    neon::panel({1087,13,167,80},Fade(ink,.86f));
    neon::panel({23,628,300,68},Fade(ink,.86f));
    DrawRectangleGradientV(0,590,1280,130,Fade(ink,0),Fade(ink,.34f));
    if (race.player) neon::text(TextFormat("P%d",race.player),181,23,28,accent);
    neon::text("LAP 1/1",173,race.player ? 58 : 35,18,WHITE);
    powerSlot(b,330,47);
    neon::text("PLACE",44,20,17,accent);
    italic(TextFormat("%d",rank),44,36,54,rank==1 ? gold : WHITE);
    italic(TextFormat("/ %d", race.field.count+1),rank>=10 ? 108 : 81,66,19,muted);
    italic(clockText(race.time),640,19,25,WHITE,.5f);
    italic(race.track.name(),640,62,17,muted,.5f);
    meter(498,48,284,8,b.current.distance/race.track.length(),accent,neon::pink);
    for(int i=0;i<race.field.count;++i) {
        const auto& r=race.field.racers[i];
        float u=std::clamp(r.bird->current.distance/race.track.length(),0.f,1.f);
        DrawCircle(498+int(284*u),52,3,r.color);
    }
    for(int i=0;i<3;++i) DrawCircle(1125+i*34,42,14,Fade(neon::surface,.9f));
    DrawRectangle(1120,37,3,10,WHITE);
    DrawRectangle(1127,37,3,10,WHITE);
    DrawCircleLines(1159,42,6,b.assist?accent:GRAY);
    DrawCircle(1159,42,2,b.assist?accent:GRAY);
    DrawRing({1193,42},5,8,0,360*(1-b.cooldown/config::physics.dashCooldown),24,b.cooldown>0 ? gold : accent);
    italic(b.assist?"ASSIST ON":"ASSIST OFF",1206,65,15,b.assist?accent:muted,1);

    neon::text("BOOST",45,635,19,gold);
    neon::text(TextFormat("%.0f%%",100*b.energy),252,635,19,WHITE);
    if(b.shield) neon::text("SHIELD",140,635,19,SKYBLUE);
    meter(45,663,255,15,b.energy,gold,neon::pink);
    for(int i=1;i<10;++i) DrawRectangle(45+int(25.5f*i),663,2,15,Fade(neon::dark,.6f));
    if(b.draft>0) meter(45,683,255,5,b.draft,accent,accent);
    gauge({1180,620},76,b.speed,b.fast());
    italic(TextFormat("%.0f m to go",std::max(0.f,race.track.length()-b.current.distance)),640,668,18,WHITE,.5f);
    if (countdownLeft > 0) {
        const char* digit = TextFormat("%d",static_cast<int>(std::ceil(countdownLeft)));
        DrawCircle(640,340,88,Fade(ink,.85f));
        DrawRing({640,340},82,92,-90,-90+360*(countdownLeft-std::floor(countdownLeft-.0001f)),64,accent);
        neon::title(digit,640,281,110,WHITE);
    }
    drawCharge(b,49,595);
    callouts(640);
}

void UI::pause() const {
    DrawRectangle(0,0,1280,720,Fade(neon::dark,.74f));
    neon::panel({361,76,558,566},Fade(panel,.97f));
    neon::accents(392,108,6,14);
    neon::accents(804,108,6,14);
    neon::title("PAUSED",640,98,52,WHITE);
    const char* labels[]{"RESUME","RESTART","MASTER","SFX","MUSIC","QUIT TO MENU"};
    for (int i = 0; i < 6; ++i) {
        Rectangle r = row(i);
        if (i < 2 || i > 4) {
            button(r,labels[i],focus == i);
            continue;
        }
        box(r,focus == i ? slate : ink);
        int y = static_cast<int>(r.y)+31;
        float v = i == 4 ? music : volume[i-2];
        neon::text(labels[i],430,y-10,20,WHITE);
        meter(608,float(y-4),190,9,v,accent,neon::pink);
        DrawCircle(608+static_cast<int>(190*v),y,11,WHITE);
        DrawCircle(608+static_cast<int>(190*v),y,6,neon::pink);
        neon::text(TextFormat("%.0f",v*100),816,y-10,19,WHITE);
    }
    center("ARROWS   Adjust     ENTER   Select     ESC   Resume",640,593,16,muted);
}

void UI::results(const RaceView& race) const {
    struct Row { const char* name; double time; bool estimate; bool player; };
    std::vector<Row> rows(race.field.count+1);
    const char* labels[]{"YOU","P1","P2","P3","P4"};
    rows[0] = {labels[race.player],race.time,false,true};
    for (int i = 0; i < race.field.count; ++i) {
        const auto& r = race.field.racers[i];
        double time = r.finish;
        if (!time && i < race.field.bots && i < int(race.forecast.racers.size()))
            time = race.forecast.racers[i].finish;
        rows[i+1] = {r.name,time,!r.finish && time>0,i >= race.field.bots};
    }
    std::stable_sort(rows.begin(),rows.end(),[](const Row& a, const Row& b) {
        return a.time > 0 && (b.time == 0 || a.time < b.time);
    });
    DrawRectangle(0,0,1280,720,Fade(neon::dark,.7f));
    neon::panel({267,78,746,454},Fade(ink,.96f));
    neon::accents(300,120,6,13);
    neon::accents(912,120,6,13);
    for(int i=0;i<60;++i) {
        float t=float(GetTime())*(.09f+.01f*(i%5))+i*.137f;
        float cx=std::fmod(i*211.f,1280.f)+18*std::sin(t*9+i);
        Color c=i%3==0 ? gold : i%3==1 ? accent : neon::pink;
        DrawRectanglePro({cx,std::fmod(t,1.f)*760-20,7,13},{3,6},t*900,Fade(c,.75f));
    }

    box({683,216,301,301},panel);
    int rank = 1;
    for (auto& row : rows) if (row.time && row.time < race.time) ++rank;
    neon::title(TextFormat("%s   %s",labels[race.player],places[rank-1]),640,99,42,accent);
    if (race.player) center("TAB / RB    Switch player",640,641,18,muted);
    center(race.track.name(),640,155,21,muted);

    constexpr Color medal[]{gold,{203,220,239,255},{225,149,94,255}};
    for (int i = 0; i < int(rows.size()); ++i) {
        int y = 223+i*std::min(46,260/std::max(1,int(rows.size())-1));
        const auto& r = rows[i];
        if (r.player) DrawRectangleRounded({350,float(y-12),310,24},.6f,6,Fade(accent,.16f));
        if (i < 3) DrawCircle(370,y,12,medal[i]);
        center(TextFormat("%d",i+1),370,y-9,18,i < 3 ? ink : muted);
        neon::text(r.name,398,y-10,20,r.player ? accent : WHITE);
        const char* time = r.time ? clockText(r.time) : "...";
        if (r.estimate) neon::text("~",532,y-10,18,muted);
        neon::text(time,550,y-10,19,r.player ? accent : muted);
    }
    if (std::any_of(rows.begin(),rows.end(),[](const Row& row){ return row.estimate; }))
        neon::text("~ Estimated finish",350,501,16,muted);
    const auto& s = race.bird.score;
    neon::text("FINISH TIME",710,225,17,muted);
    neon::text(clockText(race.time),710,248,31,WHITE);
    neon::text("TOP SPEED",710,292,17,muted);
    neon::text(TextFormat("%.1f km/h",race.topSpeed*3.6),710,316,29,accent);
    neon::text(TextFormat("RINGS HIT    %d / %d",s.centers+s.clips,s.centers+s.clips+s.misses),710,372,19,gold);
    neon::text(TextFormat("Center    %d",s.centers),710,405,19,WHITE);
    neon::text(TextFormat("Clipped   %d",s.clips),710,434,19,WHITE);
    neon::text(TextFormat("Missed    %d",s.misses),710,463,19,WHITE);
    neon::text(TextFormat("%.1f%%     Best x%d",s.accuracy(),s.best),710,497,18,muted);
    bool won = record == (race.player ? race.player-1 : 0);
    center(TextFormat("%s    %.3f s",won ? "NEW BEST" : "BEST",best[race.track.id()]),640,182,17,gold);
    if (!cup) {
        button(resultBoxes[2],"CHANGE DRIVER",focus == 2);
        button(resultBoxes[3],"CHANGE TRACK",focus == 3);
    }
    button(resultBoxes[0],cup ? (finalRound ? "STANDINGS" : "NEXT RACE") : "RACE AGAIN",focus == 0);
    button(resultBoxes[1],"MAIN MENU",focus == 1);
    if (!messages[0].empty()) {
        float t = messages[0].front().remaining;
        center("FINISH",640,28,static_cast<int>(30+10*t),Fade(accent,std::min(1.0f,t*3)));
    }
}

void UI::debug(const RaceView& race, double dt, int steps) const {
    const auto& b = race.bird;
    float distance = std::min(b.current.distance,race.track.length());
    bool split=race.player && race.field.count-race.field.bots==1;
    if (split) {
        box({12,379,185,137},ink);
        neon::text(TextFormat("%d FPS   %.1f ms",GetFPS(),dt*1000),24,390,15,accent);
        neon::text(TextFormat("%d steps   %.1f m/s",steps,b.speed),24,414,15,WHITE);
        neon::text(TextFormat("%.0f m   %.1f%%",distance,100*distance/race.track.length()),24,438,15,WHITE);
        neon::text(TextFormat("Rings %.1f%%",b.score.accuracy()),24,462,15,WHITE);
        neon::text(TextFormat("Particles %d",race.particles),24,486,15,WHITE);
        if (race.field.bots) {
            box({464,378,161,181},ink);
            neon::text("AI SPEED",476,388,15,accent);
            for (int i=0; i<race.field.bots; ++i) {
                const auto& r=race.field.racers[i];
                neon::text(TextFormat("%s   %+.2f%%",r.name,100*(r.correction-1)),476,411+20*i,15,r.color);
            }
        }
        return;
    }
    constexpr int y=191;
    box({14,float(y),310,325},Fade(ink,.94f));
    neon::text(TextFormat("%d FPS   %.2f ms   %d steps",GetFPS(),dt*1000,steps),30,y+13,17,accent);
    neon::text(TextFormat("%.1f m   %.1f%%",distance,100*distance/race.track.length()),30,y+40,17,WHITE);
    neon::text(TextFormat("%.2f m/s   Rings %.1f%%",b.speed,b.score.accuracy()),30,y+67,17,WHITE);
    neon::text(TextFormat("Assist %s   Particles %d",b.assist ? "ON" : "OFF",race.particles),30,y+94,17,WHITE);
    neon::text("AI SPEED CORRECTION",30,y+127,16,muted);
    for (int i = 0; i < race.field.bots; ++i) {
        const auto& r = race.field.racers[i];
        neon::text(TextFormat("%s   %+.2f%%",r.name,100*(r.correction-1)),30,y+155+23*i,17,r.color);
    }
}
