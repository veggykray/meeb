#include "Ring.h"
#include "Misc/ConfigCacheIni.h"
#include "Camera/CameraTypes.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Slipring, "Slipring");

namespace {
FVector Pos(SR::Point P){return FVector(P.x,P.y,P.z)*100.;}
const FColor Ice(60,220,255), Gold(255,174,36), Danger(255,55,78), Mint(60,255,170);
const FColor Laser(255,80,255), ShieldCol(90,170,255), White(255,255,255);
// Close chase camera: 600 behind the ship and 320 inward toward the tunnel axis at cruise FOV.
constexpr double CamBack=600, CamUp=320;
}

ARingMode::ARingMode(){
 DefaultPawnClass=ARingPilot::StaticClass();
 HUDClass=ARingHUD::StaticClass();
}
ARingPilot::ARingPilot(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}
void ARingPilot::BeginPlay(){
 Super::BeginPlay();
 FString Layout;
 if(!GConfig->GetString(TEXT("Slipring.Course"),TEXT("Layout"),Layout,GGameIni)
    || !Course.load(TCHAR_TO_UTF8(*Layout))){
  UE_LOG(LogTemp,Warning,TEXT("Invalid Slipring.Course layout. Using straight practice tube."));
 }
}
FVector ARingPilot::CoursePosition(SR::Point P) const{
 return Pos(Course.relative(Run.distance,P.x).map(P));
}
void ARingPilot::CalcCamera(float,FMinimalViewInfo& View){
 // Both modes track the ship around the tunnel. Follow rolls with the ship, keeping it
 // at the bottom. Fixed keeps the world upright; the ship appears near the screen edge
 // in the direction of its position around the tunnel.
 double S=sin(Run.angle),C=cos(Run.angle);
 SR::Point Ship=Run.player()*Course.sample(Run.distance).scale;
 // Wider view: 108 at cruise, opening further with boost.
 View.FOV=float(FMath::Clamp(108.+.35*(Run.speed-36),100.,122.));
 // Keep the ship in the same part of the screen as the field of view changes.
 double Up=CamUp*tan(View.FOV*SR::tau/720.)/tan(108.*SR::tau/720.);
 // Match the local curve and changing lane radius at the camera too.
 SR::Point Rear=Run.player();
 Rear.x=-CamBack/100.;
 View.Location=CoursePosition(Rear)+FVector(0,-Up*S,Up*C);
 FVector Focus=Pos(Ship)+FVector(0,-Up*S,Up*C);
 FRotator Heading=(Focus-View.Location).Rotation();
 View.Rotation=FRotator(Heading.Pitch,Heading.Yaw,-RollAngle*360/SR::tau);
 View.bConstrainAspectRatio=false;
}
void ARingPilot::Tick(float Seconds){
 Super::Tick(Seconds);
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 if(!CursorReady){
  // Keep the cursor free to move anywhere in the window (captured, but not locked)
  // and visible, so it can sit at the window edge for full spin speed.
  PC->bShowMouseCursor=true;
  if(UGameViewportClient* VC=GetWorld()?GetWorld()->GetGameViewport():nullptr){
   VC->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
   VC->SetMouseLockMode(EMouseLockMode::DoNotLock);
  }
  FInputModeGameOnly Mode;
  Mode.SetConsumeCaptureMouseDown(false);
  PC->SetInputMode(Mode);
  CursorReady=true;
 }
 auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
 if(Press(EKeys::C))Follow=!Follow;
 if(Press(EKeys::Up))Sensitivity=FMath::Min(3.,Sensitivity+.1);
 if(Press(EKeys::Down))Sensitivity=FMath::Max(.1,Sensitivity-.1);
 if(Press(EKeys::T)){Run=SR::Run{};RollAngle=0;Started=true;}
 if(Press(EKeys::SpaceBar))Started=!Started;
 double Dt=FMath::Min(.1,double(Seconds));
  if(Started){
  float MX=0,MY=0;int VW=0,VH=0;
  PC->GetViewportSize(VW,VH);
  bool HaveMouse=VW>0&&VH>0&&PC->GetMousePosition(MX,MY);
  SR::Input Keys{};
  Keys.boost=Down(EKeys::LeftMouseButton);Keys.brake=Down(EKeys::RightMouseButton);
  Keys.q=Down(EKeys::Q);Keys.w=Press(EKeys::W);Keys.e=Press(EKeys::E);Keys.r=Press(EKeys::R);
  if(HaveMouse){
   // Horizontal offset from the centre, -1 at the left edge .. +1 at the right edge.
   double Ox=(MX-VW*.5)/(VW*.5);
   MouseX=Ox;MouseY=(MY-VH*.5)/(VH*.5);MouseValid=true;
   Keys.steer=true;
   Keys.turn=FMath::Clamp(Ox,-1.,1.)*Sensitivity;
  }else{
   MouseValid=false;
   float X=0,Y=0;PC->GetInputMouseDelta(X,Y);
   Keys.dx=X*Sensitivity;
  }
  int N=FMath::Max(1,FMath::CeilToInt(Dt*120));
  Keys.dx/=N;
  for(int J=0;J<N;J++){
   Run.step(Dt/N,Keys);
   Keys.w=Keys.e=Keys.r=false;
  }
 }
 // Follow: roll with the ship. Fixed: ease back to upright.
 double RollTarget=Follow?Run.angle:0.;
 RollAngle+=std::remainder(RollTarget-RollAngle,SR::tau)*(1-exp(-15*Dt));
 RenderCourse();
}
void ARingPilot::RenderCourse(){
 auto* World=GetWorld();
 auto Line=[World,this](SR::Point A,SR::Point B,FColor Col,float Width=3){
  DrawDebugLine(World,CoursePosition(A),CoursePosition(B),Col,false,0,0,Width);
 };
 auto Quad=[World,this](SR::Point A,SR::Point B,SR::Point C,SR::Point D,FColor Col){
  TArray<FVector> V{CoursePosition(A),CoursePosition(B),CoursePosition(C),CoursePosition(D)};
  TArray<int32> I{0,1,2,0,2,3,2,1,0,3,2,0};
  DrawDebugMesh(World,V,I,Col,false,0,0);
 };
 auto Ring=[Line](double X,double R,FColor Col,float Width,int N=48){
  for(int J=0;J<N;J++){
   double A=J*SR::tau/N,B=(J+1)*SR::tau/N;
   Line(SR::polar(X,A,R),SR::polar(X,B,R),Col,Width);
  }
 };
 // Stream only the visible span. Batch panels by colour, not one mesh per tile.
 constexpr int Sides=32;
 constexpr double Step=SR::tau/Sides;
 TArray<FVector> Panels[2];
 TArray<int32> Faces[2];
 double Start=-10.-fmod(Run.distance,5.);
 for(int K=0;K<46;K++){
  double X=Start+K*5.;
  auto NearSlice=Course.relative(Run.distance,X);
  auto FarSlice=Course.relative(Run.distance,X+5.);
  auto Mid=Course.sample(Run.distance+X+2.5);
  int Station=FMath::RoundToInt(Run.distance+X);
  bool Port=Mid.section->windows && Station%30!=0;
  for(int J=0;J<Sides;J++){
   double A=J*Step,B=A+Step;
   auto V0=Pos(NearSlice.map(SR::polar(X,A,10)));
   auto V1=Pos(FarSlice.map(SR::polar(X+5,A,10)));
   auto V2=Pos(FarSlice.map(SR::polar(X+5,B,10)));
   auto V3=Pos(NearSlice.map(SR::polar(X,B,10)));
   if(!Port||J%8<2){
    auto& V=Panels[J%2];
    auto& I=Faces[J%2];
    int32 N=V.Num();
    V.Add(V0);V.Add(V1);V.Add(V2);V.Add(V3);
    I.Append({N,N+1,N+2,N,N+2,N+3,N+2,N+1,N,N+3,N+2,N});
   }else if(J%8==4){
    // Sparse fixed points beyond the cutouts for parallax.
    double Z=45.+20.*sin(Station*1.7+J);
    FVector Star=Pos(NearSlice.map(SR::polar(X,A+.27*sin(Station+J),Z)));
    DrawDebugPoint(World,Star,3,White,false,0);
   }
   if(J%4==0)DrawDebugLine(World,V0,V1,J==0?Gold:FColor(80,110,145),false,0,0,J==0?6:2);
  }
  if(Station%10==0){
   bool Join=NearSlice.remaining==NearSlice.section->length;
   Ring(X,9.88,Join?Mint:Station%50==0?Ice:FColor(102,123,148),Join?9:4,Sides);
  }
 }
 for(int J=0;J<2;J++){
  uint8 Grey=J?32:42;
  DrawDebugMesh(World,Panels[J],Faces[J],FColor(Grey,Grey+6,Grey+14),false,0);
 }
 // R shockwave: several expanding rings racing down the tunnel, plus a flash.
 if(Run.shock>0){
  double T=1.2-Run.shock;
  for(int K=0;K<4;K++){
   double X=T*110-K*7;
   if(X<-6)continue;
   double R=std::min(9.8,2.0+T*14-K*1.2);
   FColor Col=K==0?White:(K%2?Gold:Mint);
   Ring(X,std::max(1.0,R),Col,K==0?40:22);
   Ring(X+.6,std::max(1.0,R*.8),Col,10);
  }
 }
 if(Run.flash>0){
  for(int J=0;J<Sides;J++){
   double A=J*Step,B=A+Step;
   Line(SR::polar(-2,A,9.6),SR::polar(6,A,9.6),White,60);
   Line(SR::polar(0,A,9.5),SR::polar(0,B,9.5),White,80);
  }
 }
 for(auto G:Run.gates){
  for(int J=0;J<24;J++){
   double A=G.a+1.05+(SR::tau-2.1)*J/24,B=A+(SR::tau-2.1)/24;
   Quad({G.x,0,0},SR::polar(G.x,A,10),SR::polar(G.x,B,10),{G.x,0,0},FColor(115,30,47));
   Line(SR::polar(G.x,A,1),SR::polar(G.x,A,10),Danger,5);
  }
  for(double A:{G.a-1.05,G.a+1.05})Line({G.x,0,0},SR::polar(G.x,A,10),Mint,15);
 }
 for(auto D:Run.drones){
  DrawDebugSphere(World,CoursePosition(D.p),83,10,Danger,false,0,0,5);
  DrawDebugSolidBox(World,FBox::BuildAABB(CoursePosition(D.p),FVector(40)),Gold,FTransform::Identity,false,0);
 }
 for(auto B:Run.beams)Line(B.a,B.b,B.type==0?Ice:B.type==1?Gold:B.type==3?White:Mint,B.type==3?14:8);
 // Laser bolts: bright magenta bolt with a white core.
 for(auto B:Run.bolts){
  Line(B.p-B.dir*4.5,B.p,Laser,26);
  Line(B.p-B.dir*4.5,B.p,White,10);
 }
 // Missiles: gold body with a short trail.
 for(auto S:Run.shots){
  DrawDebugSphere(World,CoursePosition(S.p),70,8,Gold,false,0,0,8);
  double L=S.v.length();
  if(L>1e-6)Line(S.p,S.p-S.v*(3.2/L),FColor(255,120,30),16);
 }
 auto P=Run.player();
 auto Nose=P+SR::Point{1.35,0,0};
 for(double Sign:{-1.,1.}){
  auto Wing=P+SR::Point{-.65,Sign*cos(Run.angle),Sign*sin(Run.angle)};
  Line(Nose,Wing,Ice,12);Line(Wing,P,FColor::White,9);
  Line(Wing,Wing+SR::Point{-.06*Run.speed,0,0},Run.speed>40?Gold:Ice,6);
 }
 DrawDebugSolidBox(World,FBox::BuildAABB(CoursePosition(P),FVector(75,25,25)),Run.hit>0?Danger:Ice,FTransform::Identity,false,0);
 // E shield: glowing bubble of rings around the ship, blinking when about to end.
 if(Run.shield>0&&(Run.shield>.8||fmod(Run.clock,.16)<.1)){
  double Pulse=2.3+.15*sin(Run.clock*9);
  for(int K=0;K<3;K++){
   double X=(K-1)*1.3;
   double R=Pulse*sqrt(std::max(0.,1.-X*X/(2.6*2.6)));
   for(int J=0;J<28;J++){
    double A=J*SR::tau/28,B=(J+1)*SR::tau/28;
    SR::Point C0=P+SR::Point{X,cos(A)*R,sin(A)*R};
    SR::Point C1=P+SR::Point{X,cos(B)*R,sin(B)*R};
    Line(C0,C1,K==1?White:ShieldCol,K==1?5:9);
   }
  }
  for(int J=0;J<8;J++){
   double A=J*SR::tau/8;
   SR::Point O{0,cos(A)*Pulse,sin(A)*Pulse};
   Line(P+SR::Point{-2.4,0,0}+O*.3,P+SR::Point{2.4,0,0}+O*.3,ShieldCol,4);
  }
 }
}
void ARingHUD::DrawHUD(){
 Super::DrawHUD();
 auto* PC=GetOwningPlayerController();
 auto* Pilot=Cast<ARingPilot>(PC->GetPawn());
 if(!Pilot||!Canvas)return;
 auto& R=Pilot->Run;
 float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Clamp(W/1400.f,.75f,2.f);
 auto Label=[this,S](FString Msg,float X,float Y,FColor Col){
  DrawText(Msg,FLinearColor(Col),X,Y,GEngine->GetMediumFont(),S);
 };
 Label(FString::Printf(TEXT("SLIPRING   /   %s     %04d m     %02d m/s     HULL %d/5     KILLS %d"),
 Pilot->Follow?TEXT("FOLLOW"):TEXT("FIXED"),int(R.distance),int(R.speed),R.hp,R.kills),22,18,R.hit>0?Danger:Ice);
 auto Here=Pilot->Course.sample(R.distance);
 auto Next=Pilot->Course.sample(R.distance+Here.remaining+.01);
 Label(FString::Printf(TEXT("%s   /   %d m TO %s"),
  UTF8_TO_TCHAR(Here.section->name.data()),FMath::CeilToInt(Here.remaining),
  UTF8_TO_TCHAR(Next.section->name.data())),22,18+26*S,Mint);
 FString ShieldText=R.shield>0?FString::Printf(TEXT("ON %.1fs"),R.shield):R.shieldCd>0?FString::Printf(TEXT("%.1fs"),R.shieldCd):FString(TEXT("READY"));
 Label(FString::Printf(TEXT("Q  LASER       W  MISSILES %d/3       E  SHIELD %s       R  SHOCKWAVE %d%%"),R.ammo,*ShieldText,int(R.charge)),22,H-65*S,Mint);
 Label(FString::Printf(TEXT("C  CAMERA     SPACE  START / PAUSE     T  RESET     UP / DOWN  SENS %.1f"),Pilot->Sensitivity),22,H-36*S,FColor::White);
 // Steering meter: mouse offset from the centre sets spin speed.
 if(Pilot->MouseValid){
  float CX=W*.5f,CY=H-92*S,Half=120*S;
  DrawRect(FLinearColor(1,1,1,.18f),CX-Half,CY,Half*2,6*S);
  DrawRect(FLinearColor(1,1,1,.5f),CX-1,CY-4*S,2,14*S);
  float T=float(FMath::Clamp(Pilot->MouseX,-1.,1.));
  DrawRect(FLinearColor(Ice),CX+T*Half-4*S,CY-5*S,8*S,16*S);
 }
 // Shockwave flash over the whole screen at the start of the blast.
 if(R.flash>0)DrawRect(FLinearColor(1,1,1,float(FMath::Clamp(R.flash/.35,0.,1.))*.55f),0,0,W,H);
 if(R.shield>0){
  auto C=Project(Pilot->CoursePosition(R.player()));
  for(int J=0;J<40;J++){
   double A=J*SR::tau/40,B=(J+1)*SR::tau/40;
   float RR=70*S;
   DrawLine(C.X+RR*cos(A),C.Y+RR*sin(A),C.X+RR*cos(B),C.Y+RR*sin(B),FLinearColor(ShieldCol),3);
  }
 }
 int M=R.nearestAhead();
 auto Mark=[this](FVector V,float Radius,FColor Col){
  for(int J=0;J<24;J++){
   double A=J*SR::tau/24,B=(J+1)*SR::tau/24;
   DrawLine(V.X+Radius*cos(A),V.Y+Radius*sin(A),V.X+Radius*cos(B),V.Y+Radius*sin(B),FLinearColor(Col),2);
  }
 };
 auto Aim=R.player();Aim.x=22;
 Mark(Project(Pilot->CoursePosition(Aim)),16*S,Ice);
 if(auto* D=R.find(M);D&&R.ammo)Mark(Project(Pilot->CoursePosition(D->p)),21*S,Gold);
 if(!Pilot->Started||R.hp<=0){
  DrawRect(FLinearColor(0,0,0,.88f),0,H*.4f,W,H*.2f);
  Label(R.hp<=0?TEXT("HULL LOST    /    T TO RETRY"):TEXT("SLIPRING    /    SPACE TO FLY"),W*.28f,H*.44f,Ice);
  Label(TEXT("Mouse left / right of centre spins the ship round the tunnel   /   Left boost   /   Right brake"),W*.18f,H*.51f,FColor::White);
 }
}
