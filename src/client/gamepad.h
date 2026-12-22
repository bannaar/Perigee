// PERIGEE gamepad mapping (pure logic, unit-tested) + SDL controller ABI.
// Elite-style pad: left stick pitch/roll, right stick yaw/vertical,
// triggers throttle, bumpers strafe, A boost, B FA, X target, Y dock/gear.
#pragma once
#include <algorithm>
#include <cmath>
namespace perigee {
inline double pad_deadzone(double v,double dz=0.12){
    if(std::abs(v)<dz) return 0;
    return std::copysign((std::abs(v)-dz)/(1-dz),v);
}
struct PadState{ // normalized -1..1 axes, 0..1 triggers
    double lx=0,ly=0,rx=0,ry=0,lt=0,rt=0;
    bool a=false,b=false,x=false,y=false,lb=false,rb=false,start=false,back=false;
    bool dpad_up=false,dpad_down=false,dpad_left=false,dpad_right=false;
};
struct PadInput{ double pitch=0,roll=0,yaw=0,strafe=0,vertical=0,throttle_delta=0; bool boost=false; };
inline PadInput map_pad(const PadState&p){
    PadInput o;
    o.roll=pad_deadzone(p.lx); o.pitch=-pad_deadzone(p.ly);
    o.yaw=pad_deadzone(p.rx); o.vertical=-pad_deadzone(p.ry);
    o.strafe=(p.rb?1:0)-(p.lb?1:0);
    o.throttle_delta=pad_deadzone(p.rt,0.05)-pad_deadzone(p.lt,0.05);
    o.boost=p.a;
    return o;
}
} // namespace perigee
#ifndef PERIGEE_NO_SDL_PAD
extern "C" {
struct SDL_GameController;
constexpr unsigned SDL_INIT_GAMECONTROLLER_PG=0x2000;
int SDL_NumJoysticks();
int SDL_IsGameController(int index);
SDL_GameController* SDL_GameControllerOpen(int index);
void SDL_GameControllerClose(SDL_GameController*);
short SDL_GameControllerGetAxis(SDL_GameController*,int axis);
unsigned char SDL_GameControllerGetButton(SDL_GameController*,int button);
const char* SDL_GameControllerName(SDL_GameController*);
}
namespace perigee {
struct Gamepad {
    SDL_GameController* pad=nullptr; const char* name=nullptr;
    bool init(){ int n=SDL_NumJoysticks();
        for(int i=0;i<n;i++) if(SDL_IsGameController(i)){ pad=SDL_GameControllerOpen(i); if(pad){name=SDL_GameControllerName(pad); return true;} }
        return false; }
    bool connected() const { return pad!=nullptr; }
    PadState poll() const { PadState p; if(!pad) return p;
        auto ax=[&](int i){ return SDL_GameControllerGetAxis(pad,i)/32767.0; };
        p.lx=ax(0); p.ly=ax(1); p.rx=ax(2); p.ry=ax(3); p.lt=ax(4); p.rt=ax(5);
        auto bt=[&](int i){ return SDL_GameControllerGetButton(pad,i)!=0; };
        p.a=bt(0); p.b=bt(1); p.x=bt(2); p.y=bt(3); p.back=bt(4); p.start=bt(6);
        p.lb=bt(9); p.rb=bt(10); p.dpad_up=bt(11); p.dpad_down=bt(12); p.dpad_left=bt(13); p.dpad_right=bt(14);
        return p; }
};
} // namespace perigee
#endif
