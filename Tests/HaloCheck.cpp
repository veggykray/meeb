#include "../Source/Slipring/Scenery.h"
#include <cassert>
#include <fstream>
#include <string>
#include <iostream>
using namespace SR;
struct Counter{
 int panels=0;
 void quad(Point a,Point b,Point c,Point d,unsigned){
  for(auto p:{a,b,c,d})assert(std::isfinite(p.length())&&p.length()<2000);
  ++panels;
 }
};
int main(){
 std::ifstream f("Config/DefaultGame.ini");
 std::string l;while(std::getline(f,l)&&!l.starts_with("Layout=")){}
 if(l.ends_with("\r"))l.pop_back();
 Course c;assert(c.load(l.substr(7))&&c.length==finish);
 int peak=0;
 for(int d=0;d<=finish;d+=75){
  Counter m;architecture(c,d,d/66.,m);vista(d,d/66.,m);
  peak=std::max(m.panels,peak);
 }
 std::cout<<"peak sampled quads "<<peak<<std::endl;
 Run r;r.beginLevel();
 int transitions=0,hits=0;
 for(int j=0;j<45000&&!r.complete;j++){
  Input i{};i.boost=true;i.q=true;i.w=j%96==0;i.r=r.charge>=100;
  i.steer=true;
  double target=r.angle;
  if(!r.gates.empty()){
   auto g=r.gates.front();target=g.a+g.spin*g.x/66;
   if(g.kind==Device::Fan||g.kind==Device::Sweep)target+=tau/(2*g.blades);
   if(g.kind==Device::Scanner&&g.x<16)i.e=true;
  }else if(!r.drones.empty()){
   auto p=r.drones.front().p;target=std::atan2(p.y,-p.z);
  }
  i.turn=std::clamp(std::remainder(target-r.angle,tau)*2.,-1.,1.);
  int old=sector(r.distance),hp=r.hp;
  r.step(1./120,i);
  if(hp>r.hp)++hits;
  assert(r.hp>0);
  if(old!=sector(r.distance)){
   ++transitions;assert(r.hp==5);
   Run saved=r;saved.hp=0;saved.retry();
   assert(saved.hp==5&&saved.distance==sector(r.distance)*sectorLength&&saved.kills==r.checkpointKills);
  }
 }
 assert(r.complete&&transitions==7&&r.reactor&&r.clock>=300&&r.clock<328);
 double time=r.clock;r.step(.1,{});assert(time==r.clock);
 std::cout<<"boost "<<r.clock<<" s, hits "<<hits<<", kills "<<r.kills<<", nodes "<<r.nodes<<std::endl;
}
