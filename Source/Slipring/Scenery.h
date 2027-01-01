#pragma once
#include "Course.h"
namespace SR {
inline unsigned shade(unsigned c,double k){
 auto channel=[k](unsigned v){return unsigned(std::min(255.,(v&255)*k));};
 return (channel(c>>16)<<16)|(channel(c>>8)<<8)|channel(c);
}
// Geometry in metres, shared by the engine and the offline scene checks.
// Static pieces use absolute track stations so details never slide under the pilot.
template<class Mesh>
void architecture(const Course& course,double distance,double time,Mesh& mesh){
 const double step=tau/32;
 int start=int(std::floor(distance/5))*5-15;
 Point origin=course.sample(distance).centre;
 for(int x=start;x<start+230&&x<finish;x+=5){
  if(x<sectorLength)continue;
  int stage=sector(x);
  auto& theme=districts[stage];
  auto left=course.sample(x),right=course.sample(x+5);
  auto mid=course.sample(x+2.5);
  bool open=mid.section->windows||x>=escapeStart;
  bool hall=mid.section->expansion>0;
  bool collar=x%60==0;
  bool landmark=x%450==0;
  bool close=x-distance<82;
  double phase=(stage==6||stage==3)?x*(stage==6?-.009:.009):0;
  auto point=[&](double u,double a,double r){
   auto p=polar(x+5*u-distance,a,r*(left.scale*(1-u)+right.scale*u));
   return p+left.centre*(1-u)+right.centre*u-origin;
  };
  auto tile=[&](double u,double v,double a,double b,double r,double s,unsigned color){
   mesh.quad(point(u,a,r),point(v,a,s),point(v,b,s),point(u,b,r),color);
  };
  for(int j=0;j<32;j++){
   double a=j*step,b=a+step;
   unsigned light=j==0?0xffb74d:theme.accent;
   bool rail=j%4==0;
   if(stage==2||stage==7)rail=j%4<2;
   if(stage==4)rail=j%8==0;
   bool solid=!open||j%8==0||collar;
   if(solid){
    // Recessed channels with chamfered armour, paired service lights and guide rails.
    unsigned steel=shade(theme.hull,rail?.29:(j%3==0?.54:.85));
    tile(0,1,a,b,10.14,10.14,0x070f21);
    if(close){
     tile(.025,.97,a+.004,b-.004,10,10,steel);
     if(!rail){
      // Repeating inset hatch: dark recess, shadow lip, and reflected edge.
      double margin=j%2?.026:.016;
      tile(.085,.91,a+margin,b-margin,9.99,9.99,shade(theme.hull,.34));
      tile(.12,.89,a+margin+.003,b-margin-.003,9.98,9.98,steel);
      tile(.87,.89,a+margin+.004,b-margin-.004,9.97,9.97,shade(theme.hull,1.38));
      if(j%4==2){
       for(int k=0;k<5;k++){
        double t=.22+k*.125;
        tile(t,t+.068,a+.046,b-.046,9.95,9.95,stage==2?theme.secondary:0x111d34);
       }
      }
     }
     tile(.01,.025,a+.004,b-.004,10.14,10,shade(theme.hull,1.55));
     if(!rail&&j%2&&x%15==0){
      tile(.22,.78,a+.035,b-.035,9.98,9.98,0x091428);
      for(int k=0;k<3;k++)tile(.29+.15*k,.34+.15*k,a+.055,b-.055,9.96,9.96,k==0?light:theme.hull);
     }
    }else tile(0,1,a,b,10,10,steel);
    if(rail){
     if(close){
      for(int n=0;n<4;n++){
       double pad=.093-.017*n;
       tile(0,1,a+.098-pad,a+.098+pad,9.985-.008*n,9.985-.008*n,shade(light,.18+.12*n));
      }
     }else tile(0,1,a+.065,a+.131,9.96,9.96,shade(light,.38));
     tile(.035,.95,a+.085,a+.111,9.92,9.92,light);
     if(close)tile(.04,.92,a+.095,a+.101,9.91,9.91,0xf2ffff);
    }
   }
   if(collar||landmark){
    tile(0,.12,a,b,10,9.63,shade(theme.hull,1.5));
    tile(.12,.43,a,b,9.63,9.63,0x0b1629);
    tile(.43,.55,a,b,9.63,10,theme.hull);
    tile(.17,.24,a+.01,b-.01,9.6,9.6,landmark?0xffffff:light);
    if(j%4==0)tile(.28,.37,a,b,9.6,9.6,theme.secondary);
   }
   if(!collar&&x%20==0&&!open){
    tile(0,.038,a,b,9.89,9.89,shade(light,.58));
   }
   if(!open&&close&&j%4==2&&x%20==0){
    // Machined chevrons point down-track on the armour.
    for(int sign:{-1,1}){
     double q=a+.098,t=q+sign*.068;
     mesh.quad(point(.45,t,9.88),point(.57,t,9.88),point(.78,q,9.88),point(.66,q,9.88),theme.secondary);
    }
   }
   if(stage==4&&j%4==2&&x%10==0){
    // Ice blue faceted crystal buttresses.
    auto apex=point(.55,a+.098,9.5);
    for(int sign:{-1,1}){
     double q=a+.098+sign*.09;
     mesh.quad(point(0,a+.098,9.97),point(.2,q,9.97),point(1,a+.098,9.97),apex,sign>0?theme.accent:shade(theme.hull,1.45));
    }
   }
   if(stage==3||stage==6){
    double q=a+phase;
    if(j%8==0){
     double w=stage==6?-.045:.045;
     mesh.quad(point(0,q,9.68),point(1,q+w,9.68),point(1,q+w+.13,9.68),point(0,q+.13,9.68),0x090f21);
     mesh.quad(point(0,q,9.67),point(1,q+w,9.67),point(1,q+w+.043,9.67),point(0,q+.043,9.67),theme.secondary);
    }
   }
   if((hall||stage==2)&&j%4==0){
    double q=a+phase;
    tile(0,1,q,q+.028,9.78,9.78,theme.secondary);
   }
   if(open&&x%20==0){
    tile(0,.08,a,b,11,11,theme.hull);
    tile(0,.025,a,b,10.96,10.96,theme.accent);
   }
  }
  // Counter-rotating turbine fins outside the safe flight radius.
  if((hall||open||landmark)&&x%60==0){
   for(int j=0;j<24;j++){
    double a=j*tau/24+time*(x%120==0?.32:-.32);
    auto p=point(.62,a,9.72),q=point(.62,a+.18,9.72);
    auto tip=point(.98,a+.36,open?17:10.2);
    mesh.quad(p,q,tip,point(.98,a+.16,open?17:10.2),shade(theme.hull,1.6));
    mesh.quad(p,q,point(.69,a+.18,9.7),point(.69,a,9.7),theme.secondary);
   }
  }
 }
}
inline unsigned scramble(unsigned v){
 v^=v>>16;v*=0x7feb352dU;v^=v>>15;v*=0x846ca68bU;return v^(v>>16);
}
template<class Mesh>
void vista(double d,double time,Mesh& mesh){
 auto& theme=districts[sector(d)];
 for(unsigned k=1;k<=1250;k++){
  unsigned seed=scramble(k);
  Point s=polar((seed%1100)-210.,(seed>>12)*.000071,270+(seed%107));
  double r=k%12==0?1.55:.62;
  Point up{0,0,r},across{r,r*.65,0};
  mesh.quad(s-up,s-across,s+up,s+across,k%5?0xc1e1ff:theme.secondary);
 }
 // Distant orbital residential stacks and illuminated landing decks.
 for(int j=0;j<48;j++){
  double a=j*tau/48;
  double x=std::fmod(283.*j-d*.32+8000.,420.)-50;
  double tip=35+(scramble(j)%18);
  auto tower=[&](double r,double h,double width,unsigned c){
   mesh.quad(polar(x-width,a-.032,r),polar(x+width,a-.032,r),polar(x+width,a-.032,h),polar(x-width,a-.032,h),c);
   mesh.quad(polar(x-width,a-.032,r),polar(x-width,a+.032,r),polar(x-width,a+.032,h),polar(x-width,a-.032,h),shade(c,.66));
   mesh.quad(polar(x-width,a-.032,r),polar(x-width,a+.032,r),polar(x+width,a+.032,r),polar(x+width,a-.032,r),shade(c,1.25));
  };
  tower(tip,80,4,0x192343);
  for(int k=0;k<6;k++)tower(tip+1+3*k,tip+1.4+3*k,4.12,k%3?theme.hull:theme.secondary);
 }
 // A gas giant and inclined rings beyond the observation bays.
 Point centre{114,112*cos(time*.016),112*sin(time*.016)+28};
 auto globe=[&](double u,double v){
  return centre+Point{cos(u)*cos(v),sin(u)*cos(v),sin(v)}*78;
 };
 for(int i=0;i<48;i++){
  double a=tau*i/48,b=a+tau/48;
  for(int j=-12;j<12;j++){
   double y=j*tau/48,z=y+tau/48;
   unsigned hue=j%6==0?theme.secondary:j%3?theme.accent:0xd7eaff;
   double brightness=.15+.62*std::max(0.,sin(y)*.7-cos(a)*cos(y)*.65);
   mesh.quad(globe(a,y),globe(a,z),globe(b,z),globe(b,y),shade(hue,std::round(brightness*8)/8));
  }
  auto ring=[&](double u,double r){return centre+Point{cos(u),.94*sin(u),.34*sin(u)}*r;};
  for(int k:{0,1,3,5,6}){
   double r=88+4*k;
   mesh.quad(ring(a,r),ring(a,r+3),ring(b,r+3),ring(b,r),k%2?theme.secondary:shade(theme.accent,.55));
  }
 }
}
}

namespace SR {
// The outer tips cover precisely the angular interval tested by Gate::bladeAt.
template<class Mesh>
void rotor(const Course& course,double distance,const Gate& g,Mesh& mesh){
 auto s=course.view(distance,g.x);
 auto p=[&](double angle,double radius,double x=0.){
  return s.map(polar(g.x+x,angle,radius));
 };
 for(int k=0;k<24;k++){
  double a=k*tau/24,b=a+tau/24;
  mesh.quad(p(a,0,-.95),p(a,1.6,-.45),p(b,1.6,-.45),p(b,0,-.95),k%2?0x323953:0x626780);
  mesh.quad(p(a,.72,-.88),p(a,.93,-.88),p(b,.93,-.88),p(b,.72,-.88),0xff6423);
 }
 for(int j=0;j<g.blades;j++){
  double a=g.a+j*tau/g.blades;
  for(int k=0;k<9;k++){
   double u=k/9.,v=(k+1)/9.;
   auto edge=[&](double t,double w){
    double sweep=std::max(0.,.81-t);
    return p(a+(g.spin<0?1:-1)*sweep*sweep*.65+g.width*w,1.4+8.6*t,.36*w);
   };
   auto strip=[&](double l,double h,unsigned color){
    mesh.quad(edge(u,l),edge(u,h),edge(v,h),edge(v,l),color);
   };
   strip(-1,-.85,0xff4324);strip(-.85,.58,k==7?0xffb337:0x343e5b);
   strip(.58,.91,k==7?0x191525:0x828fa7);strip(.91,1,0xff7452);
  }
 }
}
}

namespace SR {
template<class Mesh>
void orbitalView(double distance,double time,Mesh& mesh){
 // Keep the planet far beyond the frames with slower motion than local traffic.
 for(unsigned j=1;j<=980;j++){
  unsigned h=scramble(j);
  Point at=polar(double(h%2400)-300.,(h>>13)*.00017,900);
  Point v{0,0,j%7==0?3.:1.5},u{2,2,0};
  mesh.quad(at-v,at-u,at+v,at+u,j%4?0xcbe7ff:0x7385ad);
 }
 Point centre{760.-distance*.026,613,134};
 auto globe=[&](double a,double b){
  return centre+Point{cos(a)*cos(b),sin(a)*cos(b),sin(b)}*156;
 };
 for(int k=0;k<56;k++){
  double a=tau*k/56,b=a+tau/56;
  for(int j=-14;j<14;j++){
   double y=tau*j/56,z=y+tau/56;
   double light=std::clamp(.92*sin(y)-.2*cos(a)-.5*sin(a)*cos(y),0.,1.);
   double clouds=sin(a*6+3*cos(y*9))+sin(y*21+sin(a*11));
   unsigned base=clouds>1.08?0xe1f9ff:0x328eea;
   unsigned level=unsigned(light*12);
   mesh.quad(globe(a,y),globe(a,z),globe(b,z),globe(b,y),
    level==0?0x09152c:shade(base,.075+level/13.));
  }
 }
 // Keel, cargo modules, bridge, navigation lamps and engine trails.
 auto box=[&](Point c,Point h,unsigned col){
  Point x{h.x,0,0},y{0,h.y,0},z{0,0,h.z};
  for(double t:{-1.,1.}){
   Point a=c+x*t,b=c+y*t,e=c+z*t;
   mesh.quad(a-y-z,a+y-z,a+y+z,a-y+z,shade(col,.56));
   mesh.quad(b-x-z,b+x-z,b+x+z,b-x+z,col);
   mesh.quad(e-x-y,e+x-y,e+x+y,e-x+y,shade(col,t>0?1.18:.42));
  }
 };
 for(int i=0;i<2;i++){
  double sign=i==0?1.:-1.;
  Point ship{340.-std::fmod(distance*.57+time*5+i*255,510.),sign*(92.+i*44),-38.+i*74};
  box(ship,{33,5,3},0x7489a0);
  box(ship+Point{21,0,4},{6,4,2},0xe3ebed);
  box(ship+Point{22,0,4},{4,4.2,.5},0x63faff);
  for(int j=0;j<6;j++){
   box(ship+Point{-20.+6*j,0,0},{2.65,6,5},j%3==0?0xd4712e:0x334768);
   box(ship+Point{-20.+6*j,0,2},{1.75,6.15,.24},0xffde8d);
  }
  for(double y:{-3.,3.}){
   box(ship+Point{-31,y,0},{5,2,2},0x354461);
   box(ship+Point{-39,y,0},{4,1,1},0x4eefff);
  }
 }
}
}
