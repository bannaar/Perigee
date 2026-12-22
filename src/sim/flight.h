// PERIGEE Phase 0 flight sim: 6DOF, weak yaw, FA on/off, boost, pips,
// heat/fuel, docking state machine. Header-only, no SDL/GL, testable.
// Units: meters, m/s, seconds. Local frame, floating origin (Phase 0:
// station at origin area). Clean-room Elite-feel reimplementation.
#pragma once
#include <algorithm>
#include <cmath>

namespace perigee {

struct Vec3 {
    double x=0,y=0,z=0;
    Vec3 operator+(const Vec3&o) const { return {x+o.x,y+o.y,z+o.z}; }
    Vec3 operator-(const Vec3&o) const { return {x-o.x,y-o.y,z-o.z}; }
    Vec3 operator*(double s) const { return {x*s,y*s,z*s}; }
    double dot(const Vec3&o) const { return x*o.x+y*o.y+z*o.z; }
    Vec3 cross(const Vec3&o) const { return {y*o.z-z*o.y, z*o.x-x*o.z, x*o.y-y*o.x}; }
    double len() const { return std::sqrt(dot(*this)); }
    Vec3 norm() const { double l=len(); return l>1e-9?(*this)*(1.0/l):Vec3{0,0,-1}; }
};
struct Quat {
    double w=1,x=0,y=0,z=0;
    Quat operator*(const Quat&o) const {
        return {w*o.w-x*o.x-y*o.y-z*o.z, w*o.x+x*o.w+y*o.z-z*o.y,
                w*o.y-x*o.z+y*o.w+z*o.x, w*o.z+x*o.y-y*o.x+z*o.w};
    }
    Quat norm() const { double l=std::sqrt(w*w+x*x+y*y+z*z); return l>1e-12?Quat{w/l,x/l,y/l,z/l}:Quat{}; }
    Vec3 rotate(const Vec3&v) const {
        Vec3 q{x,y,z}; Vec3 t=q.cross(v)*2.0;
        return v + t*w + q.cross(t);
    }
    static Quat axis_angle(Vec3 axis,double rad){
        axis=axis.norm(); double s=std::sin(rad/2);
        return Quat{std::cos(rad/2),axis.x*s,axis.y*s,axis.z*s}.norm();
    }
};

struct Pips { // 6 pips total, half-pip steps, SYS/ENG/WEP
    double sys=2, eng=2, wep=2;
    void adjust(int which,int dir){ // dir +1/-1 half pip; steal from others
        double* p[3]={&sys,&eng,&wep};
        if(dir>0){
            if(*p[which]>=4) return;
            // steal from the largest other (Elite-like), prefer wep>sys>eng order skip self
            int order[3]={2,0,1}; bool took=false;
            for(int i:order){ if(i!=which && *p[i]>0){ *p[i]-=0.5; took=true; break; } }
            if(took) *p[which]+=0.5;
        } else {
            if(*p[which]<=0) return;
            *p[which]-=0.5;
            int order[3]={1,0,2};
            for(int i:order){ if(i!=which && *p[i]<4){ *p[i]+=0.5; break; } }
        }
        sys=std::clamp(sys,0.0,4.0); eng=std::clamp(eng,0.0,4.0); wep=std::clamp(wep,0.0,4.0);
    }
    double total() const { return sys+eng+wep; }
};

struct Input {
    double pitch=0, roll=0;      // mouse -1..1
    double yaw=0;                // A/D -1..1 (weak)
    double strafe=0, vertical=0; // Q/E, R/F
    bool boost=false;
};

enum class DockState { Free, Requested, Granted, Inside, Docked, Denied };

struct Ship {
    Vec3 pos{0,0,1800};          // start 2.6km from station, facing -Z toward it
    Vec3 vel{0,0,0};
    Quat ori{};                  // identity faces -Z
    Vec3 angvel{0,0,0};          // body rates rad/s (pitch x, yaw y, roll z)
    double throttle=0;           // -1..1 persistent
    bool fa_on=true;
    bool gear=false;
    Pips pips;
    double heat=0.12;            // 0..1
    double fuel=1.0;             // fraction
    double shield=1.0, hull=1.0;
    double boost_cap=1.0;        // ENG capacitor fraction
    double mass_t=42;            // tonnes, Aster starter; inertia scales response
    double boost_ramp=0;         // boost inertia 0..1 spool
    bool boosting=false;
    DockState dock=DockState::Free;
    double dock_timer=0;
    int pad=7;

    // Aster starter (Sidewinder-class) tuning
    static constexpr double kMaxSpeed=280;      // m/s forward
    static constexpr double kMaxReverse=90;
    static constexpr double kBoostSpeed=430;
    static constexpr double kPitchRate=0.85;    // rad/s at blue zone
    static constexpr double kRollRate=1.9;
    static constexpr double kYawRate=0.16;      // WEAK yaw, sacred
    Vec3 forward() const { return ori.rotate({0,0,-1}); }
    Vec3 right() const { return ori.rotate({1,0,0}); }
    Vec3 up() const { return ori.rotate({0,1,0}); }
    double speed() const { return vel.len(); }
    double forward_speed() const { return vel.dot(forward()); }
    // Blue zone: 40-70% throttle = optimal turn
    double turn_factor() const {
        double t=std::abs(throttle);
        double blue = (t>=0.4&&t<=0.7)?1.0:0.55+0.45*std::exp(-std::pow((t-0.55)/0.35,2));
        return blue * (0.8+0.1*pips.eng);
    }
    void step(double dt,const Input& in){
        dt=std::clamp(dt,0.0,0.1);
        // Rotation: target rates, FA damps toward target; FA-off keeps momentum
        double tf=turn_factor()*(fa_on?1.0:1.25);
        Vec3 target{in.pitch*kPitchRate*tf, in.yaw*kYawRate*tf, in.roll*kRollRate*tf};
        // Angular inertia + dampening: FA-on critically damped toward target
        // (time constant grows with mass), FA-off torque-limited, no damping.
        double inertia = std::sqrt(mass_t/42.0);
        if(fa_on){
            double tau=0.16*inertia; // s
            double k=1.0-std::exp(-dt/tau);
            angvel = angvel + (target-angvel)*k;
        } else {
            double torque=2.6/inertia; // rad/s^2 max angular accel
            // Only axes with input get torque; others persist (Newtonian)
            Vec3 tgt{std::abs(in.pitch)>0.01?target.x:angvel.x,
                     std::abs(in.yaw)>0.01?target.y:angvel.y,
                     std::abs(in.roll)>0.01?target.z:angvel.z};
            Vec3 delta=tgt-angvel;
            double dl=delta.len(), maxd=torque*dt;
            if(dl>1e-9) angvel = angvel + delta*(std::min(1.0,maxd/dl));
            // no input => rates persist exactly (true Newtonian)
        }
        Quat dq = Quat::axis_angle({1,0,0},angvel.x*dt)
                * Quat::axis_angle({0,1,0},angvel.y*dt)
                * Quat::axis_angle({0,0,1},angvel.z*dt);
        ori=(ori*dq).norm();
        // Boost
        boosting=false;
        if(in.boost && boost_cap>0.25 && throttle>0){
            boosting=true; boost_cap-=dt*0.40; heat+=dt*0.10;
        }
        boost_cap=std::clamp(boost_cap+dt*(0.03+0.035*pips.eng),0.0,1.0);
        // Thrust with inertia: accel curves main >> lateral > vertical.
        // Boost spools with inertia instead of snapping.
        boost_ramp = std::clamp(boost_ramp + (boosting? dt*2.2 : -dt*1.4), 0.0, 1.0);
        double inertia2 = std::sqrt(mass_t/42.0);
        double a_main=62.0/inertia2*(0.8+0.1*pips.eng)*(1.0+1.5*boost_ramp);
        double a_lat=30.0/inertia2, a_vert=25.0/inertia2, a_rev=34.0/inertia2;
        double maxf = kMaxSpeed*(0.75+0.125*pips.eng) + boost_ramp*(kBoostSpeed-kMaxSpeed);
        if(fa_on){
            // Velocity damping toward commanded velocity; lateral/vertical
            // commanded speeds weaker than main (Elite thruster hierarchy).
            Vec3 desired = forward()*(throttle>=0? throttle*maxf : throttle*kMaxReverse)
                         + right()*(in.strafe*85) + up()*(in.vertical*72);
            // accel-limited approach: cannot exceed thruster accel per axis mix
            Vec3 dv=desired-vel; double dl=dv.len();
            double amax=a_main*(boosting?1.6:1.0);
            if(dl>1e-9) vel = vel + dv*(std::min(1.0,amax*dt/dl));
        } else {
            Vec3 thrust = forward()*((throttle>=0?throttle*a_main:throttle*a_rev))
                        + right()*(in.strafe*a_lat) + up()*(in.vertical*a_vert);
            vel = vel + thrust*dt;
            if(vel.len()>kBoostSpeed*1.4) vel=vel.norm()*(kBoostSpeed*1.4);
        }
        pos = pos + vel*dt;
        heat=std::clamp(heat + dt*(0.02*std::abs(throttle)-0.05), 0.04, 1.0);
        fuel=std::clamp(fuel - dt*0.00008*(1+std::abs(throttle)), 0.0, 1.0);
        if(dock_timer>0) dock_timer-=dt;
    }
};

// Station geometry (local frame): rotating ring station, axis = Z.
// Mailslot on +Z face, interior bay, pad inside.
struct Station {
    Vec3 pos{0,0,0};
    double radius=420;        // ring radius m
    double slot_w=150, slot_h=78; // mailslot opening
    double slot_z=300;        // slot plane z
    double bay_depth=260;     // interior extends to z=slot_z-bay_depth
    Vec3 pad_pos{0,-120,120};
    double rot=0;             // rotation about Z (visual + correction)
    double rot_rate=0.05;     // rad/s
    double dist(const Vec3&p) const { return (p-pos).len(); }
    bool in_slot_corridor(const Vec3&p) const {
        Vec3 d=p-pos;
        return std::abs(d.x)<slot_w/2 && std::abs(d.y)<slot_h/2 && d.z>slot_z-bay_depth && d.z<slot_z+160;
    }
    bool inside_bay(const Vec3&p) const {
        Vec3 d=p-pos;
        return d.z<slot_z && d.z>slot_z-bay_depth && std::abs(d.x)<260 && std::abs(d.y)<220;
    }
    // crude collision: station body sphere minus slot corridor / bay
    bool collides(const Vec3&p) const {
        if(in_slot_corridor(p)||inside_bay(p)) return false;
        return dist(p)<radius*0.92;
    }
};

inline DockState request_docking(Ship& s,const Station& st){
    if(s.dock==DockState::Docked) return s.dock;
    if(st.dist(s.pos)>7500){ s.dock=DockState::Denied; return s.dock; }
    s.dock=DockState::Granted; s.dock_timer=600; s.pad=7;
    return s.dock;
}
// Returns true on touchdown. Landing: gear down, near pad, slow, inside.
inline bool try_land(Ship& s,const Station& st){
    if(s.dock!=DockState::Granted && s.dock!=DockState::Inside) return false;
    if(!s.gear) return false;
    if((s.pos-st.pad_pos).len()<55 && s.speed()<22 && st.inside_bay(s.pos)){
        s.dock=DockState::Docked; s.vel={0,0,0}; s.throttle=0;
        s.pos=st.pad_pos+Vec3{0,14,0};
        return true;
    }
    return false;
}
inline void update_dock_state(Ship& s,const Station& st){
    if(s.dock==DockState::Granted && st.inside_bay(s.pos)) s.dock=DockState::Inside;
    if(s.dock==DockState::Inside && !st.inside_bay(s.pos) && s.pos.z>st.slot_z) s.dock=DockState::Granted;
}

} // namespace perigee
