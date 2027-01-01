#pragma once
#include <cmath>
#include "Level.h"
#include <algorithm>
#include <vector>
namespace SR {
constexpr double tau=6.283185307179586;
struct Point {
 double x=0,y=0,z=0;
 Point operator+(Point p)const{return {x+p.x,y+p.y,z+p.z};}
 Point operator-(Point p)const{return {x-p.x,y-p.y,z-p.z};}
 Point operator*(double k)const{return {x*k,y*k,z*k};}
 double side()const{return std::hypot(y,z);}
 double length()const{return std::hypot(x,side());}
};
inline Point polar(double x,double a,double r){return {x,r*sin(a),-r*cos(a)};}
struct Drone{Point p; int id,hp;double drift=0;bool node=false;};
struct Gate{
 double x,a,spin;
 Device kind=Device::Hatch;
 int life=4;
 int blades=3;
 double width=.24;
 bool bladeAt(double angle)const{
  return std::abs(std::remainder(angle-a,tau/blades))<width;
 }
};
struct Shot{Point p;Point v;int id;};
struct Bolt{Point p;Point dir;double life;};
struct Beam{Point a,b;int type;double life;};
// turn: horizontal mouse offset from the screen centre, -1 (left edge) .. +1 (right edge).
// Sets how fast the ship spins round the tunnel. dx: legacy relative mouse if the cursor can't be read.
// The ship always flies near the tunnel wall.
constexpr double flightRadius=8.8; // 88% of the tunnel radius (10).
constexpr double turnDead=.05;      // deadzone, fraction of half the window width
constexpr double turnCurve=1.6;    // response curve exponent
constexpr double fullLap=1.1;      // seconds per lap at full deflection
constexpr double turnEase=9.;      // how quickly spin speed follows the mouse
inline double turnRate(double x){
 x=std::clamp(x,-1.,1.);
 double a=std::abs(x);
 if(a<=turnDead)return 0;
 double t=(a-turnDead)/(1-turnDead);
 return (x<0?-1.:1.)*std::pow(t,turnCurve)*tau/fullLap;
}
struct Input{double dx=0,dy=0;bool boost=false,brake=false,q=false,w=false,e=false,r=false;
 bool steer=false;double turn=0;};
struct Run{
 bool campaign=false,complete=false,reactor=false;
 int nodes=0,checkpointKills=0;
 double checkpointTime=0;
 void beginLevel(int stage=0,int savedKills=0,double elapsed=0){
  *this=Run{};
  campaign=true;
  distance=stage*sectorLength;
  clock=checkpointTime=elapsed;
  kills=checkpointKills=savedKills;
  nextWave=distance+220;
  nextGate=distance+200;
  // The opening turbine is already visible while the player is on the start screen.
  if(stage==0)gates.push_back({83,tau/2-.11,1.22,Device::Fan,4,3,.136});
 }
 void retry(){beginLevel(sector(distance),checkpointKills,checkpointTime);}
 void encounters(double travel,double dt){
  for(auto& d:drones){
   d.p.x-=travel;
   if(d.node)d.p.x=std::max(42.,d.p.x);
   double a=d.drift*dt;
   d.p={d.p.x,d.p.y*cos(a)-d.p.z*sin(a),d.p.z*cos(a)+d.p.y*sin(a)};
  }
  if(!reactor&&distance>=reactorStart){
   reactor=true;
   drones.clear();gates.clear();shots.clear();
   for(int k=0;k<4;k++)drones.push_back({polar(100,k*tau/4,flightRadius),10000+k,9,.32,true});
  }
  if(reactor&&distance>=escapeStart){
   for(auto& d:drones)if(d.node){impact();break;}
   std::erase_if(drones,[](auto d){return d.node;});
  }
  if(distance+165>=nextGate&&nextGate<finish){
   int index=sector(nextGate),slot=int(nextGate-index*sectorLength)/300;
   char code=choreography[index][slot];
   if(code!='.'){
    Device kind=deviceFor(code);
    double heading=int(nextGate/300)*1.83;
    double sign=slot%2?-1.:1.;
    Gate g{nextGate-distance,heading,0,kind};
    if(kind==Device::Fan){
     g.blades=index<2?3:4;
     g.spin=sign*(1.22+.14*index);
     g.width=index==0?.136:index<2?.23:.26;
    }
    if(kind==Device::Sweep){g.spin=sign*2.9;g.width=.145;g.blades=2;}
    if(kind==Device::Hatch)g.spin=sign*districts[index].spin;
    if(kind==Device::Helix){
     for(int k=0;k<6;k++)gates.push_back({g.x+22*k,heading+sign*k*.48,0,kind});
    }else gates.push_back(g);
    ++gateNo;
   }
   nextGate+=300;
  }
  if(distance+108>=nextWave){
   int index=sector(nextWave);
   auto& zone=districts[index];
   if(!quietZone(nextWave)&&nextWave<reactorStart-100){
    double a=wave*1.53;
    for(int k=0;k<zone.squad;k++){
     double offset=(wave%3==0?k*.68:wave%3==1?k*tau/zone.squad:(k%2?-1:1)*k*.4);
     double drift=index>=2&&wave%2?(k%2?.28:-.28):0;
     drones.push_back({polar(nextWave-distance+4*k,a+offset,flightRadius),wave*8+k,k?2:4,drift});
    }
    ++wave;
   }
   nextWave+=zone.waveSpacing;
  }
 }
 double angle=0,radius=flightRadius,speed=36,distance=0,clock=0,hit=0,charge=0;
 double nextWave=111,nextGate=260,qTime=0,reload=0,spin=0;
 double shield=0,shieldCd=0,shock=0,flash=0;
 int hp=5,ammo=3,kills=0,wave=0,gateNo=0,lasers=0;
 std::vector<Drone> drones;
 std::vector<Gate> gates;
 std::vector<Shot> shots;
 std::vector<Bolt> bolts;
 std::vector<Beam> beams;
 Point player()const{return polar(0,angle,radius);}
 // Nearest live drone ahead, any lane.
 int nearestAhead()const{
  int result=-1; double best=1e6;
  for(auto& d:drones){
   if(d.hp<=0||d.p.x<=0||d.p.x>120)continue;
   double c=(d.p-player()).length();
   if(c<best){best=c;result=d.id;}
  }
  return result;
 }
 Drone* find(int id){for(auto& d:drones)if(d.id==id&&d.hp>0)return &d;return nullptr;}
 void impact(){if(shield>0){flash=std::max(flash,.12);return;}if(hit<=0){--hp;hit=1;}}
 double rewardTime=0;
 const char* feedback="";
 void reward(const char* text){feedback=text;rewardTime=.8;}
 void cross(const Gate& g){
  double gap=std::abs(std::remainder(angle-g.a,tau));
  switch(g.kind){
   case Device::Fan:case Device::Sweep:
    if(g.bladeAt(angle))impact();
    else if(std::abs(std::remainder(angle-g.a,tau/g.blades))<g.width+.13){
     charge+=10;reward("CLOSE PASS   +10");
    }
    break;
   case Device::Glass:
    if(speed>52){charge+=12;reward("BREACH   +12");}else impact();
    break;
   case Device::Scanner:
    if(speed<24){charge+=15;reward("UNDETECTED   +15");}else impact();
    break;
   case Device::Seal:if(g.life>0)impact();break;
   case Device::Cache:case Device::Split:
    if(gap<.34){
     if(hp<5){++hp;reward("HULL   +1");}
     else{charge+=20;reward("FULL HULL   +20 CHARGE");}
    }else if(g.kind==Device::Split&&gap>tau/2-.34){
     ammo=3;reload=0;charge+=10;reward("MISSILES REFILLED");
    }
    break;
   case Device::Helix:
    if(gap<.36){charge+=8;reward("ENERGY   +8");}
    break;
   default:
    if(gap>1.05)impact();else if(gap>.8)charge+=10;
  }
 }
 void step(double dt,Input i){
  if(hp<=0||complete)return;
  rewardTime-=dt;
  double want=i.steer?turnRate(i.turn):i.dx*.6;
  spin+=(want-spin)*(1-exp(-turnEase*dt));
  angle+=spin*dt; // no wrap limits: spins round and round
  radius=flightRadius;
  // Cruise 36 (was 24), boost 66 (was 44), brake 10.
  speed+=((i.brake?10.:i.boost?66.:36.)-speed)*(1-exp(-7*dt));
  double travel=speed*dt;
  if(campaign){
   travel=std::min(travel,finish-distance);
   if(sector(distance+travel)!=sector(distance)){
    hp=5;ammo=3;shieldCd=0;checkpointKills=kills;checkpointTime=clock+dt;
   }
   if(distance+travel>=finish)complete=true;
  }
  distance+=travel;clock+=dt;hit-=dt;qTime-=dt;shield-=dt;shieldCd-=dt;shock-=dt;flash-=dt;
  // E: shield bubble for 3 s, 9 s cooldown from activation.
  if(i.e&&shieldCd<=0){shield=3;shieldCd=9;}
  charge+=2.5*dt; // ultimate slowly charges over time as well as from kills
  if(ammo<3&&(reload-=dt)<=0){++ammo;reload=2.5;}
  Point me=player();
  for(auto& b:beams){b.life-=dt;b.a.x-=travel;b.b.x-=travel;}
  std::erase_if(beams,[](auto b){return b.life<=0;});
  for(auto& g:gates){
   g.x-=travel;g.a+=dt*g.spin;
   if(g.x<=0)cross(g);
  }
  std::erase_if(gates,[](auto g){return g.x<=0;});
  if(campaign)encounters(travel,dt);
  else{
  // Gates appear 165 ahead and waves 108 ahead.
  if(distance+165>=nextGate){
   gates.push_back({nextGate-distance,gateNo*2.4,gateNo%2?-.38:.26});
   ++gateNo;nextGate+=100;
  }
  for(auto& d:drones)d.p.x-=travel;
  if(distance+108>=nextWave){
   double a=wave*1.53;
   for(int k=0;k<3;k++)drones.push_back({polar(nextWave-distance+3*k,a+(k==2?-1.:k),flightRadius),wave*3+k,k?2:5});
   ++wave;nextWave+=50;
  }
  }
  // W: homing missile at the nearest drone ahead.
  if(i.w&&ammo){
   int id=nearestAhead();
   if(id>=0){if(ammo==3)reload=2.5;--ammo;shots.push_back({me,Point{70,0,0},id});}
  }
  // Q: laser machine gun, 11 bolts a second while held, straight down the ship's lane.
  if(i.q&&qTime<=0){
   qTime+=1./11.;if(qTime<0)qTime=1./11.;
   Point dir{1,0,0};
   bolts.push_back({me+dir*1.2,dir,.6});
   ++lasers;
  }
  for(auto& b:bolts){
   Point old=b.p;
   b.p=b.p+b.dir*(150*dt);b.p.x-=travel;b.life-=dt;
   for(auto& g:gates){
    if(g.kind==Device::Seal&&g.life>0&&old.x-travel<=g.x&&b.p.x>=g.x){
     if(--g.life==0){charge+=10;reward("SHUTTER BROKEN");}
     b.life=0;beams.push_back({b.p,b.p+Point{1,0,0},3,.11});break;
    }
   }
   if(b.life<=0)continue;
   for(auto& d:drones){
    if(d.hp<=0)continue;
    // Closest approach between the bolt's previous and new position and the drone.
    Point seg=b.p-old;double L=seg.length();
    double t=L>1e-9?std::clamp(((d.p-old).x*seg.x+(d.p-old).y*seg.y+(d.p-old).z*seg.z)/(L*L),0.,1.):0;
    if((old+seg*t-d.p).length()<1.3){d.hp-=1;b.life=0;beams.push_back({d.p,d.p+Point{.6,0,0},3,.08});break;}
   }
  }
  std::erase_if(gates,[](auto g){return g.life<=0;});
  std::erase_if(bolts,[](auto b){return b.life<=0||b.p.x>140;});
  for(auto& s:shots){
   auto* d=find(s.id);
   Point aim=d?d->p-s.p:Point{1,0,0};
   double L=aim.length();
   if(d&&L<2.2+60*dt){d->hp-=6;s.id=-1;beams.push_back({s.p,d->p,1,.25});continue;}
   Point desired=aim*(80./std::max(L,1e-6));
   s.v=s.v+(desired-s.v)*(1-exp(-5*dt)); // curves toward the target
   s.p=s.p+s.v*dt;s.p.x-=travel;
   if(s.p.x>160||s.p.x<-5)s.id=-1;
  }
  std::erase_if(shots,[](auto s){return s.id<0;});
  // R: shockwave at 100%, clears drones and gates within 120 ahead.
  if(i.r&&charge>=100){
   shock=1.2;flash=.35;charge=0;
   for(auto& d:drones)if(d.p.x<120)d.hp=d.node?d.hp-3:0;
   std::erase_if(gates,[](auto g){return g.x<120&&!collectible(g.kind);});
  }
  for(auto& d:drones){
   if(d.hp<=0){++kills;if(d.node)++nodes;if(shock<=0)charge+=10;}
   else if(d.p.x<=0&&(d.p-me).side()<1.35)impact();
  }
  charge=std::min(charge,100.);
  std::erase_if(drones,[](auto d){return d.hp<=0||d.p.x<=0;});
 }
};
}
