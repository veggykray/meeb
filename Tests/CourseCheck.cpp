#include "../Source/Slipring/Course.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
using namespace SR;
int main(){
 std::ifstream file("Config/DefaultGame.ini");
 std::string line;
 while(std::getline(file,line)&&!line.starts_with("Layout=")){}
 if(line.ends_with("\r"))line.pop_back();
 Course course;
 assert(line.starts_with("Layout=")&&course.load(line.substr(7)));
 double distance=0;
 for(auto& part:course.parts){
  auto mid=course.sample(distance+part.length/2);
  assert(mid.section==&part && std::abs(mid.scale-1-part.expansion)<1e-9);
  for(double dx:{-.001,0.,.001}){
   auto join=course.sample(distance+dx);
   assert(join.centre.length()<1e-6&&std::abs(join.scale-1)<1e-6);
  }
  distance+=part.length;
 }
 assert(distance==course.length);
 for(double x=-20;x<distance*3;x+=.25){
  auto a=course.sample(x),b=course.sample(x+distance);
  assert(a.section==b.section&&a.scale==b.scale&&a.remaining==b.remaining);
  Point p=polar(22,x,flightRadius);
  auto s=course.relative(x,22);
  assert(std::abs((s.map(p)-s.centre).side()-s.scale*flightRadius)<1e-8);
  assert(s.scale>=.3599&&s.scale<=1.65);
 }
 for(auto bad:{"","Straight:0","Dive:60,","Left:-80","Rise:100x","Bad:120","Throat:65"}){
  assert(!course.load(bad)&&course.length==distance);
 }
 std::cout<<"Route length "<<distance<<" m, "<<course.parts.size()<<" sections passed\n";
 assert(course.load("Rise:60,Rise:60")&&course.sample(30).centre.z>0);
}
