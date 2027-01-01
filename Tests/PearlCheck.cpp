#include "../Source/Slipring/Pearl.h"
#include "../Source/Slipring/Scenery.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
using namespace SR;
struct Mesh {
 int count=0,lit=0;
 void quad(Point a,Point b,Point c,Point d,unsigned color){
  for(auto p:{a,b,c,d})assert(std::isfinite(p.length()));
  ++count;
  if(color==neon)++lit;
 }
};
int main(){
 std::ifstream f("Config/DefaultGame.ini");
 std::string s;
 while(std::getline(f,s)&&!s.starts_with("Layout=")){}
 if(s.ends_with("\r"))s.pop_back();
 Course c;assert(c.load(s.substr(7)));
 assert(c.visual(-5).scale==3&&c.visual(0).scale==3);
 double peak=0;
 int high=0;
 for(int x=-30;x<2700;x+=30){
  Mesh m;pearl(c,x,m);assert(m.count>100&&m.lit);
  high=std::max(high,m.count);
 }
 for(double x=0;x<2701;x+=.5){
  auto v=c.visual(x);
  peak=std::max(peak,v.scale);
  assert(std::abs(c.visual(x+.01).scale-v.scale)<.001);
  auto local=c.view(x,50);
  assert(std::abs(local.scale-c.visual(x+50).scale)<1e-8);
 }
 assert(std::abs(peak-4.95)<1e-7);
 assert(c.visual(2700).scale==1.);
 Mesh view;orbitalView(150,5,view);assert(view.count>2500);
 std::cout<<"Pearl maximum diameter "<<20*peak<<" m, peak quads per chunk "<<high<<"\n";
}
