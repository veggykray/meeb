#pragma once
#include "Course.h"
namespace SR {
// Fixed 30 m chunks in absolute route coordinates. The engine recycles these
// behind the camera. Physical fittings keep their size as the bore expands.
constexpr unsigned ceramic=0xebe7dd, inset=0x233448, edge=0x96aabc,
 alloy=0x617993, amber=0xff8626, neon=0x21e7ff, lamp=0xffe7bc;
template<class M>
void pearl(const Course& course,int start,M& mesh){
 for(int x=start;x<start+30;x+=10){
  auto mid=course.visual(x+5);
  bool window=mid.section->windows||(x>=50&&x<190);
  double radius=10*mid.scale;
  auto p=[&](double u,double a,double depth){
   auto s=course.visual(x+u);
   return s.centre+polar(x+u,a,10*s.scale-depth);
  };
  auto patch=[&](double u,double v,double a,double b,double h,double end,unsigned col){
   mesh.quad(p(u,a,h),p(v,a,end),p(v,b,end),p(u,b,h),col);
  };
  for(int j=0;j<64;j++){
   double a=j*tau/64,b=(j+1)*tau/64;
   bool port=window&&((j>=9&&j<23)||(j>=43&&j<53));
   if(port){
    // Heavy stepped window surrounds, with narrow mullions every forty metres.
    if(x%40==0||x==50){
     patch(0,.52,a,b,.24,.24,inset);
     patch(.08,.18,a,b,.27,.27,edge);
    }
    if(j==9||j==43||j==22||j==52){
     double t=(j==9||j==43)?a:b-.026;
     patch(0,10,t,t+.026,.14,.14,alloy);
     patch(0,10,t+.01,t+.016,.16,.16,neon);
    }
    continue;
   }
   bool rail=j%8==0;
   patch(0,10,a,b,-.44,-.44,inset);
   if(rail){
    // Round, recessed energy mains with armoured couplings.
    auto tube=[&](double u,double v,double r,unsigned col){
     auto pipe=[&](double t,double w){
      double z=(a+b)*.5;
      return p(t,z,-.02)+polar(0,z+w,r);
     };
     for(int k=0;k<12;k++){
      double q=k*tau/12,s=(k+1)*tau/12;
      mesh.quad(pipe(u,q),pipe(u,s),pipe(v,s),pipe(v,q),col);
     }
    };
    tube(0,10,.24,neon);
    tube(.4,1.45,.42,alloy);
    tube(.48,.68,.47,inset);
    tube(1.14,1.26,.46,amber);
    for(double t:{a,b-.011})patch(0,10,t,t+.011,.12,.12,edge);
    continue;
   }
   double seam=.038/radius;
   patch(.09,9.91,a+seam,b-seam,0,0,j%4?ceramic:0xd4dce0);
   patch(.012,.09,a,b,-.18,0,edge);
   patch(9.91,9.988,a,b,0,-.18,alloy);
   for(double t:{a,b-seam})patch(.09,9.91,t,t+seam,-.018,-.018,edge);
   if(j%8==4){
    patch(1.,9.,a+.032,b-.032,.032,.032,inset);
    patch(1.3,8.7,a+.043,b-.043,.055,.055,lamp);
   }
   if(j%8==2&&x%30==0){
    for(int n=0;n<3;n++){
     double u=2.+n*.62;
     mesh.quad(p(u,a+.025,.052),p(u+.37,a+.025,.052),
               p(u+.94,b-.025,.052),p(u+.57,b-.025,.052),amber);
    }
   }
   if(x%60==0){
    patch(0,.38,a,b,.15,.57,edge);
    patch(.38,1.6,a,b,.57,.57,inset);
    patch(1.6,2,a,b,.57,.15,alloy);
    patch(.62,.74,a,b,.60,.60,j%4?alloy:neon);
   }
  }
  // Airlock doors and a metre-high guardrail on a circumferential service walk.
  if(x%90==30){
   for(int side:{0,2,4,6}){
    double a=(side+.54)*tau/8;
    auto slab=[&](double u,double v,double l,double r,double h,unsigned col){
     patch(u,v,a+l/radius,a+r/radius,h,h,col);
    };
    slab(2,4.6,-1.1,1.1,.10,inset);
    slab(2.18,4.5,-.82,.82,.12,alloy);
    slab(2.18,4.5,-.026,.026,.15,inset);
    slab(4.28,4.38,-.66,.66,.16,neon);
    slab(1.84,2.06,-3,3,1.25,edge);
    for(double w:{.58,1.08})slab(2+w,2.06+w,-3,3,1.23,amber);
    for(int n=-3;n<=3;n++)slab(2,3.12,n-.035,n+.035,1.22,inset);
   }
  }
 }
}
}
