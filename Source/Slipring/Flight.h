#pragma once
#include <cmath>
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
struct Drone{Point p; int id,hp;};
struct Gate{double x,a,spin;};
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
 void killCheck(){}
 void step(double dt,Input i){
  if(hp<=0)return;
  double want=i.steer?turnRate(i.turn):i.dx*.6;
  spin+=(want-spin)*(1-exp(-turnEase*dt));
  angle+=spin*dt; // no wrap limits: spins round and round
  radius=flightRadius;
  // Cruise 36 (was 24), boost 66 (was 44), brake 10.
  speed+=((i.brake?10.:i.boost?66.:36.)-speed)*(1-exp(-7*dt));
  double travel=speed*dt;
  distance+=travel;clock+=dt;hit-=dt;qTime-=dt;shield-=dt;shieldCd-=dt;shock-=dt;flash-=dt;
  charge+=2.5*dt; // ultimate slowly charges over time as well as from kills
  if(ammo<3&&(reload-=dt)<=0){++ammo;reload=2.5;}
  Point me=player();
  for(auto& b:beams){b.life-=dt;b.a.x-=travel;b.b.x-=travel;}
  std::erase_if(beams,[](auto b){return b.life<=0;});
  for(auto& g:gates){
   g.x-=travel;g.a+=dt*g.spin;
   if(g.x<=0){
    double gap=std::abs(std::remainder(angle-g.a,tau));
    if(gap>1.05)impact();else if(gap>.8)charge+=10;
   }
  }
  std::erase_if(gates,[](auto g){return g.x<=0;});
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
   for(auto& d:drones){
    if(d.hp<=0)continue;
    // Closest approach between the bolt's previous and new position and the drone.
    Point seg=b.p-old;double L=seg.length();
    double t=L>1e-9?std::clamp(((d.p-old).x*seg.x+(d.p-old).y*seg.y+(d.p-old).z*seg.z)/(L*L),0.,1.):0;
    if((old+seg*t-d.p).length()<1.3){d.hp-=1;b.life=0;beams.push_back({d.p,d.p+Point{.6,0,0},3,.08});break;}
   }
  }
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
  // E: shield bubble for 3 s, 9 s cooldown from activation.
  if(i.e&&shieldCd<=0){shield=3;shieldCd=9;}
  // R: shockwave at 100%, clears drones and gates within 120 ahead.
  if(i.r&&charge>=100){
   shock=1.2;flash=.35;charge=0;
   for(auto& d:drones)if(d.p.x<120)d.hp=0;
   std::erase_if(gates,[](auto g){return g.x<120;});
  }
  for(auto& d:drones){
   if(d.hp<=0){++kills;if(shock<=0)charge+=10;}
   else if(d.p.x<=0&&(d.p-me).side()<1.35)impact();
  }
  charge=std::min(charge,100.);
  std::erase_if(drones,[](auto d){return d.hp<=0||d.p.x<=0;});
 }
};
}
