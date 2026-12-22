#include "../src/sim/flight.h"
#include "../src/sim/galaxy.h"
#define PERIGEE_NO_SDL_PAD
#include "../src/client/gamepad.h"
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
    assert(b.speed()>250);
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
    // Galaxy determinism + bubble + travel
    auto b1=generate_bubble(), b2=generate_bubble();
    assert(b1.size()==50); assert(b1[0].name=="Cinder"&&b1[0].has_station);
    for(int i=0;i<50;i++){ assert(b1[i].name==b2[i].name&&b1[i].x==b2[i].x&&b1[i].planets==b2[i].planets); }
    int inhabited=0; for(auto&x:b1) inhabited+=x.inhabited; assert(inhabited>=30);
    auto d1=deep_star(100,0,-50,3), d2=deep_star(100,0,-50,3);
    assert(d1.exists==d2.exists&&d1.catalogue==d2.catalogue);
    Fsd fsd; assert(can_jump(fsd,10)); assert(!can_jump(fsd,20));
    assert(supercruise_cap_c(1000)>supercruise_cap_c(10));
    assert(supercruise_cap_c(0.01)<0.001);
    // Inertia/dampening physics
    { Ship a; a.throttle=1; Input i{}; for(int k=0;k<60;k++)a.step(1.0/60,i);
      double v1=a.speed(); assert(v1>20&&v1<90); // accel-limited, not snap to 280
      for(int k=0;k<600;k++)a.step(1.0/60,i);
      assert(a.speed()>240); }
    { Ship heavy; heavy.mass_t=420; heavy.throttle=1; Input i{};
      Ship light; light.throttle=1;
      for(int k=0;k<120;k++){heavy.step(1.0/60,i);light.step(1.0/60,i);}
      assert(heavy.speed()<light.speed()*0.75); } // mass inertia
    { Ship d; d.vel={100,0,0}; d.throttle=0; Input i{}; // FA-on damping kills drift
      for(int k=0;k<600;k++)d.step(1.0/60,i);
      assert(d.speed()<5); }
    { Ship d; d.fa_on=false; d.vel={100,0,0}; d.angvel={0.5,0,0}; Input i{};
      for(int k=0;k<600;k++)d.step(1.0/60,i);
      assert(std::abs(d.speed()-100)<1); assert(std::abs(d.angvel.x-0.5)<0.01); } // true Newtonian
    { Ship l; l.throttle=0; Input i{}; i.strafe=1; for(int k=0;k<600;k++)l.step(1.0/60,i);
      assert(l.speed()>60&&l.speed()<100); } // lateral weaker than main
    { Ship b; b.throttle=1; Input i{}; i.boost=true; b.step(1.0/60,i);
      assert(b.boost_ramp<0.1); for(int k=0;k<120;k++)b.step(1.0/60,i); assert(b.boost_ramp>0.9); }
    { PadState p; assert(map_pad(p).pitch==0); p.lx=0.05; assert(map_pad(p).roll==0); // deadzone
      p.lx=1; p.ly=-1; p.rt=1; p.a=true; auto m=map_pad(p);
      assert(m.roll>0.99&&m.pitch>0.99&&m.throttle_delta>0.9&&m.boost); }
    std::printf("all flight+galaxy+physics+pad tests passed\n");
    return 0;
}
