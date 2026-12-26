// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#include "Theme.hpp"
#include "Game.hpp"
#include "Credits.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
constexpr Color ink=neon::night, accent=neon::cyan, muted=neon::mist;
constexpr Rectangle backBox{60,630,180,52};

void center(const char* line, int y, int size, Color color) {
    neon::text(line, 640 - neon::width(line, size)/2, y, size, color);
}

bool over(Rectangle box) {
    return CheckCollisionPointRec(menuMouse(), box);
}

int move() {
    return (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) -
           (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W));
}

bool moved() {
    Vector2 delta = GetMouseDelta();
    return delta.x != 0 || delta.y != 0;
}
}

void Game::background(float dt) {
    int steps = std::max(1, int(std::ceil(dt / config::timing.step)));
    float step = dt / steps;
    for (int i = 0; i < steps; ++i) {
        clock += step;
        auto& pos = demo.current;
        demo.speed = 19;
        pos.distance += step * demo.speed;
        pos.side = 3 * std::sin(clock*.72f);
        pos.wheel = std::fmod(pos.distance/.44f,2*PI);
        pos.bank = 4 * std::cos(clock*.72f);
        if (pos.distance > sky.length()-40) {
            pos.distance = 45;
            scene.reset(sky, demo);
        }
        scene.update(sky, demo, step);
    }
    scene.draw(sky, demo, 1, nullptr);
    DrawRectangle(0,0,1280,720,Fade(ink,.33f));
    DrawRectangleGradientV(0,0,1280,720,Fade(ink,.65f),Fade(ink,.03f));
    DrawRectangleGradientV(0,492,1280,228,Fade(ink,0),Fade(ink,.95f));
}

void Game::settings() {
    float* levels[]{&ui.volume[0], &ui.music, &ui.volume[1], &brightness};
    const char* labels[]{"Master volume","Music volume","SFX volume","Brightness",
                         "Fullscreen","Frame rate","Anti-aliasing","Water reflections","Bloom","Field of view","Reduce motion","Keyboard controls",
                         "Graphics quality","Finish replay","Race stats"};
    int rows = int(std::size(labels));
    bool active = state == next;
    bool click = active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    auto mouse = menuMouse();
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) slider = -1;
    int dy = ui.pad.y ? ui.pad.y : move();
    int dx = ui.pad.x;
    if (horizontal()<0 || IsKeyPressedRepeat(KEY_LEFT) || IsKeyPressedRepeat(KEY_A)) dx = -1;
    if (horizontal()>0 || IsKeyPressedRepeat(KEY_RIGHT) || IsKeyPressedRepeat(KEY_D)) dx = 1;
    if (active && slider < 0) cursor = (cursor + dy + rows) % rows;
    neon::paper(640,80);
    neon::panel({184,75,912,556},ink);
    neon::title("SETTINGS",640,12,50,WHITE);
    neon::accents(220,35,12,12);
    neon::accents(916,35,12,12);
    constexpr Color slate=neon::surface;
    for (int i=0; i<rows; ++i) {
        int y = 99 + i*36;
        Rectangle row{210,float(y-17),860,35};
        bool hit = over(row);
        if (active && hit && slider < 0 && (moved() || click)) {
            cursor = i;
            if ((i<4 || i==9) && click && mouse.x>=518 && mouse.x<=968) slider = i;
        }
        bool on = cursor == i;
        Color color = on ? accent : muted;
        DrawRectangleRounded(row,.5f,8,on ? Color{52,66,128,255} : i%2 ? Fade(slate,.28f) : Fade(slate,.12f));
        if(on) DrawRectangleRounded({214,float(y-11),6,22},1,4,neon::pink);
        neon::text(labels[i],235,y-11,23,on ? accent : WHITE);
        if (i==11) {
            neon::text("Edit bindings",530,y-10,20,color);
            if (active && on && (ui.pad.accept || menuEnter() || (click && hit))) {
                binding=true;
                ui.pad.reset();
            }
            continue;
        }
        if (i==9) {
            if (active && slider==9) scene.baseFov=45+45*(mouse.x-530)/426;
            else if (active && on) scene.baseFov+=dx;
            scene.baseFov=std::clamp(std::round(scene.baseFov),45.f,90.f);
            int w=int((scene.baseFov-45)*426/45);
            DrawRectangleRounded({530,float(y-4),426,8},1,6,neon::dark);
            DrawRectangleGradientH(530,y-4,w,8,accent,neon::pink);
            DrawCircle(530+w,y,11,WHITE);
            DrawCircle(530+w,y,5,neon::pink);
            neon::text(TextFormat("%.0f",scene.baseFov),978,y-10,20,WHITE);
            continue;
        }
        if (i<4) {
            float& value = *levels[i];
            float before = value;
            if (active && slider==i) value = (mouse.x-530)/426.f;
            else if (active && on && slider<0) value += dx*.05f;
            value = std::clamp(value,0.f,1.f);
            if (value != before) {
                audio.setLevels(ui.volume[0],ui.volume[1]);
                if (slider<0 || click) audio.play(Cue::Click);
            }
            DrawRectangleRounded({530,float(y-4),426,8},1,6,neon::dark);
            DrawRectangleGradientH(530,y-4,int(426*value),8,accent,neon::pink);
            DrawCircle(530+int(426*value),y,11,WHITE);
            DrawCircle(530+int(426*value),y,5,neon::pink);
            neon::text(TextFormat("%.0f%%",100*value),978,y-10,20,WHITE);
            continue;
        }
        bool high = i==4 ? fullscreen : i==5 ? fps==60 : i==6 ? scene.aa :
                    i==7 ? scene.reflections : i==8 ? scene.bloom : i==12 ? scene.high :
                    i==13 ? finishReplay : i==14 ? raceStats : scene.reduced;
        bool choice = high;
        if (active && on && slider<0) {
            if (dx) choice = dx>0;
            if (ui.pad.accept || menuEnter()) choice = !high;
            if (click && hit) choice = mouse.x<530 ? !high : mouse.x>=743;
        }
        if (choice != high) {
            if (i==4) toggleScreen();
            if (i==5) setRate(choice ? 60 : 30);
            if (i==6) scene.aa = choice;
            if (i==7) scene.reflections = choice;
            if (i==8) scene.bloom = choice;
            if (i==10) scene.reduced = choice;
            if (i==12) {
                scene.high=choice;
                scene.releaseReflection();
            }
            if (i==13) finishReplay=choice;
            if (i==14) raceStats=choice;
            audio.play(Cue::Click);
        }
        for (int j=0; j<2; ++j) {
            int x=530+218*j;
            bool selected = j==int(choice);
            const char* text = i==14 ? (j ? "3 seconds" : "Off") :
                               i==12 ? (j ? "High" : "Balanced") : i==5 ? (j ? "60 FPS" : "30 FPS") :
                               j ? (i==6 ? "4x" : "On") : "Off";
            DrawRectangleRounded({float(x),float(y-14),208,28},1.f,6,selected ? color : Fade(WHITE,.09f));
            neon::text(text,x+104-neon::width(text,18)/2,y-9,18,selected ? ink : WHITE);
        }
    }
    center("Left / Right   Adjust      Enter / A   Toggle      F11   Fullscreen",643,18,muted);
}

void Game::menu(float dt) {
    if (binding) return keyMenu();
    bool active = state == next;
    bool click = active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (active && state != Screen::HOME && state != Screen::TRACK_SELECT &&
        state != Screen::CHARACTER_SELECT &&
        (IsKeyPressed(KEY_ESCAPE) || ui.pad.back || (click && over(backBox)))) {
        back();
        active = click = false;
    }
    if (state == Screen::CHARACTER_SELECT || state == Screen::TRACK_SELECT) {
        ui.select(scene, state == Screen::CHARACTER_SELECT ? choosing+1 : 0, count, mode==5);
        return;
    }
    if(state==Screen::HOME) background(dt);
    else neon::paper(640,355);
    if (state == Screen::MODE_SELECT) modes(active);
    else if (state == Screen::SETTINGS) settings();
    else if (state == Screen::CREDITS) {
        neon::panel({199,98,882,495},ink);
        neon::title("CREDITS",640,18,60,WHITE);
        neon::accents(238,48,12,13);
        neon::accents(886,48,12,13);
        scroll += dt*37;
        if (scroll > 180 + 44*std::size(credits)) scroll = -420;
        BeginScissorMode(203,112,874,467);
        for (int i = 0; i < int(std::size(credits)); ++i) {
            bool title = i == 0 || credits[i-1][0] == 0;
            center(credits[i],int(170-scroll)+44*i,title ? 31 : 21,title ? accent : WHITE);
        }
        EndScissorMode();
    } else {
        const char* options[]{"PLAY","SETTINGS","CREDITS","QUIT"};
        int n = 4;
        DrawRectangleGradientH(0,0,720,720,Fade(neon::dark,.9f),Fade(neon::dark,0));
        neon::accents(78,42,10,16);
        neon::title("BIRD",252,66,112,WHITE);
        neon::title("RACER",252,162,124,accent);
        neon::text("NEON  GRAND  PRIX",82,285,27,neon::gold);
        bool escape = active && (IsKeyPressed(KEY_ESCAPE) || ui.pad.back);
        if (escape) cursor = 3;
        int old = cursor;
        if (active && !escape) cursor = (cursor + (ui.pad.y ? ui.pad.y : move()) + n) % n;
        bool select = active && (menuEnter() || ui.pad.accept);
        const char* notes[]{"Race bots and friends","Sound, video and controls","The team behind the game","Save and close"};
        for (int i = 0; i < n; ++i) {
            Rectangle box{80,328.f+78*i,420,62};
            if (active && !escape && over(box) && (moved() || click)) {
                cursor = i;
                if (click) select = true;
            }
            bool on = cursor == i;
            if(on) box.width+=26+4*std::sin(clock*5);
            neon::panel(box,on ? accent : Fade(ink,.88f),on);
            int y=int(box.y);
            neon::text(TextFormat("0%d",i+1),104,y+20,21,on ? ink : accent);
            neon::text(options[i],154,y+5,33,on ? ink : WHITE);
            neon::text(notes[i],154,y+38,17,on ? ink : muted);
        }
        if (cursor != old) audio.play(Cue::Hover);
        neon::text("W / S   Navigate      Enter / A   Select",82,645,18,muted);
        neon::text("This game is made by Sakhi, Ayaan Imran and Kashan.",82,680,21,WHITE);
        if (select && !escape) {
            if (cursor == 3) { quit = true; return; }
            Screen pages[]{Screen::MODE_SELECT,Screen::SETTINGS,Screen::CREDITS};
            go(pages[cursor]);
        }
    }
    if (state != Screen::HOME) {
        neon::panel(backBox,over(backBox)?accent:ink);
        neon::text("ESC   Back",84,645,21,over(backBox) ? ink : WHITE);
    }
}

void Game::modes(bool active) {
    const char* titles[]{"1 Player + Bots","2 Players Split-Screen",
                         "2 Players Split-Screen + Bots","3 Players + Bots","4 Players + Bots","Time Trial","Championship"};
    neon::title("RACE MODE",640,16,54,WHITE);
    const char* badges[]{"1P","2P","2P+","3P","4P","TT","CUP"};
    center("W / S    Navigate      ENTER / A    Select",86,17,muted);
    bool click = active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool select = active && (menuEnter() || ui.pad.accept);
    int old = cursor;
    if (active) cursor = (cursor + (ui.pad.y ? ui.pad.y : move()) + 7) % 7;
    for (int i = 0; i < 7; ++i) {
        Rectangle row{64,135.f+i*55,505,43};
        if (active && over(row) && (moved() || click)) {
            cursor = i;
            if (click) select = true;
        }
        bool on = cursor == i;
        neon::panel(row,on ? accent : ink,on);
        DrawRectangleRounded({88,row.y+8,52,27},.5f,6,on ? ink : Fade(neon::violet,.55f));
        neon::middle(badges[i],114,int(row.y)+11,19,WHITE);
        neon::text(titles[i],156,int(row.y)+9,23,on ? ink : WHITE);
    }
    if (cursor != old) audio.play(Cue::Hover);
    Rectangle minus{348,531,54,49}, plus{507,531,54,49};
    if (cursor != 1 && cursor != 5) {
        int change = ui.pad.x ? ui.pad.x : horizontal();
        if (click) change = over(plus) - over(minus);
        if (active && change) {
            bots = std::clamp(bots+change,1,config::maxBots);
            audio.play(Cue::Click);
        }
        DrawRectangleRounded({64,525,505,61},.2f,8,ink);
        neon::text("BOTS",84,545,22,accent);
        neon::text("Left / Right",173,548,17,muted);
        for (auto r : {minus,plus}) DrawRectangleRounded(r,.2f,8,over(r) ? accent : muted);
        neon::text("-",367,542,26,ink);
        neon::text("+",525,542,26,ink);
        neon::text(TextFormat("%d",bots),447,542,26,WHITE);
    } else neon::text(cursor==5 ? "Solo    /    Best ghost" : "Head-to-head    /    No bots",70,548,21,accent);
    neon::panel({604,135,620,450},neon::surface);
    neon::text("CONTROLS    /    AUTO THROTTLE",640,150,24,accent);
    keyTable(638,200);
    int pads = 0;
    for (int i=0;i<4;++i) pads+=IsGamepadAvailable(i);
    bool ready = cursor>=5 || cursor < 3 || pads >= cursor-2;
    const char* hint = cursor>=5 ? "Solo    /    Keyboard or first pad" : cursor < 3 ? "First pad: P1    /    Second pad: P2" :
                       "First pad: P3    /    Second pad: P4";
    neon::text(ready ? hint : "Connect another gamepad to start",628,537,19,ready ? muted : YELLOW);
    if (panelError) neon::text("Split-screen unavailable. Try solo or restart the game.",605,625,19,YELLOW);
    if (select && ready) {
        panelError = false;
        mode = cursor;
        round=0;
        std::fill_n(points,8,0);
        count = mode>=5 || mode == 0 ? 1 : std::max(2,mode);
        choosing = 0;
        go(Screen::CHARACTER_SELECT);
    }
}

void Keys::bind(int index,int key) {
    if (key==KEY_P || !(key==KEY_SPACE || key==KEY_COMMA || key==KEY_PERIOD || key==KEY_SLASH ||
        (key>=KEY_ZERO && key<=KEY_NINE) || (key>=KEY_A && key<=KEY_Z) ||
        key==KEY_ENTER || (key>=KEY_RIGHT && key<=KEY_UP) ||
        key==KEY_LEFT_SHIFT || key==KEY_RIGHT_SHIFT || key==KEY_LEFT_CONTROL || key==KEY_RIGHT_CONTROL)) return;
    for (int& other : code) {
        if (other==key) {
            std::swap(other,code[index]);
            return;
        }
    }
    code[index]=key;
}

std::string Keys::label(int index) const {
    switch (code[index]) {
    case KEY_SPACE: return "Space";
    case KEY_ENTER: return "Enter";
    case KEY_UP: return "Up";
    case KEY_DOWN: return "Down";
    case KEY_LEFT: return "Left";
    case KEY_RIGHT: return "Right";
    case KEY_LEFT_SHIFT: return "L Shift";
    case KEY_RIGHT_SHIFT: return "R Shift";
    case KEY_LEFT_CONTROL: return "L Ctrl";
    case KEY_RIGHT_CONTROL: return "R Ctrl";
    default: return std::string(1,char(code[index]));
    }
}

void Game::keyTable(int x,int y) {
    const char* names[]{"Left","Right","Powerup","Boost",
                        "Brake / drift","Dash left","Dash right","Assist"};
    const char* pad[]{"Stick X","Stick X","X","A","LT","LB","RB","Y"};
    neon::panel({float(x),float(y),548,287},Fade(ink,.94f));
    DrawRectangle(x+10,y+29,528,2,Fade(accent,.6f));
    neon::text("Action",x+12,y+6,18,accent);
    neon::text("P1",x+196,y+6,18,accent);
    neon::text("P2",x+311,y+6,18,accent);
    neon::text("Pad",x+428,y+6,18,accent);
    for (int i=0;i<8;++i) {
        int top=y+33+i*30;
        neon::text(names[i],x+12,top,20,muted);
        neon::text(pad[i],x+428,top,20,WHITE);
        for (int j=0;j<2;++j) {
            bool on=binding && i==keyRow && j==keyPlayer;
            int left=x+196+j*115;
            if (on) DrawRectangle(left-6,top-3,104,24,accent);
            neon::text(on && listening ? "..." : keys.label(i+2+(i>=5)+j*11).c_str(),left,top,20,on ? ink : WHITE);
        }
    }
}

void Game::hints(int player) const {
    int width=count==2 ? 640 : 1280;
    int size=count==2 ? 15 : 21;
    // Kept low so it never covers the road ahead.
    int top=count==2 ? 520 : 600;
    bool pad=players[player].pad>=0;
    int offset=player*11;
    auto key=[&](int i) { return keys.label(offset+i); };
    std::string first,second;
    if (player<2) {
        first="Steer "+key(2)+"/"+key(3)+"    Brake "+key(6);
        second="Item "+key(4)+"    Boost "+key(5)+"    Dash "+key(8)+"/"+key(9)+"    Assist "+key(10);
    }
    if (player>=2 || (pad && elapsed>=2.5)) {
        first="Left stick   Drive       LT   Brake       X   Item";
        second="A   Boost       LB/RB   Dash       Y   Assist";
    }
    int limit=width==640 ? 600 : 720;
    while (neon::width(first.c_str(),size)>limit || neon::width(second.c_str(),size)>limit) --size;
    int span=std::max(neon::width(first.c_str(),size),neon::width(second.c_str(),size))+32;
    neon::panel({float((width-span)/2),float(top-7),float(span),float(2*size+22)},ink);
    neon::text(first.c_str(),(width-neon::width(first.c_str(),size))/2,top,size,accent);
    neon::text(second.c_str(),(width-neon::width(second.c_str(),size))/2,top+size+7,size,WHITE);
}

void Game::keyMenu() {
    neon::paper(640,300);
    neon::panel({340,142,600,326},neon::surface);
    neon::title("KEYBOARD",640,54,54,WHITE);
    bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool back=ui.pad.back || IsKeyPressed(KEY_ESCAPE) || (click && over(backBox));
    if (back) {
        if (!listening) binding=false;
        listening=false;
        ui.pad.reset();
    } else if (listening) {
        int key=GetKeyPressed();
        if (key && !altDown() && key!=KEY_F11) {
            int index=keyRow+2+(keyRow>=5)+11*keyPlayer;
            keys.bind(index,key);
            listening=keys.code[index]!=key;
        }
    } else {
        keyRow=(keyRow+8+move()+ui.pad.y)%8;
        if (ui.pad.x || horizontal()) keyPlayer=1-keyPlayer;
        listening=ui.pad.accept || menuEnter();
        for (int i=0;i<16;++i) {
            if (click && over({556.f+115*(i/8),190.f+30*(i%8),110,27})) {
                keyRow=i%8;
                keyPlayer=i/8;
                listening=true;
            }
        }
        if (listening) while (GetKeyPressed()) {}
    }
    keyTable(366,160);
    center(listening ? "Press a key    /    Esc cancels" : "Arrows to choose    /    Enter or click to rebind",540,22,WHITE);
    center("Used keys swap places. P is reserved for pause.",584,19,muted);
    neon::panel(backBox,over(backBox)?accent:ink);
    neon::text("ESC   Back",84,645,21,over(backBox) ? ink : WHITE);
}
