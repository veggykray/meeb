#include "Ring.h"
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
void ARingPilot::CalcCamera(float,FMinimalViewInfo& View){
 // Both modes track the ship around the tunnel. Follow rolls with the ship, keeping it
 // at the bottom. Fixed keeps the world upright; the ship appears near the screen edge
 // in the direction of its position around the tunnel.
 double S=sin(Run.angle),C=cos(Run.angle);
 SR::Point Ship=Run.player();
 // Wider view: 108 at cruise, opening further with boost.
 View.FOV=float(FMath::Clamp(108.+.35*(Run.speed-36),100.,122.));
 // Keep the ship in the same part of the screen as the field of view changes.
 double Up=CamUp*tan(View.FOV*SR::tau/720.)/tan(108.*SR::tau/720.);
 View.Location=FVector(-CamBack,Ship.y*100-Up*S,Ship.z*100+Up*C);
 View.Rotation=FRotator(0,0,-RollAngle*360/SR::tau);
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
 auto Line=[World](SR::Point A,SR::Point B,FColor Col,float Width=3){
  DrawDebugLine(World,Pos(A),Pos(B),Col,false,0,0,Width);
 };
 auto Quad=[World](SR::Point A,SR::Point B,SR::Point C,SR::Point D,FColor Col){
  TArray<FVector> V{Pos(A),Pos(B),Pos(C),Pos(D)};
  TArray<int32> I{0,1,2,0,2,3,2,1,0,3,2,0};
  DrawDebugMesh(World,V,I,Col,false,0,0);
 };
 auto Ring=[Line](double X,double R,FColor Col,float Width,int N=48){
  for(int J=0;J<N;J++){
   double A=J*SR::tau/N,B=(J+1)*SR::tau/N;
   Line(SR::polar(X,A,R),SR::polar(X,B,R),Col,Width);
  }
 };
 constexpr int Sides=32;
 constexpr double Step=SR::tau/Sides;
 for(int J=0;J<Sides;J++){
  double A=J*Step,B=A+Step;
  uint8 Grey=J%2?32:42;
  Quad(SR::polar(-34,A,10),SR::polar(1000,A,10),SR::polar(1000,B,10),SR::polar(-34,B,10),FColor(Grey,Grey+6,Grey+14));
  Line(SR::polar(-33,A,9.89),SR::polar(1000,A,9.89),J==0?Gold:FColor(64,87,108),J==0?6:2);
  for(int K=-3;K<18;K++){
   double X=10*K-fmod(Run.distance,10.);
   bool Major=(K+int(Run.distance/10))%5==0;
   Line(SR::polar(X,A,9.88),SR::polar(X,B,9.88),Major?Ice:FColor(102,123,148),Major?6:3);
  }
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
  DrawDebugSphere(World,Pos(D.p),83,10,Danger,false,0,0,5);
  DrawDebugSolidBox(World,FBox::BuildAABB(Pos(D.p),FVector(40)),Gold,FTransform::Identity,false,0);
 }
 for(auto B:Run.beams)Line(B.a,B.b,B.type==0?Ice:B.type==1?Gold:B.type==3?White:Mint,B.type==3?14:8);
 // Laser bolts: bright magenta bolt with a white core.
 for(auto B:Run.bolts){
  SR::Point Tail=B.p-B.dir*2.2;
  Line(B.p-B.dir*4.5,B.p,Laser,26);
  Line(B.p-B.dir*4.5,B.p,White,10);
 }
 // Missiles: gold body with a short trail.
 for(auto S:Run.shots){
  DrawDebugSphere(World,Pos(S.p),70,8,Gold,false,0,0,8);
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
 DrawDebugSolidBox(World,FBox::BuildAABB(Pos(P),FVector(75,25,25)),Run.hit>0?Danger:Ice,FTransform::Identity,false,0);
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
  auto C=Project(Pos(R.player()));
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
 Mark(Project(Pos(Aim)),16*S,Ice);
 if(auto* D=R.find(M);D&&R.ammo)Mark(Project(Pos(D->p)),21*S,Gold);
 if(!Pilot->Started||R.hp<=0){
  DrawRect(FLinearColor(0,0,0,.88f),0,H*.4f,W,H*.2f);
  Label(R.hp<=0?TEXT("HULL LOST    /    T TO RETRY"):TEXT("SLIPRING    /    SPACE TO FLY"),W*.28f,H*.44f,Ice);
  Label(TEXT("Mouse left / right of centre spins the ship round the tunnel   /   Left boost   /   Right brake"),W*.18f,H*.51f,FColor::White);
 }
}
