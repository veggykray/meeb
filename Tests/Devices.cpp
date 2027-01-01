#include "../Source/Slipring/Flight.h"
#include <cassert>
#include <iostream>
using namespace SR;
int main(){
 int counts[9]={};
 for(auto pattern:choreography)for(int j=0;j<9;j++){
  if(pattern[j]!='.')counts[int(deviceFor(pattern[j]))]++;
 }
 for(int k=0;k<9;k++){assert(counts[k]);std::cout<<counts[k]<<" "<<hint(Device(k))<<"\n";}
 for(auto kind:{Device::Fan,Device::Sweep}){
  Gate g{0,1,-1,kind};g.blades=kind==Device::Fan?4:2;
  for(int n=-12;n<13;n++){
   Run r;r.angle=g.a+n*tau/g.blades;
   r.cross(g);assert(r.hp==4);
   r.angle+=tau/(2*g.blades);r.hit=0;
   r.cross(g);assert(r.hp==4);
  }
 }
 Run r;r.hp=2;r.ammo=0;
 Gate split{0,0,0,Device::Split};
 r.cross(split);assert(r.hp==3&&r.ammo==0);
 r.angle=tau/2;r.cross(split);assert(r.ammo==3&&r.hp==3);
 r.cross({0,r.angle,0,Device::Helix});assert(r.charge==18);
 for(auto k:{Device::Scanner,Device::Glass}){
  for(int speed:{10,36,66}){
   Run a;a.speed=speed;a.cross({0,0,0,k});
   assert(a.hp==((k==Device::Scanner?speed<24:speed>52)?5:4));
  }
 }
 for(bool fire:{false,true}){
  Run a;a.nextGate=a.nextWave=1000;a.gates.push_back({125,0,0,Device::Seal});
  Input i;i.boost=true;i.q=fire;
  for(int j=0;j<250;j++)a.step(1./120,i);
  assert(a.gates.empty()&&a.hp==(fire?5:4));
 }
 Run s;s.charge=100;s.gates={{55,0,0,Device::Helix},{80,0,0,Device::Fan}};
 Input u;u.r=true;s.step(.005,u);assert(s.gates.size()==1&&s.gates.front().kind==Device::Helix);
}
