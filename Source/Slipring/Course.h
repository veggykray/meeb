#pragma once
#include "Flight.h"
#include <charconv>
#include <string_view>

namespace SR {
struct Section {
 std::string_view name;
 double length;
 double lateral=0, vertical=0, expansion=0;
 bool windows=false;
};
struct Slice {
 Point centre;
 double scale;
 const Section* section;
 double remaining;
 Point map(Point p) const {
  return {p.x,centre.y+p.y*scale,centre.z+p.z*scale};
 }
};
struct Course {
 std::vector<Section> parts{{"Straight",120}};
 double length=120;

 // Parse atomically so a malformed edit never leaves a partial or empty loop.
 bool load(std::string_view layout){
  constexpr Section types[]={
   {"Straight",0},{"Right",0,1},{"Left",0,-1},{"Dive",0,0,-1},
   {"Rise",0,0,1},{"Throat",0,0,0,-.22},{"Chamber",0,0,0,.65},
   {"Windows",0,0,0,0,true},{"Duct",0,0,0,-.64}
  };
  std::vector<Section> next;
  int total=0;
  while(true){
   auto comma=layout.find(',');
   auto token=layout.substr(0,comma);
   auto colon=token.find(':');
   if(colon==token.npos||next.size()>=128)return false;
   auto value=token.substr(colon+1);
   int metres=0;
   auto end=value.data()+value.size();
   auto parsed=std::from_chars(value.data(),end,metres);
   if(parsed.ec!=std::errc{}||parsed.ptr!=end||metres<60||metres>2000||metres%10)return false;
   bool found=false;
   for(auto type:types)if(type.name==token.substr(0,colon)){
    type.length=metres;
    next.push_back(type);
    total+=metres;
    found=true;
    break;
   }
   if(!found)return false;
   if(comma==layout.npos)break;
   layout.remove_prefix(comma+1);
  }
  parts.swap(next);
  length=total;
  return true;
 }
 Slice sample(double distance)const{
  double x=std::fmod(distance,length);
  if(x<0)x+=length;
  if(x>=length)x=0;
  for(auto& part:parts){
   if(x>=part.length){x-=part.length;continue;}
   // Zero slope and standard bore at every join, including the lap boundary.
   double envelope=.5-.5*std::cos(tau*x/part.length);
   double offset=std::min(12.,part.length*.0625)*envelope;
   // Service shafts hold their narrow bore between eased entry and exit ramps.
   if(part.name=="Duct"){
    double ramp=std::min(1.,std::min(x,part.length-x)/std::min(65.,part.length*.5));
    envelope=.5-.5*std::cos(tau*.5*ramp);
   }
   return {{0,part.lateral*offset,part.vertical*offset},
           1+part.expansion*envelope,&part,part.length-x};
  }
  return {{},1,&parts.front(),parts.front().length};
 }
 // The first sector tapers back into the standard tube at Sapphire Orbit.
 Slice visual(double x)const{
  auto s=sample(std::max(0.,x));
  double t=std::clamp((sectorLength-x)/240.,0.,1.);
  s.scale*=1+2*t*t*(3-2*t);
  return s;
 }
 Slice view(double distance,double ahead)const{
  auto s=visual(distance+ahead);
  s.centre=s.centre-visual(distance).centre;
  return s;
 }
 // Keep combat in lane coordinates. Only the presentation moves with the rail.
 Slice relative(double distance,double ahead)const{
  Slice s=sample(distance+ahead);
  s.centre=s.centre-sample(distance).centre;
  return s;
 }
};
}
