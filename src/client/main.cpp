// PERIGEE v0.0.0.10 client: cockpit + HUD + weak-yaw flight + docking.
// C++17/SDL2/OpenGL cel, HD3000-safe, minimal ABI (platform.h).
// Controls (Elite standard): mouse pitch/roll, A/D yaw, Q/E strafe,
// R/F vertical, W/S throttle, X zero, Tab boost, Z FA, arrows pips,
// G gear, N request docking, T target, V external, F1 help, F10 settings.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "../sim/flight.h"
#include "../sim/galaxy.h"
#include "platform.h"
#include "gamepad.h"

using namespace perigee;
namespace {
#include "font.h"
#include "audio.h"

struct Col{float r,g,b;};
namespace pal{ // HELION UI palette: deep space/teal/amber
constexpr Col kHud{1.0f,0.62f,0.18f};      // amber HUD primary
constexpr Col kHudDim{0.65f,0.40f,0.14f};
constexpr Col kTeal{0.25f,0.85f,0.80f};
constexpr Col kText{0.93f,0.96f,0.98f};
constexpr Col kMuted{0.62f,0.70f,0.80f};
constexpr Col kDanger{1.0f,0.35f,0.28f};
constexpr Col kGood{0.45f,0.90f,0.55f};
constexpr Col kPanel{0.04f,0.06f,0.09f};
constexpr Col kBorder{0.45f,0.58f,0.70f};
}
void setc(Col c,float a=1){ glColor4f(c.r,c.g,c.b,a); }
void quad2(float x,float y,float w,float h){ glBegin(GL_QUADS); glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h); glEnd(); }
void line2(float x1,float y1,float x2,float y2){ glBegin(GL_LINES); glVertex2f(x1,y1);glVertex2f(x2,y2); glEnd(); }
void panel(float x,float y,float w,float h,float a=0.82f){
    setc(pal::kPanel,a); quad2(x,y,w,h);
    setc(pal::kBorder,0.9f); glLineWidth(1);
    glBegin(GL_LINE_LOOP); glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h); glEnd();
}
std::string fmt(const char* f,double v){ char b[128]; std::snprintf(b,sizeof b,f,v); return b; }

// ---- 3D cel helpers ----
Vec3 g_sun_dir = Vec3{0.45,0.35,-0.82}.norm();
void face(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Col base,float emissive=0){
    Vec3 n=(b-a).cross(c-a).norm();
    double diff=std::max(0.0,n.dot(g_sun_dir));
    double band = diff>0.75?1.0:diff>0.45?0.78:diff>0.2?0.58:0.42; // cel bands, readable floor
    float k=float(band+emissive);
    glColor3f(std::min(1.0f,base.r*k),std::min(1.0f,base.g*k),std::min(1.0f,base.b*k));
    glBegin(GL_QUADS);
    glVertex3f(a.x,a.y,a.z);glVertex3f(b.x,b.y,b.z);glVertex3f(c.x,c.y,c.z);glVertex3f(d.x,d.y,d.z);
    glEnd();
    // dark edge
    glColor3f(base.r*0.25f,base.g*0.25f,base.b*0.25f); glLineWidth(1);
    glBegin(GL_LINE_LOOP);
    glVertex3f(a.x,a.y,a.z);glVertex3f(b.x,b.y,b.z);glVertex3f(c.x,c.y,c.z);glVertex3f(d.x,d.y,d.z);
    glEnd();
}
void box(Vec3 c,Vec3 s,Col col,float em=0){ // axis-aligned box center/size
    double x=s.x/2,y=s.y/2,z=s.z/2;
    Vec3 v[8]={{c.x-x,c.y-y,c.z-z},{c.x+x,c.y-y,c.z-z},{c.x+x,c.y+y,c.z-z},{c.x-x,c.y+y,c.z-z},
               {c.x-x,c.y-y,c.z+z},{c.x+x,c.y-y,c.z+z},{c.x+x,c.y+y,c.z+z},{c.x-x,c.y+y,c.z+z}};
    face(v[4],v[5],v[6],v[7],col,em); face(v[1],v[0],v[3],v[2],col,em);
    face(v[5],v[1],v[2],v[6],col,em); face(v[0],v[4],v[7],v[3],col,em);
    face(v[7],v[6],v[2],v[3],col,em); face(v[0],v[1],v[5],v[4],col,em);
}
// Lofted hull section: superellipse-ish octagon rings along Z
void loft(const std::vector<std::pair<double,double>>& rings,double w,double h,Col col,Col accent){
    // rings: (z, scale)
    auto pt=[&](int i,double z,double sc){
        double a=i*3.14159265/4+0.3927;
        return Vec3{std::cos(a)*w*sc, std::sin(a)*h*sc, z};
    };
    for(size_t r=0;r+1<rings.size();r++){
        for(int i=0;i<8;i++){
            Col c=(i==2||i==6)?accent:col;
            face(pt(i,rings[r].first,rings[r].second),pt(i+1,rings[r].first,rings[r].second),
                 pt(i+1,rings[r+1].first,rings[r+1].second),pt(i,rings[r+1].first,rings[r+1].second),c);
        }
    }
}
// Aster starter ship (white/orange, blue canopy/engine) at origin facing -Z, ~14m
void draw_aster(double t,bool gear){
    Col white{0.88f,0.90f,0.92f}, orange{0.95f,0.45f,0.12f}, dark{0.22f,0.25f,0.30f};
    loft({{-9,0.25},{-6,0.75},{-1,1.0},{4,0.95},{7,0.8}},3.2,2.0,white,orange);
    // canopy
    loft({{-6.5,0.4},{-4.5,0.75},{-2,0.6}},1.5,1.1,Col{0.15f,0.45f,0.85f},Col{0.3f,0.7f,1.0f});
    glPushMatrix(); glTranslatef(0,1.2f,0);
    loft({{-6.5,0.4},{-4.5,0.75},{-2,0.6}},1.5,0.9,Col{0.15f,0.45f,0.85f},Col{0.3f,0.7f,1.0f});
    glPopMatrix();
    // swept wings
    for(int s=-1;s<=1;s+=2){
        face({s*2.5,-0.4,-1},{s*9.0,-0.7,4.5},{s*9.5,-0.7,6},{s*2.5,-0.4,5},white);
        face({s*9.0,-0.7,4.5},{s*9.5,-0.7,6},{s*9.5,-0.2,6},{s*9.0,-0.2,4.5},orange);
        box({s*3.4,-1.2,5.5},{1.6,1.6,3.5},dark); // engine pods
        box({s*3.4,-1.2,7.4},{1.2,1.2,0.3},Col{0.3f,0.65f,1.0f},0.9f);
    }
    box({0,1.9,3.5},{0.4,2.2,3.0},orange); // tail fin
    if(gear){ for(int s=-1;s<=1;s+=2) box({s*2.2,-3.0,1},{0.35,2.4,0.35},dark);
              box({0,-2.8,-5},{0.35,2.0,0.35},dark); }
    (void)t;
}
void draw_station(const Station& st,double t){
    Col steel{0.55f,0.62f,0.70f}, dark{0.30f,0.35f,0.42f}, warm{1.0f,0.75f,0.40f};
    glPushMatrix();
    glRotatef(float(st.rot*57.2958),0,0,1);
    // ring: 24 segments
    for(int i=0;i<24;i++){
        double a=i*6.28318/24, a2=(i+1)*6.28318/24;
        Vec3 p1{std::cos(a)*st.radius,std::sin(a)*st.radius,-60},p2{std::cos(a2)*st.radius,std::sin(a2)*st.radius,-60};
        Vec3 p3{std::cos(a2)*st.radius,std::sin(a2)*st.radius,60},p4{std::cos(a)*st.radius,std::sin(a)*st.radius,60};
        face(p1,p2,p3,p4,i%6==0?dark:steel);
        // habitat pods + warm windows
        if(i%3==0){
            Vec3 c{std::cos(a+0.13)*(st.radius+40),std::sin(a+0.13)*(st.radius+40),0};
            box(c,{70,50,90},i%6==0?Col{0.75f,0.55f,0.30f}:steel);
            box(c+Vec3{0,0,48},{50,8,4},warm,0.8f);
        }
        // spokes
        if(i%6==0){
            Vec3 c{std::cos(a)*st.radius/2,std::sin(a)*st.radius/2,-90};
            box(c,{std::abs(std::cos(a))*st.radius+30,std::abs(std::sin(a))*st.radius+30,36},dark);
        }
    }
    glPopMatrix();
    // hub cylinder-ish (loft along Z) + mailslot face (non-rotating frame for gameplay clarity)
    (void)steel;
    // mailslot frame: 4 slabs around opening at slot_z, red/green lights
    double W=300,H=250,sw=st.slot_w,sh=st.slot_h;
    box({-(sw/2+(W-sw)/4),0,st.slot_z},{(W-sw)/2,H,24},dark);
    box({ (sw/2+(W-sw)/4),0,st.slot_z},{(W-sw)/2,H,24},dark);
    box({0, (sh/2+(H-sh)/4),st.slot_z},{sw,(H-sh)/2,24},dark);
    box({0,-(sh/2+(H-sh)/4),st.slot_z},{sw,(H-sh)/2,24},dark);
    bool blink=std::fmod(t,1.2)<0.7;
    box({-sw/2-8,0,st.slot_z+14},{8,sh,6},Col{1,0.2f,0.15f},blink?1.2f:0.3f);   // red left
    box({ sw/2+8,0,st.slot_z+14},{8,sh,6},Col{0.2f,1,0.35f},blink?1.2f:0.3f);  // green right
    // approach guide lights
    for(int i=1;i<=4;i++) box({0,-sh/2-14,st.slot_z+i*90},{10,5,10},Col{0.3f,0.8f,1.0f},0.9f);
    // interior bay: walls, pad, hologram ring
    box({0,-150,120},{520,10,300},Col{0.42f,0.48f,0.56f}); box({0,170,120},{520,10,300},Col{0.36f,0.42f,0.50f});
    box({-265,0,120},{10,330,300},Col{0.38f,0.44f,0.52f}); box({265,0,120},{10,330,300},Col{0.38f,0.44f,0.52f});
    box({0,0,-30},{530,340,10},Col{0.20f,0.24f,0.30f});
    box(st.pad_pos,{110,6,110},Col{0.95f,0.65f,0.20f},0.7f);
    box(st.pad_pos+Vec3{0,5,0},{70,2,70},Col{0.25f,0.30f,0.38f});
    for(int i=0;i<16;i++){ double a=i*6.28318/16;
        box(st.pad_pos+Vec3{std::cos(a)*52,10+4*std::sin(t*2+i),std::sin(a)*52},{6,6,6},pal::kTeal,1.0f); }
}
struct Rock{Vec3 p;double s;int seed;};
std::vector<Rock> g_rocks;
void draw_rock(const Rock& r){
    glPushMatrix(); glTranslatef(r.p.x,r.p.y,r.p.z); glRotatef(r.seed*37,0.3f,1,0.2f);
    Col brown{0.52f,0.40f,0.28f}, vein{0.95f,0.62f,0.20f};
    loft({{-r.s,0.3},{-r.s*0.4,1.0},{r.s*0.3,0.85},{r.s,0.35}},r.s*0.8,r.s*0.7,brown,vein);
    glPopMatrix();
}

constexpr const char* kVersion="0.0.0.10";
struct Game {
    Ship ship; Station station;
    double t=0; int W=1366,H=768;
    bool help=false, settings=false, external=false, quit=false, galaxymap=false;
    bool systemmap=false, title=false; std::vector<StarSystem> bubble=generate_bubble(); int cur_system=0, sel_system=1;
    std::string status="Request docking (N) within 7.5 km. F1 help.";
    std::string target="Cinder Ring Station";
    double mouse_x=0,mouse_y=0; bool mouse_captured=false;
    Audio audio; bool audio_on=true; Gamepad pad; PadState pad_prev; bool hardpoints=false, lights=false, scoop=false;
    enum class Travel{Normal,Charging,Supercruise,Interdicted} travel=Travel::Normal;
    double charge_t=0, sc_dist_ls=420, sc_speed_c=0; std::string sc_dest="Cinder Ring Station";
    double escape_x=0,escape_y=0,interdict_t=0; int sc_dest_idx=0;
    long credits=10000; int cargo_ore=0, cargo_cap=8; long data_value=2500;
    int mission_state=0; //0 none 1 accepted delivery 2 done
    double pirate_hp=1, pirate_shield=1; Vec3 pirate_pos{900,140,500}; bool pirate_alive=true;
    double fire_cd=0; std::string ship_name="ASTER STARTER"; int fsd_grade=1;
    float shake=0; double ext_dist=42; int target_idx=0; double warn_t=0;
    // traffic NPCs: simple orbiting ships
    struct Npc{double a,r,h,sp;}; std::vector<Npc> npcs{{0,900,120,0.02},{2.4,1200,-80,0.015},{4.2,700,260,0.025}};
};
Game g;

void project_setup(){
    glViewport(0,0,g.W,g.H);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    double asp=double(g.W)/g.H, f=0.62+(g.ship.boosting?0.10:0); // ~62deg vertical-ish
    glFrustum(-f*asp,f*asp,-f,f,0.5,30000);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}
// camera = ship orientation inverse; external pulls back
void camera_setup(){
    Quat q=g.ship.ori;
    // rotation matrix from quat (inverse = transpose)
    double w=q.w,x=-q.x,y=-q.y,z=-q.z;
    double m[16]={1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0,
                  2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,
                  2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0, 0,0,0,1};
    // column-major for GL: transpose of row-major above
    double cm[16]; for(int i=0;i<4;i++)for(int j=0;j<4;j++)cm[j*4+i]=m[i*4+j];
    if(g.external) glTranslatef(0,-6,-float(g.ext_dist));
    if(g.shake>0) glTranslatef(float(std::sin(g.t*47)*0.12*g.shake),float(std::cos(g.t*53)*0.12*g.shake),0);
    glMultMatrixd(cm);
    Vec3 p=g.ship.pos;
    glTranslatef(float(-p.x),float(-p.y),float(-p.z));
}
void draw_sky(){
    // Directional sky: drawn relative to camera position, fixed directions.
    glDisable(GL_DEPTH_TEST);
    glPushMatrix();
    Vec3 p=g.ship.pos; glTranslatef(float(p.x),float(p.y),float(p.z));
    // stars deterministic
    glPointSize(2); glBegin(GL_POINTS);
    for(int i=0;i<900;i++){
        unsigned h=i*2654435761u; double a=(h%6283)/1000.0, e=((h>>8)%3141)/1000.0-1.57;
        Vec3 d{std::cos(e)*std::cos(a),std::sin(e),std::cos(e)*std::sin(a)};
        float b=0.35f+((h>>16)%60)/100.0f; glColor3f(b,b,b*1.05f);
        glVertex3f(d.x*9000,d.y*9000,d.z*9000);
    }
    glEnd();
    // nebula fans
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int k=0;k<3;k++){
        Vec3 d=Vec3{-0.5+k*0.45,0.25-k*0.18,-0.8}.norm()*8500;
        Col c=k==0?Col{0.10f,0.35f,0.40f}:k==1?Col{0.30f,0.16f,0.38f}:Col{0.38f,0.22f,0.10f};
        for(int i=0;i<24;i++){ double a=i*6.28318/24,a2=(i+1)*6.28318/24;
            glBegin(GL_TRIANGLES);
            glColor4f(c.r,c.g,c.b,0.20f); glVertex3f(d.x,d.y,d.z);
            glColor4f(c.r,c.g,c.b,0.0f);
            glVertex3f(d.x+std::cos(a)*2600,d.y+std::sin(a)*1500,d.z);
            glVertex3f(d.x+std::cos(a2)*2600,d.y+std::sin(a2)*1500,d.z);
            glEnd(); }
    }
    // planet directional (banded disc) + sun
    Vec3 pd=Vec3{-0.62,0.28,-0.73}.norm()*8200;
    for(int band=0;band<7;band++){
        double y0=-900+band*260, y1=y0+260;
        double w0=std::sqrt(std::max(0.0,950*950-y0*y0)), w1=std::sqrt(std::max(0.0,950*950-y1*y1));
        Col c=band%2?Col{0.20f,0.42f,0.62f}:Col{0.32f,0.55f,0.72f};
        glColor4f(c.r,c.g,c.b,0.95f);
        glBegin(GL_QUADS);
        glVertex3f(pd.x-w0,pd.y+y0,pd.z);glVertex3f(pd.x+w0,pd.y+y0,pd.z);
        glVertex3f(pd.x+w1,pd.y+y1,pd.z);glVertex3f(pd.x-w1,pd.y+y1,pd.z);
        glEnd();
    }
    Vec3 sd=g_sun_dir*8600;
    for(int i=0;i<24;i++){ double a=i*6.28318/24,a2=(i+1)*6.28318/24;
        glBegin(GL_TRIANGLES);
        glColor4f(1,0.85f,0.55f,0.95f); glVertex3f(sd.x,sd.y,sd.z);
        glColor4f(1,0.6f,0.25f,0.0f);
        glVertex3f(sd.x+std::cos(a)*900,sd.y+std::sin(a)*900,sd.z);
        glVertex3f(sd.x+std::cos(a2)*900,sd.y+std::sin(a2)*900,sd.z);
        glEnd(); }
    glDisable(GL_BLEND);
    glPopMatrix();
    glEnable(GL_DEPTH_TEST);
}
void draw_world(){
    draw_sky();
    draw_station(g.station,g.t);
    for(auto&r:g_rocks) draw_rock(r);
    for(auto&n:g.npcs){
        Vec3 p{std::cos(n.a+g.t*n.sp)*n.r,n.h,std::sin(n.a+g.t*n.sp)*n.r+600};
        glPushMatrix(); glTranslatef(p.x,p.y,p.z); glRotatef(float(-(n.a+g.t*n.sp)*57.3),0,1,0);
        draw_aster(g.t,false); glPopMatrix();
    }
    if(g.pirate_alive){ glPushMatrix(); glTranslatef(g.pirate_pos.x,g.pirate_pos.y,g.pirate_pos.z);
        glRotatef(float(g.t*20),0,1,0); draw_aster(g.t,false); glPopMatrix(); }
    if(g.external){
        glPushMatrix(); Vec3 p=g.ship.pos; glTranslatef(p.x,p.y,p.z);
        Quat q=g.ship.ori; double ang=2*std::acos(std::clamp(q.w,-1.0,1.0))*57.2958;
        double s=std::sqrt(std::max(1e-9,1-q.w*q.w));
        if(ang>0.01) glRotatef(float(ang),float(q.x/s),float(q.y/s),float(q.z/s));
        draw_aster(g.t,g.ship.gear); glPopMatrix();
        // engine trail ribbon
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        Vec3 back=p-g.ship.forward()*(18+g.ship.speed()*0.08*(g.ship.boosting?2.2:1));
        glBegin(GL_TRIANGLES); glColor4f(0.35f,0.7f,1,0.55f);
        glVertex3f(p.x,p.y-1,p.z); glColor4f(0.35f,0.7f,1,0);
        glVertex3f(back.x-2,back.y,back.z); glVertex3f(back.x+2,back.y,back.z); glEnd();
        glDisable(GL_BLEND);
    }
}
// ---- HUD ----
void hud_text(float x,float y,float sc,const std::string&s,Col c=pal::kHud){ setc(c); draw_text(x,y,sc,s); }
void draw_hud(){
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,g.W,g.H,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    float cx=g.W/2.0f, cy=g.H/2.0f;
    Ship& s=g.ship;
    if(s.dock==DockState::Docked){
        panel(cx-340,90,680,520);
        hud_text(cx-300,120,3.2f,"DOCKED - "+g.bubble[g.cur_system].station,pal::kText);
        hud_text(cx-300,175,1.6f,"Pad 7  -  Aster starter ship",pal::kMuted);
        std::string r0="REPAIR / REFUEL / RESTOCK   [1]  "+std::to_string(g.credits)+" CR";
        std::string r1="MARKET sell ore ("+std::to_string(g.cargo_ore)+"t)        [2]";
        std::string r2="OUTFITTING FSD grade "+std::to_string(g.fsd_grade)+" upgrade  [3] 8000CR";
        std::string r3="SHIPYARD Aster Raptor 42000CR [4]";
        std::string r4=g.mission_state==1?"MISSION deliver data - complete [5]":"MISSIONS delivery 6500CR       [5]";
        std::string r5="CARTOGRAPHICS sell "+std::to_string(g.data_value)+"CR      [6]";
        const char* rows[]={r0.c_str(),r1.c_str(),r2.c_str(),r3.c_str(),r4.c_str(),r5.c_str(),"LAUNCH                      [U]"};
        for(int i=0;i<7;i++){ panel(cx-300,215+i*48,600,38,0.6f);
            hud_text(cx-280,225+i*48,1.7f,rows[i],i==0||i==6?pal::kHud:pal::kMuted); }
        hud_text(cx-300,565,1.4f,g.status,pal::kTeal);
        glDisable(GL_BLEND); return;
    }
    // canopy frame
    setc(Col{0.10f,0.13f,0.17f},0.92f);
    quad2(0,g.H-104,g.W,104); quad2(0,0,54,g.H); quad2(g.W-54,0,54,g.H);
    setc(pal::kHudDim,0.8f); glLineWidth(2);
    line2(54,g.H-104,g.W-54,g.H-104); line2(54,0,54,g.H); line2(g.W-54,0,g.W-54,g.H);
    // reticle + mouse widget
    setc(pal::kHud); glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<24;i++){double a=i*6.28318/24; glVertex2f(cx+std::cos(a)*16,cy+std::sin(a)*16);} glEnd();
    line2(cx-30,cy,cx-18,cy); line2(cx+18,cy,cx+30,cy); line2(cx,cy-30,cx,cy-18); line2(cx,cy+18,cx,cy+30);
    float mx=cx+float(g.mouse_x)*180, my=cy+float(g.mouse_y)*140;
    setc(pal::kTeal); glBegin(GL_LINE_LOOP);
    glVertex2f(mx,my-9);glVertex2f(mx+7,my+6);glVertex2f(mx-7,my+6); glEnd();
    // compass: station direction dot
    Vec3 to=(g.station.pos-s.pos).norm();
    double fx=to.dot(s.right()), fy=to.dot(s.up()), fz=to.dot(s.forward());
    setc(pal::kHudDim); glBegin(GL_LINE_LOOP);
    for(int i=0;i<24;i++){double a=i*6.28318/24; glVertex2f(cx+std::cos(a)*34,cy-92+std::sin(a)*34);} glEnd();
    setc(fz>0?pal::kGood:pal::kDanger);
    quad2(cx+float(fx)*30-4,cy-92-float(fy)*30-4,8,8);
    // radar disc bottom-center
    float rx=cx, ry=g.H-72, rr=80;
    setc(Col{0.05f,0.10f,0.12f},0.95f);
    glBegin(GL_TRIANGLES);
    for(int i=0;i<36;i++){double a=i*6.28318/36,a2=(i+1)*6.28318/36;
        glVertex2f(rx,ry);glVertex2f(rx+std::cos(a)*rr,ry+std::sin(a)*rr*0.62f);
        glVertex2f(rx+std::cos(a2)*rr,ry+std::sin(a2)*rr*0.62f);} glEnd();
    setc(pal::kHudDim); glLineWidth(1);
    for(float fr:{0.35f,0.7f,1.0f}){ glBegin(GL_LINE_LOOP);
        for(int i=0;i<36;i++){double a=i*6.28318/36; glVertex2f(rx+std::cos(a)*rr*fr,ry+std::sin(a)*rr*0.62f*fr);} glEnd(); }
    line2(rx-rr,ry,rx+rr,ry); line2(rx,ry-rr*0.62f,rx,ry+rr*0.62f);
    auto blip=[&](Vec3 wp,Col c){
        Vec3 d=wp-s.pos; double range=4000;
        double bx=d.dot(s.right())/range, by=d.dot(s.forward())/range, bz=d.dot(s.up())/range;
        double l=std::sqrt(bx*bx+by*by); if(l>1){bx/=l;by/=l;}
        float px=rx+float(bx)*rr, py=ry-float(by)*rr*0.62f;
        setc(c,0.7f); line2(px,py,px,py-float(std::clamp(bz,-1.0,1.0))*22);
        setc(c); quad2(px-3,py-float(std::clamp(bz,-1.0,1.0))*22-3,6,6);
    };
    blip(g.station.pos,pal::kTeal);
    for(auto&n:g.npcs) blip({std::cos(n.a+g.t*n.sp)*n.r,n.h,std::sin(n.a+g.t*n.sp)*n.r+600},pal::kGood);
    for(size_t i=0;i<g_rocks.size()&&i<8;i++) blip(g_rocks[i].p,pal::kMuted);
    setc(pal::kText); quad2(rx-2,ry-2,4,4);
    hud_text(rx-24,ry+rr*0.62f+6,1.1f,"RADAR",pal::kMuted);
    // speed + throttle/blue zone right of radar
    float sx=cx+110, sy=g.H-150;
    hud_text(sx,sy,1.5f,fmt("%.0f M/S",s.speed()),pal::kText);
    // throttle bar vertical with blue zone
    float bx=sx+10,by=sy+28,bh=86;
    setc(Col{0.12f,0.16f,0.22f}); quad2(bx,by,16,bh);
    setc(pal::kTeal,0.85f); quad2(bx,by+bh*(1-0.85f),16,bh*0.15f); // blue zone approx top-mid
    float tp=float((s.throttle+1)/2);
    setc(pal::kHud); quad2(bx-3,by+bh*(1-tp)-2,22,4);
    hud_text(bx+24,by+30,1.2f,"THR",pal::kMuted);
    hud_text(bx+24,by+52,1.2f,s.fa_on?"FA ON":"FA OFF",s.fa_on?pal::kGood:pal::kDanger);
    if(g.hardpoints) hud_text(bx+24,by+96,1.2f,"HARDPOINTS",pal::kDanger);
    if(g.lights) hud_text(cx-190,g.H-60,1.2f,"LIGHTS",pal::kHud);
    if(g.scoop) hud_text(cx-190,g.H-38,1.2f,"SCOOP",pal::kTeal);
    if(s.boosting) hud_text(bx+24,by+74,1.3f,"BOOST",pal::kHud);
    // heat left of radar
    float hx=cx-190,hy=g.H-150;
    hud_text(hx,hy,1.3f,"HEAT",pal::kMuted);
    setc(Col{0.12f,0.16f,0.22f}); quad2(hx,hy+24,90,12);
    setc(s.heat>0.8?pal::kDanger:pal::kHud); quad2(hx,hy+24,90*float(s.heat),12);
    hud_text(hx,hy+46,1.2f,fmt("FUEL %.0f%%",s.fuel*100),pal::kMuted);
    hud_text(hx,hy+68,1.2f,s.gear?"GEAR DOWN":"GEAR UP",s.gear?pal::kGood:pal::kMuted);
    // right: ship status + pips
    float px=g.W-300,py=g.H-300;
    panel(px,py,240,170,0.72f);
    hud_text(px+14,py+12,1.6f,g.ship_name,pal::kText);
    hud_text(px+14,py+38,1.3f,fmt("SHIELD %.0f%%",s.shield*100),pal::kTeal);
    setc(Col{0.12f,0.16f,0.22f}); quad2(px+14,py+60,200,10);
    setc(pal::kTeal); quad2(px+14,py+60,200*float(s.shield),10);
    hud_text(px+14,py+78,1.3f,fmt("HULL %.0f%%",s.hull*100)+"  "+std::to_string(g.credits)+"CR ORE "+std::to_string(g.cargo_ore),pal::kHud);
    const char* names[3]={"SYS","ENG","WEP"}; double pv[3]={s.pips.sys,s.pips.eng,s.pips.wep};
    for(int i=0;i<3;i++){
        float yy=py+104+i*22;
        hud_text(px+14,yy,1.3f,names[i],pal::kMuted);
        for(int k=0;k<4;k++){ setc(k<pv[i]?pal::kHud:Col{0.20f,0.24f,0.30f});
            quad2(px+64+k*26,yy+2,20,10); }
    }
    // left: target panel
    panel(70,g.H-300,270,150,0.72f);
    hud_text(84,g.H-288,1.6f,"TARGET",pal::kMuted);
    hud_text(84,g.H-262,1.7f,g.target,pal::kText);
    double d=g.station.dist(s.pos);
    hud_text(84,g.H-232,1.5f,d>1000?fmt("%.2f KM",d/1000):fmt("%.0f M",d),pal::kTeal);
    const char* ds=s.dock==DockState::Granted?"DOCKING GRANTED - PAD 7":
                   s.dock==DockState::Inside?"INSIDE - LAND ON PAD 7":
                   s.dock==DockState::Denied?"DOCKING DENIED - TOO FAR":"NO DOCKING REQUEST";
    hud_text(84,g.H-206,1.3f,ds,s.dock==DockState::Granted||s.dock==DockState::Inside?pal::kGood:pal::kMuted);
    hud_text(84,g.H-182,1.2f,"N REQUEST DOCKING  T TARGET",pal::kMuted);
    // comms/info top
    panel(70,24,430,64,0.65f);
    hud_text(84,34,1.3f,"COMMS",pal::kMuted);
    hud_text(84,56,1.35f,g.status,pal::kTeal);
    panel(g.W-430,24,360,64,0.65f);
    hud_text(g.W-416,34,1.3f,"INFO",pal::kMuted);
    hud_text(g.W-416,56,1.35f,s.dock==DockState::Inside?"LANDING GEAR G - TOUCH DOWN SLOW":
             d<7500?"STATION IN DOCKING RANGE":"APPROACH STATION",pal::kHud);
    hud_text(g.W-150,96,1.2f,std::string("v")+kVersion,pal::kMuted);
    if(d<3000 && s.speed()>100) hud_text(cx-110,120,1.8f,"SPEEDING - 100 M/S LIMIT",pal::kDanger);
    if(s.dock==DockState::Inside){
        Vec3 dp=g.station.pad_pos-s.pos;
        hud_text(cx-150,148,1.5f,fmt("PAD %.0f M",dp.len())+(s.gear?"  GEAR OK":"  GEAR UP - PRESS G"),s.gear?pal::kGood:pal::kDanger);
        if(s.speed()>22) hud_text(cx-120,174,1.5f,"TOO FAST TO LAND",pal::kDanger);
    }
    if(g.travel==Game::Travel::Charging) hud_text(cx-160,120,2.0f,fmt("FSD CHARGING %.0f%%",(1-g.charge_t/4)*100),pal::kHud);
    if(g.travel==Game::Travel::Supercruise||g.travel==Game::Travel::Interdicted){
        panel(cx-320,96,640,86,0.85f);
        hud_text(cx-290,110,1.9f,(g.travel==Game::Travel::Interdicted?"INTERDICTION - FOLLOW ESCAPE VECTOR":"SUPERCRUISE - "+g.sc_dest),g.travel==Game::Travel::Interdicted?pal::kDanger:pal::kTeal);
        hud_text(cx-290,142,1.5f,fmt("%.1f LS  ",g.sc_dist_ls)+fmt("%.2f C  ETA ",g.sc_speed_c)+fmt("%.0f S  J DROP",g.sc_dist_ls/std::max(0.001,g.sc_speed_c)),pal::kText);
        if(g.travel==Game::Travel::Interdicted){
            setc(pal::kGood); glBegin(GL_LINE_LOOP);
            for(int i=0;i<24;i++){double a=i*6.28318/24; glVertex2f(cx+float(g.escape_x)*220+std::cos(a)*36,cy+float(g.escape_y)*160+std::sin(a)*36);} glEnd();
        }
    }
    if(g.title){
        panel(cx-420,90,840,520,0.92f);
        hud_text(cx-360,140,5.0f,"PERIGEE",pal::kText);
        hud_text(cx-360,215,1.7f,"Internal codename - v"+std::string(kVersion),pal::kHud);
        hud_text(cx-360,275,1.6f,"Cockpit flight - supercruise - galaxy bubble",pal::kTeal);
        hud_text(cx-360,330,1.6f,"Click / Enter to fly    F1 controls    M galaxy map",pal::kText);
        hud_text(cx-360,380,1.4f,"Gamepad supported. Weak yaw is sacred.",pal::kMuted);
        glDisable(GL_BLEND); return;
    }
    if(g.systemmap){
        panel(60,50,g.W-120,g.H-100,0.96f);
        auto&sys=g.bubble[g.cur_system];
        hud_text(90,72,2.6f,"SYSTEM MAP - "+sys.name,pal::kText);
        hud_text(90,108,1.3f,std::string("Star ")+sys.star_class+"  "+sys.economy+"  "+sys.faction+"  B close  H honk",pal::kMuted);
        float cxm=g.W/2-180, cym=g.H/2+30;
        setc(pal::kHud); quad2(cxm-14,cym-14,28,28); hud_text(cxm-30,cym+24,1.2f,sys.name+" star",pal::kHud);
        const char* pc[]={"Rocky","Metal-rich","Gas giant","Ice","Water","Earth-like","Ammonia","High metal"};
        for(int i=0;i<sys.planets;i++){
            float r=70+i*38; setc(pal::kHudDim,0.5f); glBegin(GL_LINE_LOOP);
            for(int k=0;k<48;k++){double a=k*6.28318/48; glVertex2f(cxm+std::cos(a)*r,cym+std::sin(a)*r*0.72f);} glEnd();
            double a=i*2.4+sys.id; float px=cxm+std::cos(a)*r, py=cym+std::sin(a)*r*0.72f;
            Col c=i%3==0?Col{0.35f,0.6f,0.9f}:i%3==1?Col{0.8f,0.6f,0.35f}:Col{0.6f,0.85f,0.8f};
            setc(c); quad2(px-7,py-7,14,14);
            hud_text(px+11,py-6,1.05f,sys.name+" "+char('A'+i)+" "+pc[(i+sys.id)%8],c);
        }
        if(sys.has_station) hud_text(90,g.H-110,1.4f,"Station: "+sys.station+"   Belts: "+std::to_string(sys.belts),pal::kTeal);
        glDisable(GL_BLEND); return;
    }
    if(g.galaxymap){
        panel(60,50,g.W-120,g.H-100,0.96f);
        hud_text(90,72,2.6f,"GALAXY MAP - HUMAN BUBBLE (50 SYSTEMS)",pal::kText);
        hud_text(90,108,1.3f,"Click system to select. J jump (FSD 12 LY). M close. Deep: billions procedural.",pal::kMuted);
        float mx0=110,my0=150,mw=g.W-560,mh=g.H-260;
        for(auto&sys:g.bubble){
            float px=mx0+float((sys.x+45)/90)*mw, py=my0+float((sys.z+45)/90)*mh;
            Col c=sys.id==g.cur_system?pal::kGood:sys.id==g.sel_system?pal::kHud:sys.inhabited?pal::kTeal:pal::kMuted;
            double dd=sys.dist(g.bubble[g.cur_system]);
            if(sys.id!=g.cur_system && dd<=12){ setc(pal::kHudDim,0.35f);
                float cx0=mx0+float((g.bubble[g.cur_system].x+45)/90)*mw, cy0=my0+float((g.bubble[g.cur_system].z+45)/90)*mh;
                line2(cx0,cy0,px,py); }
            setc(c); quad2(px-3,py-3,6,6);
            if(sys.id==g.cur_system||sys.id==g.sel_system||sys.population>3000000)
                hud_text(px+7,py-6,1.05f,sys.name,c);
        }
        auto&sel=g.bubble[g.sel_system]; float ix=g.W-430;
        panel(ix,150,340,360,0.9f);
        hud_text(ix+16,166,2.0f,sel.name,pal::kText);
        hud_text(ix+16,202,1.4f,std::string("Star class ")+sel.star_class+"  Planets "+std::to_string(sel.planets),pal::kMuted);
        hud_text(ix+16,232,1.4f,sel.inhabited?sel.economy+" - "+sel.faction:"Uninhabited",pal::kTeal);
        hud_text(ix+16,262,1.4f,sel.has_station?sel.station:"No station",pal::kText);
        hud_text(ix+16,292,1.4f,fmt("Distance %.1f LY",sel.dist(g.bubble[g.cur_system])),pal::kHud);
        hud_text(ix+16,322,1.4f,fmt("Security %.0f%%",sel.security*100),pal::kMuted);
        hud_text(ix+16,352,1.4f,sel.dist(g.bubble[g.cur_system])<=12?"IN FSD RANGE - J TO JUMP":"OUT OF FSD RANGE (12 LY)",sel.dist(g.bubble[g.cur_system])<=12?pal::kGood:pal::kDanger);
        glDisable(GL_BLEND); return;
    }
    if(g.help){
        panel(cx-360,50,720,620,0.94f);
        hud_text(cx-320,92,2.6f,"PERIGEE - CONTROLS (F1)",pal::kText);
        const char* lines[]={
         "Mouse          pitch / roll (weak yaw is sacred)",
         "A / D          yaw left / right (slow, by design)",
         "Q / E          strafe        R / F   up / down",
         "W / S          throttle      X       zero throttle",
         "Tab            boost         Z       flight assist on/off",
         "Arrow keys     pips SYS/ENG/WEP (up/down SYS, l/r ENG/WEP)",
         "G gear   N request docking   T target   V external view",
         "F10 settings   F9 mute       Esc quit / release mouse",
         "",
         "Dock: N within 7.5km, green light right, thread the",
         "mailslot, gear down, land slow on Pad 7 hologram.",
         "Blue zone (40-70% throttle) = best turn rate.",
         "Wheel: external zoom. Rotational correction in bay.",
         "U hardpoints  L lights  Home cargo scoop  M galaxy map  J jump",
         "Gamepad: sticks fly, triggers throttle, A boost B FA X target",
         "         Y gear, bumpers strafe, dpad pips, start help."};
        for(int i=0;i<16;i++) hud_text(cx-320,140+i*36,1.55f,lines[i],pal::kText);
    }
    if(g.settings){
        panel(cx-280,140,560,380,0.94f);
        hud_text(cx-240,165,2.4f,"SETTINGS (F10)",pal::kText);
        hud_text(cx-240,220,1.6f,std::string("Audio: ")+(g.audio.muted?"MUTED (F9)":"ON (F9)"),pal::kText);
        hud_text(cx-240,260,1.6f,fmt("Text size: %.0f%%  (+/-)",g_font_scale*100),pal::kText);
        hud_text(cx-240,300,1.6f,"Mouse: pitch/roll widget, deadzone 6%",pal::kText);
        hud_text(cx-240,340,1.6f,"Remapping: Phase 1 (Elite scheme fixed)",pal::kMuted);
        hud_text(cx-240,380,1.6f,"Window: 1366x768 target, resizable",pal::kMuted);
        hud_text(cx-240,420,1.6f,g.pad.connected()?std::string("Gamepad: ")+(g.pad.name?g.pad.name:"connected"):"Gamepad: none detected (plug in, restart)",pal::kText);
    }
    glDisable(GL_BLEND);
}
void render(){
    glClearColor(0.015f,0.025f,0.045f,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    project_setup(); glEnable(GL_DEPTH_TEST);
    camera_setup(); draw_world();
    draw_hud();
}
void setup_view(const std::string& v){
    g.ship=Ship{}; g.t=12;
    if(v=="station"){ g.ship.pos={500,180,1500}; }
    else if(v=="mailslot"){ g.ship.pos={0,0,760}; g.ship.dock=DockState::Granted; g.status="Docking granted. Green light right."; }
    else if(v=="pad"){ g.ship.pos={0,-30,230}; g.ship.ori=Quat::axis_angle({1,0,0},-0.55); g.ship.dock=DockState::Inside; g.ship.gear=true; g.status="Inside. Land on Pad 7."; }
    else if(v=="external"){ g.external=true; g.ship.pos={0,0,900}; g.ship.throttle=0.55; }
    else if(v=="docked"){ g.ship.dock=DockState::Docked; g.status="Welcome to Cinder Ring."; }
    else if(v=="help"){ g.help=true; }
    else if(v=="settings"){ g.settings=true; }
    else if(v=="title"){ g.title=true; }
    else if(v=="systemmap"){ g.systemmap=true; }
    else if(v=="combat"){ g.hardpoints=true; g.pirate_pos={120,40,700}; g.status="Pirate contact - Space fire"; }
    else if(v=="supercruise"){ g.travel=Game::Travel::Supercruise; g.sc_dist_ls=318; g.sc_speed_c=12.4; g.ship.throttle=0.7; }
    else if(v=="galaxymap"){ g.galaxymap=true; }
    else if(v=="hud"){ g.ship.throttle=0.55; g.ship.pips.eng=3; g.ship.pips.wep=1; }
    // cockpit default
}
bool write_ppm(const char* path){
    std::vector<unsigned char> px(g.W*g.H*3);
    glFinish(); glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,g.W,g.H,GL_RGB,GL_UNSIGNED_BYTE,px.data());
    FILE* f=std::fopen(path,"wb"); if(!f) return false;
    std::fprintf(f,"P6\n%d %d\n255\n",g.W,g.H);
    for(int y=g.H-1;y>=0;y--) std::fwrite(&px[y*g.W*3],1,g.W*3,f);
    std::fclose(f); return true;
}
} // namespace
int main(int argc,char** argv){
    std::string shot,view="cockpit"; bool smoke=false;
    for(int i=1;i<argc;i++){
        if(!std::strcmp(argv[i],"--screenshot")&&i+1<argc) shot=argv[++i];
        else if(!std::strcmp(argv[i],"--screenshot-view")&&i+1<argc) view=argv[++i];
        else if(!std::strcmp(argv[i],"--width")&&i+1<argc) g.W=std::atoi(argv[++i]);
        else if(!std::strcmp(argv[i],"--height")&&i+1<argc) g.H=std::atoi(argv[++i]);
        else if(!std::strcmp(argv[i],"--smoke")) smoke=true;
        else if(!std::strcmp(argv[i],"--no-audio")) g.audio_on=false;
    }
    // rocks belt offset from station
    for(int i=0;i<26;i++){ unsigned h=i*40503u;
        g_rocks.push_back({{1500.0+double(i%6)*260-650, double(int(h>>8)%600-300), -900.0+double(i/6)*420}, 26.0+double(h%40), i}); }
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER_PG|(g.audio_on?SDL_INIT_AUDIO:0))!=0){ std::fprintf(stderr,"SDL: %s\n",SDL_GetError()); return 1; }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_Window* win=SDL_CreateWindow("PERIGEE (codename)",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,g.W,g.H,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if(!win){ std::fprintf(stderr,"window: %s\n",SDL_GetError()); return 1; }
    SDL_GLContext ctx=SDL_GL_CreateContext(win); (void)ctx;
    if(g.audio_on&&shot.empty()&&!smoke) g.audio.init();
    if(shot.empty()&&!smoke&&g.pad.init()) g.status=std::string("Gamepad connected: ")+(g.pad.name?g.pad.name:"controller");
    setup_view(view); if(shot.empty()&&!smoke&&view=="cockpit") g.title=true;
    if(!shot.empty()||smoke){
        for(int i=0;i<5;i++){ g.t+=1.0/60; g.station.rot+=g.station.rot_rate/60; render(); }
        if(!shot.empty()&&!write_ppm(shot.c_str())) return 1;
        std::printf("perigee %s ok\n",smoke?"smoke":"screenshot");
        return 0;
    }
    bool keys[512]={};
    unsigned last=SDL_GetTicks();
    while(!g.quit){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT_EVENT) g.quit=true;
            else if(e.type==SDL_KEYDOWN_EVENT){
                int sc=e.key.scancode; if(sc<512) keys[sc]=true;
                if(sc==SC_ESCAPE){ if(g.title) g.title=false; else g.quit=true; }
                else if(sc==40) g.title=false; // Enter
                else if(sc==SC_F1) g.help=!g.help;
                else if(sc==58+9) g.settings=!g.settings; // F10
                else if(sc==58+8){ g.audio.muted=!g.audio.muted; } // F9
                else if(sc==SC_Z){ g.ship.fa_on=!g.ship.fa_on; g.status=g.ship.fa_on?"Flight assist ON":"Flight assist OFF"; g.audio.tone(g.ship.fa_on?660:440); }
                else if(sc==SC_G){ g.ship.gear=!g.ship.gear; g.status=g.ship.gear?"Landing gear deployed":"Landing gear retracted"; g.audio.tone(520); }
                else if(sc==SC_V){ g.external=!g.external; }
                else if(sc==SC_M){ g.galaxymap=!g.galaxymap; }
                else if(sc==SC_B){ g.systemmap=!g.systemmap; }
                else if(sc==SC_H){ long gain=800+g.bubble[g.cur_system].planets*350; g.data_value+=gain;
                    g.status="Discovery honk: "+std::to_string(g.bubble[g.cur_system].planets)+" bodies, data +"+std::to_string(gain)+" CR"; g.audio.tone(440); }
                else if(sc==62){ FILE* f=std::fopen("perigee_save.txt","w");
                    if(f){ std::fprintf(f,"%ld %d %ld %d %d %d %.3f %.3f\n",g.credits,g.cargo_ore,g.data_value,g.cur_system,g.mission_state,g.fsd_grade,g.ship.fuel,g.ship.hull); std::fclose(f); g.status="Saved (F5). F8 load."; } }
                else if(sc==65){ FILE* f=std::fopen("perigee_save.txt","r");
                    if(f){ if(std::fscanf(f,"%ld %d %ld %d %d %d %lf %lf",&g.credits,&g.cargo_ore,&g.data_value,&g.cur_system,&g.mission_state,&g.fsd_grade,&g.ship.fuel,&g.ship.hull)==8) g.status="Loaded save."; std::fclose(f);} else g.status="No save found."; }
                else if(sc==SC_J){
                    double dd=g.bubble[g.sel_system].dist(g.bubble[g.cur_system]);
                    Fsd fsd; fsd.fuel=g.ship.fuel;
                    if(g.galaxymap && can_jump(fsd,dd)){
                        g.ship.fuel-=jump_fuel_cost(fsd,dd); g.cur_system=g.sel_system;
                        g.target=g.bubble[g.cur_system].station.empty()?"No station":g.bubble[g.cur_system].station;
                        g.status="Hyperspace jump complete: "+g.bubble[g.cur_system].name;
                        g.ship.pos={0,0,1800}; g.ship.vel={0,0,0}; g.galaxymap=false; g.audio.tone(330);
                    } else if(g.travel==Game::Travel::Normal){
                        if(g.ship.dock==DockState::Docked||g.station.inside_bay(g.ship.pos)) g.status="Mass locked - clear the station first.";
                        else { g.travel=Game::Travel::Charging; g.charge_t=4; g.status="FSD charging..."; g.audio.tone(220); }
                    } else if(g.travel==Game::Travel::Supercruise){
                        g.travel=Game::Travel::Normal; g.ship.pos={0,0,1800}; g.ship.vel={0,0,0};
                        g.status="Dropped from supercruise at "+g.sc_dest; g.audio.tone(550);
                    }
                }
                else if(sc==SC_X){ g.ship.throttle=0; }
                else if(sc==SC_N){
                    auto r=request_docking(g.ship,g.station);
                    g.status=r==DockState::Granted?"Docking granted. Pad 7. Green light right.":"Docking denied: within 7.5 km required.";
                    g.audio.tone(r==DockState::Granted?880:220);
                }
                else if(sc==SC_T){ g.target_idx=(g.target_idx+1)%4;
                    g.target=g.target_idx==0?"Cinder Ring Station":"Traffic Contact "+std::to_string(g.target_idx);
                    g.audio.tone(740); }
                else if(sc==SC_UP) g.ship.pips.adjust(0,1);
                else if(sc==SC_DOWN) g.ship.pips.adjust(0,-1);
                else if(sc==SC_LEFT) g.ship.pips.adjust(1,1);
                else if(sc==SC_RIGHT) g.ship.pips.adjust(2,1);
                else if(sc==SC_Y){ const char* d[]={"Cinder Ring Station","Ferrite Belt","Cinder Prime","Nav Beacon"};
                    const double dists[]={420,680,1250,180}; g.sc_dest_idx=(g.sc_dest_idx+1)%4;
                    g.sc_dest=d[g.sc_dest_idx]; g.sc_dist_ls=dists[g.sc_dest_idx];
                    g.status="Supercruise destination: "+g.sc_dest; }
                else if(sc==SC_L){ g.lights=!g.lights; g.status=g.lights?"Lights on":"Lights off"; }
                else if(sc==SC_HOME){ g.scoop=!g.scoop; g.status=g.scoop?"Cargo scoop deployed":"Cargo scoop retracted"; }
                else if(sc==SC_U&&g.ship.dock!=DockState::Docked){ g.hardpoints=!g.hardpoints; g.status=g.hardpoints?"Hardpoints deployed":"Hardpoints retracted"; g.audio.tone(480); }
                else if(sc==SC_U&&g.ship.dock==DockState::Docked){
                    g.ship.dock=DockState::Inside; g.ship.pos={0,-60,180}; g.ship.vel={0,0,40};
                    g.status="Launch. Exit through mailslot, green right.";
                }
                else if(sc>=31&&sc<=35&&g.ship.dock==DockState::Docked){
                    if(sc==31){ long pay=g.cargo_ore*420; g.credits+=pay; g.status="Sold ore for "+std::to_string(pay)+" CR"; g.cargo_ore=0; }
                    if(sc==32){ if(g.credits>=8000&&g.fsd_grade<3){g.credits-=8000;g.fsd_grade++;g.status="FSD upgraded grade "+std::to_string(g.fsd_grade);} else g.status="Cannot upgrade FSD"; }
                    if(sc==33){ if(g.credits>=42000){g.credits-=42000;g.ship_name="ASTER RAPTOR";g.ship.mass_t=38;g.status="Raptor purchased and boarded";} else g.status="Raptor needs 42000 CR"; }
                    if(sc==34){ if(g.mission_state==0){g.mission_state=1;g.status="Mission accepted: deliver data, return and complete";} else if(g.mission_state==1){g.mission_state=2;g.credits+=6500;g.status="Mission complete +6500 CR";} }
                    if(sc==35){ g.credits+=g.data_value; g.status="Cartographics sold +"+std::to_string(g.data_value)+" CR"; g.data_value=0; }
                    g.audio.tone(880);
                }
                else if(sc==30){ // '1' repair/refuel docked
                    if(g.ship.dock==DockState::Docked){ g.ship.hull=1;g.ship.shield=1;g.ship.fuel=1;g.ship.heat=0.1;g.status="Repaired, refuelled, restocked."; }
                }
            }
            else if(e.type==SDL_KEYUP_EVENT){ int sc=e.key.scancode; if(sc<512) keys[sc]=false; }
            else if(e.type==0x401 && g.galaxymap){ // mouse button down
                float mx0=110,my0=150,mw=g.W-560,mh=g.H-260; double best=1e9;
                for(auto&sys:g.bubble){ float px=mx0+float((sys.x+45)/90)*mw, py=my0+float((sys.z+45)/90)*mh;
                    double dd=(px-e.button.x)*(px-e.button.x)+(py-e.button.y)*(py-e.button.y);
                    if(dd<best){best=dd; g.sel_system=sys.id;} }
            }
            else if(e.type==SDL_MOUSEWHEEL_EVENT){ g.ext_dist=std::clamp(g.ext_dist-e.wheel.y*6,18.0,140.0); }
            else if(e.type==SDL_MOUSEMOTION_EVENT){
                g.mouse_x=std::clamp((e.motion.x-g.W/2.0)/(g.W/2.0),-1.0,1.0);
                g.mouse_y=std::clamp((e.motion.y-g.H/2.0)/(g.H/2.0),-1.0,1.0);
                if(std::abs(g.mouse_x)<0.06) g.mouse_x=0;
                if(std::abs(g.mouse_y)<0.06) g.mouse_y=0;
            }
        }
        unsigned now=SDL_GetTicks(); double dt=std::min(0.05,(now-last)/1000.0); last=now;
        if(dt<=0) dt=1.0/60;
        g.t+=dt; g.station.rot+=g.station.rot_rate*dt;
        if(g.travel==Game::Travel::Charging){ g.charge_t-=dt; g.ship.heat=std::min(1.0,g.ship.heat+dt*0.05);
            if(g.charge_t<=0){ g.travel=Game::Travel::Supercruise; g.status="Supercruise engaged - Y destination, J drop"; g.audio.tone(880); } }
        if(g.travel==Game::Travel::Supercruise||g.travel==Game::Travel::Interdicted){
            double cap=supercruise_cap_c(g.sc_dist_ls);
            double want=std::max(0.001,cap*std::clamp(g.ship.throttle,0.1,1.0));
            g.sc_speed_c += (want-g.sc_speed_c)*std::min(1.0,dt*0.7);
            g.sc_dist_ls=std::max(0.0,g.sc_dist_ls-g.sc_speed_c*dt);
            if(g.travel==Game::Travel::Supercruise && g.sc_dist_ls<300 && g.sc_dist_ls>200 && std::fmod(g.t,37.0)<dt){
                g.travel=Game::Travel::Interdicted; g.interdict_t=9; g.escape_x=0.4; g.escape_y=-0.3;
                g.status="Interdiction! Follow escape vector or submit (throttle zero)."; g.audio.tone(180); }
            if(g.travel==Game::Travel::Interdicted){
                g.interdict_t-=dt; g.escape_x=std::sin(g.t*0.7)*0.55; g.escape_y=std::cos(g.t*0.53)*0.45;
                bool on=std::abs(g.mouse_x-g.escape_x)<0.28&&std::abs(g.mouse_y-g.escape_y)<0.28;
                if(on) g.interdict_t-=dt*1.6;
                if(g.ship.throttle<0.05){ g.travel=Game::Travel::Normal; g.status="Submitted to interdiction - pirate on scanner!"; }
                else if(g.interdict_t<=0){ g.travel=Game::Travel::Supercruise; g.status="Evaded interdiction."; g.audio.tone(990); }
            }
            if(g.sc_dist_ls<=0.5){ g.travel=Game::Travel::Normal; g.ship.pos={0,0,1800}; g.ship.vel={0,0,0};
                g.status="Safe disengage at "+g.sc_dest; g.audio.tone(770); }
        }
        if(g.ship.dock!=DockState::Docked){
            Input in;
            in.pitch=-g.mouse_y; in.roll=g.mouse_x;
            in.yaw=(keys[SC_D]?1:0)-(keys[SC_A]?1:0);
            in.strafe=(keys[SC_E]?1:0)-(keys[SC_Q]?1:0);
            in.vertical=(keys[SC_R]?1:0)-(keys[SC_F]?1:0);
            if(keys[SC_W]) g.ship.throttle=std::min(1.0,g.ship.throttle+dt*0.7);
            if(keys[SC_S]) g.ship.throttle=std::max(-1.0,g.ship.throttle-dt*0.7);
            in.boost=keys[SC_TAB];
            if(g.pad.connected()){
                PadState ps=g.pad.poll(); PadInput pi=map_pad(ps);
                if(std::abs(pi.pitch)>0.01) in.pitch=pi.pitch;
                if(std::abs(pi.roll)>0.01) in.roll=pi.roll;
                if(std::abs(pi.yaw)>0.01) in.yaw=pi.yaw;
                if(pi.strafe) in.strafe=pi.strafe;
                if(std::abs(pi.vertical)>0.01) in.vertical=pi.vertical;
                g.ship.throttle=std::clamp(g.ship.throttle+pi.throttle_delta*dt*0.9,-1.0,1.0);
                in.boost=in.boost||pi.boost;
                auto edge=[&](bool now,bool prev){return now&&!prev;};
                if(edge(ps.b,g.pad_prev.b)){ g.ship.fa_on=!g.ship.fa_on; g.status=g.ship.fa_on?"Flight assist ON":"Flight assist OFF"; }
                if(edge(ps.x,g.pad_prev.x)){ g.target_idx=(g.target_idx+1)%4; g.target=g.target_idx==0?"Cinder Ring Station":"Traffic Contact "+std::to_string(g.target_idx); }
                if(edge(ps.y,g.pad_prev.y)){ g.ship.gear=!g.ship.gear; g.status=g.ship.gear?"Landing gear deployed":"Landing gear retracted"; }
                if(edge(ps.start,g.pad_prev.start)) g.help=!g.help;
                if(edge(ps.dpad_up,g.pad_prev.dpad_up)) g.ship.pips.adjust(0,1);
                if(edge(ps.dpad_down,g.pad_prev.dpad_down)) g.ship.pips.adjust(0,-1);
                if(edge(ps.dpad_left,g.pad_prev.dpad_left)) g.ship.pips.adjust(1,1);
                if(edge(ps.dpad_right,g.pad_prev.dpad_right)) g.ship.pips.adjust(2,1);
                g.pad_prev=ps;
            }
            g.fire_cd-=dt;
            if(keys[SC_SPACE]&&g.hardpoints&&g.fire_cd<=0){
                g.fire_cd=0.28; g.audio.tone(1400);
                double pd=(g.pirate_pos-g.ship.pos).len();
                if(g.pirate_alive&&pd<2600&&g.ship.forward().dot((g.pirate_pos-g.ship.pos).norm())>0.92){
                    if(g.pirate_shield>0) g.pirate_shield=std::max(0.0,g.pirate_shield-0.16);
                    else g.pirate_hp=std::max(0.0,g.pirate_hp-0.12);
                    g.status="Hit pirate - shield "+std::to_string(int(g.pirate_shield*100))+"% hull "+std::to_string(int(g.pirate_hp*100))+"%";
                    if(g.pirate_hp<=0){ g.pirate_alive=false; g.credits+=8500; g.status="Pirate destroyed. Bounty +8500 CR"; }
                } else if(!g_rocks.empty()&&(g_rocks[0].p-g.ship.pos).len()<900){
                    if(g.cargo_ore<g.cargo_cap){ g.cargo_ore++; g.status="Mining: ferrite ore "+std::to_string(g.cargo_ore)+"/"+std::to_string(g.cargo_cap); }
                    else g.status="Cargo hold full";
                }
            }
            // pirate AI: approach + fire
            if(g.pirate_alive){ Vec3 to=g.ship.pos-g.pirate_pos; double pd=to.len();
                if(pd>420) g.pirate_pos=g.pirate_pos+to.norm()*(dt*95);
                if(pd<1500&&std::fmod(g.t,1.7)<dt){ if(g.ship.shield>0)g.ship.shield=std::max(0.0,g.ship.shield-0.04*(2-g.ship.pips.sys)*0.5);
                    else g.ship.hull=std::max(0.0,g.ship.hull-0.03);
                    g.status="Under fire! Pips to SYS, boost away or fight."; g.audio.tone(200); } }
            Vec3 prev=g.ship.pos;
            g.ship.step(dt,in);
            if(g.station.inside_bay(g.ship.pos)){
                // Rotational correction: station spin gently carries ship
                g.ship.angvel.z += (g.station.rot_rate-g.ship.angvel.z)*std::min(1.0,dt*1.5);
                Vec3 tang{-g.ship.pos.y,g.ship.pos.x,0};
                if(tang.len()>1) g.ship.vel=g.ship.vel+tang.norm()*(g.station.rot_rate*dt*8);
            }
            if(g.ship.boosting) g.shake=std::min(1.0f,g.shake+float(dt)*3); else g.shake=std::max(0.0f,g.shake-float(dt)*2);
            update_dock_state(g.ship,g.station);
            if(g.station.collides(g.ship.pos)){
                g.ship.pos=prev; g.ship.vel=g.ship.vel*(-0.25); g.ship.hull=std::max(0.0,g.ship.hull-0.02);
                g.status="Hull contact! Watch the mailslot frame."; g.audio.tone(140);
            }
            if(try_land(g.ship,g.station)){ g.status="Touchdown. Welcome to Cinder Ring."; g.audio.tone(990); }
        }
        g.audio.engine=float(0.25+0.75*std::abs(g.ship.throttle));
        g.audio.boost=g.ship.boosting?1:0;
        SDL_GetWindowSize(win,&g.W,&g.H);
        render(); SDL_GL_SwapWindow(win);
        SDL_Delay(8);
    }
    SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
