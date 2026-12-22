#include "../src/sim/flight.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace perigee;
int main(){
    // Weak yaw: yaw rate << pitch << roll
    assert(Ship::kYawRate < Ship::kPitchRate*0.3);
    assert(Ship::kPitchRate < Ship::kRollRate);
    // Pips total conserved, caps respected
    Pips p; for(int i=0;i<20;i++){ p.adjust(1,1); assert(std::abs(p.total()-6)<1e-9); assert(p.eng<=4); }
    for(int i=0;i<20;i++){ p.adjust(1,-1); assert(std::abs(p.total()-6)<1e-9); assert(p.eng>=0); }
    // FA-on throttle accelerates forward, blue zone turns best
    Ship s; s.throttle=0.55; Input in{};
    double bf=s.turn_factor(); s.throttle=0; double zf=s.turn_factor(); s.throttle=0.55;
    assert(bf>zf);
    for(int i=0;i<600;i++) s.step(1.0/60,in);
    assert(s.forward_speed()>100); assert(s.pos.z<2600);
    // Boost faster + drains cap
    Ship b; b.throttle=1; Input bi{}; bi.boost=true;
    for(int i=0;i<600;i++) b.step(1.0/60,bi);
    assert(b.speed()>300);
    // FA-off drift: velocity persists after throttle zero
    Ship f; f.fa_on=false; f.throttle=1;
    for(int i=0;i<300;i++) f.step(1.0/60,in);
    double v1=f.speed(); f.throttle=0;
    for(int i=0;i<300;i++) f.step(1.0/60,in);
    assert(f.speed()>v1*0.85);
    // Pitch rotates nose
    Ship r; r.throttle=0.55; Input pi{}; pi.pitch=1;
    for(int i=0;i<120;i++) r.step(1.0/60,pi);
    assert(std::abs(r.forward().y)>0.3);
    // Docking: denied far, granted near, slot corridor no collide, land
    Station st; Ship d; d.pos={0,0,9000};
    assert(request_docking(d,st)==DockState::Denied);
    d.pos={0,0,2600}; assert(request_docking(d,st)==DockState::Granted);
    assert(st.in_slot_corridor({0,0,320})); assert(!st.collides({0,0,320}));
    assert(st.collides({300,0,0}));
    d.pos=st.pad_pos+Vec3{0,20,0}; d.vel={0,-2,0}; d.gear=true; d.dock=DockState::Inside;
    assert(try_land(d,st)); assert(d.dock==DockState::Docked);
    // Fuel/heat bounded
    Ship h; h.throttle=1; Input hi{}; hi.boost=true;
    for(int i=0;i<10000;i++){ h.step(1.0/60,hi); assert(h.heat<=1&&h.fuel>=0); }
    std::printf("all flight tests passed\n");
    return 0;
}
