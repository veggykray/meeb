#include "../Source/Slipring/Flight.h"
#include <cassert>
#include <iostream>
using namespace SR;
static void quiet(Run& r){r.nextWave=1e9;r.nextGate=1e9;}
int main(){
 // Legacy relative fallback still turns, and the ship stays on the wall.
 Run f; Input i; quiet(f);
 i.dx=tau/.6/120;
 for(int k=0;k<1200;k++)f.step(.001,i);
 assert(f.angle>0 && std::abs(f.player().side()-flightRadius)<1e-8);
 i.dx=0;i.boost=true;
 for(int k=0;k<120;k++)f.step(1./120,i);
 assert(f.speed>65);i.brake=true;
 for(int k=0;k<120;k++)f.step(1./120,i);
 assert(f.speed<11);
 Run c;for(int k=0;k<240;k++)c.step(1./120,{});
 assert(c.speed>35.5&&c.speed<36.5);

 // Rate steering curve.
 assert(turnRate(0)==0&&turnRate(.03)==0&&turnRate(-.04)==0);
 assert(turnRate(.2)>0&&turnRate(-.2)<0);
 assert(std::abs(turnRate(1)-tau/fullLap)<1e-9&&std::abs(turnRate(-1)+tau/fullLap)<1e-9);
 assert(turnRate(5)==turnRate(1)); // clamped if the cursor leaves the window
 assert(turnRate(.25)<turnRate(.5)&&turnRate(.5)<turnRate(.75));
 assert(turnRate(.3)/turnRate(1)<.2); // small offsets turn slowly
 // Full deflection: a lap in about 1.2 s (including a short spin-up).
 Run full;quiet(full);Input fi;fi.steer=true;fi.turn=1;
 double t=0;while(full.angle<tau&&t<3){full.step(1./240,fi);t+=1./240;}
 std::cout<<"full lap seconds "<<t<<std::endl;
 assert(t>1.1&&t<1.4);
 // Small deflection is much slower.
 Run slow;quiet(slow);Input si;si.steer=true;si.turn=.25;
 for(int k=0;k<240;k++)slow.step(1./240,si);
 assert(slow.angle>0&&slow.angle<tau*.2);
 // Left turns the other way, and spinning never stops at a wrap point.
 Run left;quiet(left);Input li;li.steer=true;li.turn=-1;
 for(int k=0;k<240*4;k++){left.hp=5;left.step(1./240,li);}
 assert(left.angle<-3*tau&&left.radius==flightRadius);
 Run many;quiet(many);
 for(int k=0;k<240*5;k++){many.hp=5;many.step(1./240,fi);}
 assert(many.angle>3.5*tau);
 // Release: eases to a stop.
 fi.turn=0;double a0=many.angle;
 for(int k=0;k<240;k++)many.step(1./240,fi);
 assert(std::abs(many.spin)<.01&&many.angle>a0);
 // Deadzone holds still.
 Run dz;quiet(dz);Input di;di.steer=true;di.turn=.04;
 for(int k=0;k<240;k++)dz.step(1./240,di);
 assert(std::abs(dz.angle)<1e-9);

 // Q laser machine gun: about 11 bolts a second while held, small damage each.
 Run q;quiet(q);Input qi;qi.q=true;
 q.drones={{{30,0,-flightRadius},1,5}};
 for(int k=0;k<120;k++){q.hp=5;q.step(1./120,qi);}
 std::cout<<"laser bolts in 1 s "<<q.lasers<<std::endl;
 assert(q.lasers>=10&&q.lasers<=12);
 for(int k=0;k<60;k++){q.hp=5;q.step(1./120,qi);}
 assert(!q.find(1)&&q.kills>=1); // bolts fly straight down the lane and destroy it

 // W homing missile: curves to the nearest drone ahead and destroys it.
 Run w;quiet(w);Input wi;wi.w=true;
 w.drones={{{40,flightRadius,0},1,2},{{70,0,-flightRadius},2,5}};
 w.step(1./120,wi);
 assert(w.ammo==2&&w.shots.size()==1&&w.shots[0].id==1);
 wi.w=false;
 for(int k=0;k<240&&w.find(1);k++)w.step(1./120,wi);
 assert(!w.find(1)&&w.find(2));
 for(int k=0;k<120*3;k++)w.step(1./120,{});
 assert(w.ammo==3); // recharges

 // E shield: blocks all damage for 3 s, then 9 s cooldown from activation.
 Run e;quiet(e);Input ei;ei.e=true;
 e.step(1./120,ei);ei.e=false;
 assert(e.shield>2.9&&e.shieldCd>8.9);
 e.impact();e.impact();
 assert(e.hp==5);
 ei.e=true;e.step(1./120,ei);ei.e=false; // ignored during cooldown
 for(int k=0;k<120*3;k++)e.step(1./120,{});
 assert(e.shield<=0);
 e.impact();assert(e.hp==4);
 e.hit=0;
 for(int k=0;k<120*6;k++)e.step(1./120,{});
 assert(e.shieldCd<=0);
 ei.e=true;e.step(1./120,ei);assert(e.shield>2.9);
 // Shield also blocks a gate hit.
 Run eg;eg.gates.push_back({.01,2.0,0});eg.shield=2;eg.step(.005,{});
 assert(eg.hp==5);

 // R shockwave: only at 100%, clears drones and gates within range.
 Run r;quiet(r);Input ri;ri.r=true;
 r.drones={{{30,0,-flightRadius},1,5},{{60,flightRadius,0},2,2}};
 r.gates.push_back({50,0,0});
 r.charge=60;r.step(1./120,ri);
 assert(r.drones.size()==2&&r.gates.size()==1&&r.charge>=60);
 r.charge=100;r.step(1./120,ri);
 assert(r.drones.empty()&&r.gates.empty()&&r.charge<1&&r.shock>1);
 // Charges over time.
 Run rc;quiet(rc);double c0=rc.charge;
 for(int k=0;k<120*4;k++)rc.step(1./120,{});
 assert(rc.charge>c0+9);

 // Drone lane, targeting and collision.
 Run outer;outer.nextWave=100;outer.drones.clear();
 outer.step(.005,{});
 assert(outer.drones.size()==3);
 for(auto& dr:outer.drones)assert(std::abs(dr.p.side()-flightRadius)<1e-6);
 outer.nextWave=1000;outer.drones={{{.01,0,-flightRadius},99,2}};
 outer.step(.005,{});
 assert(outer.hp==4);
 for(double angle:{0.,.95,2.}){
  Run g;g.gates.push_back({.01,angle,0});g.step(.005,{});
  assert(g.hp==(angle>1.05?4:5));assert(std::abs(g.charge-(angle==.95?10:0)-2.5*.005)<1e-6);
 }
 // First wave appears about 108 ahead, first gate about 165 ahead.
 Run d;d.step(.2,{});
 assert(!d.drones.empty()&&d.drones.front().p.x>100&&d.drones.front().p.x<112);
 Run gt;for(int k=0;k<400;k++)gt.step(1./120,{});
 assert(!gt.gates.empty()&&gt.gates.front().x>130&&gt.gates.front().x<170);
 Run b;
 for(int k=0;k<72000;k++){
  b.hp=5;Input bi;bi.steer=true;bi.turn=(k/600)%2?1.:-.6;bi.q=true;bi.w=bi.e=bi.r=(k%50==0);
  b.step(1./120,bi);
  assert(b.drones.size()<12&&b.gates.size()<4&&b.beams.size()<200&&b.bolts.size()<40);
 }
 std::cout<<"Passed including 600 simulated seconds, kills "<<b.kills<<std::endl;
}
