// PERIGEE galaxy: seeded procedural bubble + deep skeleton.
// Deterministic: same seed/coords => same system. Bubble authored names
// over procedural bodies; deep generated on demand, never stored.
#pragma once
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
namespace perigee {
inline uint64_t hash64(uint64_t x){ x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33; return x; }
struct Rng{ uint64_t s; explicit Rng(uint64_t seed):s(seed?seed:1){}
  uint64_t next(){ s=hash64(s+0x9e3779b97f4a7c15ULL); return s; }
  double unit(){ return (next()>>11)*(1.0/9007199254740992.0); }
  double range(double a,double b){ return a+(b-a)*unit(); }
  int rangei(int a,int b){ return a+int(next()%uint64_t(b-a+1)); } };
struct StarSystem{
  int id=0; std::string name; double x=0,y=0,z=0; // ly, bubble local
  char star_class='G'; double star_mass=1;
  int planets=0, belts=0; bool inhabited=false, has_station=false;
  std::string economy="None", faction="Independent", station;
  int population=0; double security=0.5; // 0 anarchy .. 1 high
  double dist(const StarSystem&o) const { double dx=x-o.x,dy=y-o.y,dz=z-o.z; return std::sqrt(dx*dx+dy*dy+dz*dz); }
};
inline const std::vector<std::string>& bubble_names(){
  static std::vector<std::string> n={
   "Cinder","Aurelia","Kestrel","Vantage","Solenne","Meridian","Cassia","Ferrum","Anvilmar","Emberline",
   "Slagharbor","Prospect","Mercy","Lanternfall","Veilshade","Somnia","Tariff","Widow","Opal","Neutral",
   "Throne","Harbor","Forge","Anvil","Beacon","Drift","Hollow","Static","Pale","Ashen",
   "Cradle","Veyra","Ossuary","Threnody","Lumen","Gate","Reach","Toll","Wake","Shroud",
   "Covenant","Dominion","Freehold","League","Warden","Jackal","Reaver","Eel","Choir","Survey"};
  return n;
}
inline std::vector<StarSystem> generate_bubble(uint64_t seed=0x50455249474545ULL,int count=50){
  std::vector<StarSystem> out; const char* econ[]={"Industrial","Agricultural","Refinery","High Tech","Extraction","Tourism","Military","Service"};
  const char* fac[]={"Commonwealth","Directorate","Freeholds","Gatewardens","Independent","Red Wake"};
  for(int i=0;i<count;i++){
    Rng r(hash64(seed+i*1000003ULL)); StarSystem s; s.id=i;
    s.name=bubble_names()[i%50]+(i>=50?" "+std::to_string(i/50+1):"");
    if(i==0){ s.x=s.y=s.z=0; s.name="Cinder"; }
    else { double a=r.range(0,6.283), rad=6+38*std::sqrt(r.unit());
      s.x=std::cos(a)*rad; s.z=std::sin(a)*rad; s.y=r.range(-8,8); }
    const char cls[]="OBAFGKM"; double u=r.unit();
    s.star_class=cls[u<0.02?0:u<0.06?1:u<0.14?2:u<0.30?3:u<0.55?4:u<0.80?5:6];
    s.star_mass=s.star_class=='O'?20:s.star_class=='B'?8:s.star_class=='A'?2.2:s.star_class=='F'?1.4:s.star_class=='G'?1.0:s.star_class=='K'?0.7:0.35;
    s.planets=r.rangei(2,11); s.belts=r.rangei(0,3);
    double d=std::sqrt(s.x*s.x+s.y*s.y+s.z*s.z);
    s.inhabited = i<38 || r.unit()<std::max(0.05,0.9-d/45.0);
    s.has_station=s.inhabited && r.unit()<0.85;
    if(s.inhabited){ s.economy=econ[r.rangei(0,7)]; s.faction=fac[r.rangei(0,5)];
      s.population=int(r.range(1000,9000000)); s.security=r.range(0.1,1.0);
      if(s.has_station) s.station=s.name+(r.unit()<0.5?" Ring":" Port"); }
    if(i==0){ s.inhabited=s.has_station=true; s.economy="Industrial"; s.faction="Commonwealth"; s.station="Cinder Ring"; s.security=0.9; s.population=4200000; }
    out.push_back(s);
  }
  return out;
}
// Deep star: pure function of sector coords (10ly cells), billions in data.
struct DeepStar{ bool exists=false; char star_class='M'; double x=0,y=0,z=0; std::string catalogue; };
inline DeepStar deep_star(int64_t sx,int64_t sy,int64_t sz,int idx,uint64_t seed=0x50455249474545ULL){
  uint64_t h=hash64(seed^hash64(uint64_t(sx)*1000003ULL^uint64_t(sy)*9176ULL^uint64_t(sz)*131ULL^uint64_t(idx)));
  Rng r(h); DeepStar d;
  double gx=sx*10.0, gz=sz*10.0; double rad=std::sqrt(gx*gx+gz*gz);
  double density=std::exp(-rad/18000.0)*std::exp(-std::abs(sy*10.0)/600.0);
  d.exists=r.unit()<density*0.9;
  d.x=gx+r.range(0,10); d.y=sy*10+r.range(0,10); d.z=gz+r.range(0,10);
  const char cls[]="OBAFGKM"; d.star_class=cls[r.rangei(0,6)];
  d.catalogue="PG-"+std::to_string(sx)+"."+std::to_string(sy)+"."+std::to_string(sz)+"-"+std::to_string(idx);
  return d;
}
// Travel math
struct Fsd{ double range_ly=12; double fuel=1; double fuel_per_ly=0.012; };
inline bool can_jump(const Fsd&f,double dist){ return dist<=f.range_ly && f.fuel>=dist*f.fuel_per_ly; }
inline double jump_fuel_cost(const Fsd&f,double dist){ return dist*f.fuel_per_ly; }
// Supercruise: speed capped by gravity well distance (ls to body)
inline double supercruise_cap_c(double dist_ls){ // in c
  if(dist_ls<0.1) return 0.0001; // ~30km/s floor
  return std::min(2000.0, 0.02*std::pow(dist_ls,1.35));
}
inline double sc_eta_s(double dist_ls,double cap_c){ double c_ls_per_s=1.0; return dist_ls/std::max(1e-6,cap_c*c_ls_per_s); }
} // namespace perigee
