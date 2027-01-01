#include "Ring.h"
#include "PearlMesh.h"
#include "TransitKit.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Scenery.h"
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
// One two-sided mesh submission per palette entry.
struct FTrackBatch {
 TArray<FVector> Vertices;
 TArray<int32> Indices;
};
struct FTrackMesh {
 TMap<uint32,FTrackBatch> Batches;
 void quad(SR::Point A,SR::Point B,SR::Point C,SR::Point D,unsigned Color){
  auto& Batch=Batches.FindOrAdd(Color);
  int32 N=Batch.Vertices.Num();
  Batch.Vertices.Append({Pos(A),Pos(B),Pos(C),Pos(D)});
  Batch.Indices.Append({N,N+1,N+2,N,N+2,N+3,N+2,N+1,N,N+3,N+2,N});
 }
 void Draw(UWorld* World){
  for(auto& Entry:Batches){
   uint32 RGB=Entry.Key;
   FColor Tint((RGB>>16)&255,(RGB>>8)&255,RGB&255);
   DrawDebugMesh(World,Entry.Value.Vertices,Entry.Value.Indices,Tint,false,0,0);
  }
 }
};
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
 RotorAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("Rotor"));
 RotorAudio->SetupAttachment(RootComponent);
 RotorAudio->bAutoActivate=false;
}
void ARingPilot::BeginPlay(){
 Super::BeginPlay();
 Run.beginLevel();
 LoadTransit();
 if(auto* SurfaceMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Transit07.M_Transit07"))){
  for(int32 K=0;K<14;K++){
   auto* Piece=NewObject<UProceduralMeshComponent>(this);
   Piece->SetupAttachment(RootComponent);
   Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Piece->SetCastShadow(false);
   Piece->SetMaterial(0,SurfaceMaterial);
   Piece->RegisterComponent();
   PearlParts.Add(Piece);
   Stations.Add(-999);
  }
  for(int32 K=0;K<7;K++){
   auto* Light=NewObject<UPointLightComponent>(this);
   Light->SetupAttachment(RootComponent);
   Light->SetMobility(EComponentMobility::Movable);
   Light->SetCastShadows(false);
   Light->SetAttenuationRadius(7800.f);
   // Explicit inverse-square lighting, no viewport-dependent auto exposure.
   Light->SetIntensityUnits(ELightUnits::Candelas);
   Light->SetIntensity(1100.f);
   Light->SetSourceRadius(270.f);
   Light->RegisterComponent();
   PearlLights.Add(Light);
  }
 }
 FString Layout;
 if(!GConfig->GetString(TEXT("Slipring.Course"),TEXT("Layout"),Layout,GGameIni)
    || !Course.load(TCHAR_TO_UTF8(*Layout))){
  UE_LOG(LogTemp,Warning,TEXT("Invalid Slipring.Course layout. Using straight practice tube."));
 }
}
FVector ARingPilot::CoursePosition(SR::Point P) const{
 return Pos(Course.view(Run.distance,P.x).map(P));
}
void ARingPilot::CalcCamera(float,FMinimalViewInfo& View){
 // Both modes track the ship around the tunnel. Follow rolls with the ship, keeping it
 // at the bottom. Fixed keeps the world upright; the ship appears near the screen edge
 // in the direction of its position around the tunnel.
 double S=sin(Run.angle),C=cos(Run.angle);
 SR::Point Ship=Run.player()*Course.visual(Run.distance).scale;
 if(Inspect){
  View.Location=FVector(-100.*Run.distance,0,-1970);
  View.Rotation=FRotator(3.434,0,0);
  View.FOV=96;
  View.bConstrainAspectRatio=false;
  return;
 }
 // Match the camera to the 60 m bore, then ease into the established chase view.
 double Mix=FMath::Clamp((150.-Run.distance)/50.,0.,1.);
 Mix=Mix*Mix*(3.-2.*Mix);
 // Wider view: 108 at cruise, opening further with boost.
 View.FOV=float(FMath::Clamp(108.+.35*(Run.speed-36),100.,122.));
 // Keep the ship in the same part of the screen as the field of view changes.
 double Up=CamUp*tan(View.FOV*SR::tau/720.)/tan(108.*SR::tau/720.);
 // Match the local curve and changing lane radius at the camera too.
 SR::Point Rear=Run.player();
 double Tight=FMath::Min(1.,Course.visual(Run.distance).scale);
 Tight*=1.+.33*FMath::Max(0.,Course.visual(Run.distance).scale-1.);
 Up*=Tight;
 Rear.x=-CamBack*Tight/100.;
 Rear.x=FMath::Lerp(Rear.x,-20.,Mix);
 View.FOV-=float(12.*Mix);
 Up=FMath::Lerp(Up,670.,Mix);
 View.Location=CoursePosition(Rear)+FVector(0,-Up*S,Up*C);
 FVector Focus=Pos(Ship)+FVector(0,-Up*S,Up*C);
 Focus+=FVector(0,-120*S,120*C)*Mix;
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
 if(Press(EKeys::F2)&&TransitRoot&&Run.distance<.01){
  Inspect=!Inspect;
  PC->bShowMouseCursor=!Inspect;
 }
 if(Press(EKeys::SpaceBar)&&Inspect){Inspect=false;Started=false;PC->bShowMouseCursor=true;}
 if(Press(EKeys::T)&&Inspect){Inspect=false;PC->bShowMouseCursor=true;}
 if(Press(EKeys::C))Follow=!Follow;
 if(Press(EKeys::Up))Sensitivity=FMath::Min(3.,Sensitivity+.1);
 if(Press(EKeys::Down))Sensitivity=FMath::Max(.1,Sensitivity-.1);
 if(Press(EKeys::T)){Run.beginLevel();RollAngle=0;Started=true;}
 if(Press(EKeys::Enter)&&Run.hp<=0){Run.retry();RollAngle=0;Started=true;}
 if(Press(EKeys::SpaceBar)&&!Run.complete)Started=!Started;
 double Dt=FMath::Min(.1,double(Seconds));
  if(Started&&!Inspect){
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
 FanAudio();
}
void ARingPilot::FanAudio(){
 const SR::Gate* Fan=nullptr;
 for(auto& G:Run.gates)if(G.kind==SR::Device::Fan){Fan=&G;break;}
 if(!Started||Inspect||Run.hp<=0||Run.complete||!Fan){
  if(RotorSound&&RotorAudio->IsPlaying())RotorAudio->Stop();
  return;
 }
 constexpr int Rate=24000;
 if(!RotorSound){
  RotorSound=NewObject<USoundWaveProcedural>(this);
  RotorSound->SetSampleRate(Rate);
  RotorSound->NumChannels=1;
  RotorSound->Duration=INDEFINITELY_LOOPING_DURATION;
  RotorAudio->SetSound(RotorSound);
 }
 // Flutter at blade-pass frequency. Keep the queue short for braking and pause.
 if(!RotorAudio->IsPlaying())RotorSound->ResetAudio();
 if(RotorSound->GetAvailableAudioByteCount()<Rate/6){
  int16 Buffer[2400];
  double Hz=54+FMath::Abs(Fan->spin)*16+Run.speed*.48;
  double Proximity=FMath::Clamp(1.-Fan->x/165.,0.,1.);
  int32 Index=0;
  for(auto& Sample:Buffer){
   double T=Index++/double(Rate);
   double Blade=(Fan->a+T*Fan->spin-Run.angle)*Fan->blades;
   RotorPhase=std::fmod(RotorPhase+SR::tau*Hz/Rate,SR::tau);
   double Motor=sin(RotorPhase)+.32*sin(3*RotorPhase)+.18*sin(7*RotorPhase);
   Sample=int16(6800*Proximity*Proximity*(.65+.35*cos(Blade))*Motor);
  }
  RotorSound->QueueAudio(reinterpret_cast<const uint8*>(Buffer),sizeof(Buffer));
 }
 if(!RotorAudio->IsPlaying())RotorAudio->Play();
}
void ARingPilot::LoadTransit(){
 auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Transit07.M_Transit07"));
 FTransitKit Hull,Window,Spin,Backdrop;
 if(!Mat||!Hull.Read(TEXT("Cassette.ptm"))||!Window.Read(TEXT("Gallery.ptm"))||
    !Spin.Read(TEXT("Rotor.ptm"))||!Backdrop.Read(TEXT("Orbit.ptm"))){
  UE_LOG(LogTemp,Error,TEXT("Transit 07 missing material or Blender assets. Check Launch.bat and Content/Transit."));
  return;
 }
 TransitRoot=NewObject<USceneComponent>(this);
 TransitRoot->SetupAttachment(RootComponent);
 TransitRoot->RegisterComponent();
 // 100 m observation gallery, plus 20 m entrance and exit collars. The
 // stock 30 m course chunks resume at 120 m on a shared bulkhead.
 for(int32 X=-20;X<120;X+=20){
  for(int32 J=0;J<12;J++){
   bool Port=X>=0&&X<100&&J>=8&&J<=10;
   auto* Panel=(Port?Window:Hull).Attach(this,TransitRoot,Mat,FVector(X*100.,0,0),J*30.f);
   TransitPanels.Add(Panel);
  }
 }
 TransitRotor=Spin.Attach(this,RootComponent,Mat,FVector::ZeroVector,0);
 TransitSky=Backdrop.Attach(this,RootComponent,Mat,FVector::ZeroVector,0);
}
void ARingPilot::UpdateTransit(){
 if(!TransitRoot)return;
 bool Active=Run.distance<150;
 if(Active)TransitRoot->SetRelativeLocation(FVector(-100.*Run.distance,0,0));
 for(auto& Panel:TransitPanels){
  // Cull sections once the entire module passes the camera.
  Panel->SetVisibility(Active&&Panel->GetRelativeLocation().X/100.+41.>=Run.distance);
 }
 TransitSky->SetVisibility(Run.distance<SR::sectorLength);
 if(TransitSky->IsVisible())TransitSky->SetRelativeLocation(FVector(-Run.distance*1.5,0,0));
 const SR::Gate* Turbine=nullptr;
 for(auto& G:Run.gates){
  if(G.kind==SR::Device::Fan&&G.blades==3&&Run.distance+G.x<SR::sectorLength){
   Turbine=&G;break;
  }
 }
 TransitRotor->SetVisibility(Turbine!=nullptr);
 if(Turbine){
  auto S=Course.view(Run.distance,Turbine->x);
  TransitRotor->SetRelativeLocationAndRotation(Pos(S.centre+SR::Point{Turbine->x,0,0}),
      FRotator(0,0,-Turbine->a*360/SR::tau));
  TransitRotor->SetRelativeScale3D(FVector(1,S.scale/3.,S.scale/3.));
 }
}
void ARingPilot::UpdatePearl(){
 const int32 Base=FMath::FloorToInt(Run.distance/30.)-1;
 const auto Offset=Pos(Course.visual(Run.distance).centre+SR::Point{Run.distance,0,0});
 for(int32 K=0;K<PearlParts.Num();K++){
  int32 Station=(Base+K)*30;
  int32 Slot=(Base+K+PearlParts.Num())%PearlParts.Num();
  auto* Part=PearlParts[Slot].Get();
  bool Visible=(!TransitRoot||Station>=120)&&Station<SR::sectorLength&&Run.distance<SR::sectorLength+22;
  Part->SetVisibility(Visible);
  if(!Visible)continue;
  if(Station!=Stations[Slot]){
   FPearlMesh SectionMesh;
   SR::pearl(Course,Station,SectionMesh);
   SectionMesh.Upload(Part);
   Stations[Slot]=Station;
  }
  Part->SetWorldLocation(-Offset);
 }
 for(int32 K=0;K<PearlLights.Num();K++){
  double X=FMath::FloorToDouble(Run.distance/45.)*45+(K-1)*45;
  auto* Light=PearlLights[K].Get();
  auto S=Course.visual(X);
  Light->SetVisibility(X<SR::sectorLength);
  // Place practical lights off axis to reveal curved metal and bevels.
  auto Practical=SR::polar(X,int32(X/45.)*2.4,S.scale*4.4);
  Light->SetWorldLocation(Pos(S.centre+Practical)-Offset);
  Light->SetLightColor((int32(X/45.)%2)?FLinearColor(.53f,.79f,1.f):FLinearColor(1.f,.87f,.69f));
 }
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
 constexpr int Sides=32;
 constexpr double Step=SR::tau/Sides;
 UpdateTransit();
 UpdatePearl();
 FTrackMesh Surface;
 if(PearlParts.IsEmpty()&&Run.distance<SR::sectorLength+22){
  // Direct editor launch before running the material builder.
  FTrackMesh Preview;
  int32 Base=FMath::FloorToInt(Run.distance/30.)-1;
  for(int32 J=Base;J<Base+10&&J*30<SR::sectorLength;J++)if(!TransitRoot||J>=4)SR::pearl(Course,J*30,Preview);
  auto Offset=Pos(Course.visual(Run.distance).centre+SR::Point{Run.distance,0,0});
  for(auto& Batch:Preview.Batches)for(auto& V:Batch.Value.Vertices)V-=Offset;
  Preview.Draw(World);
 }
 SR::architecture(Course,Run.distance,Run.clock,Surface);
 bool Space=Run.distance<SR::sectorLength||Run.distance+225>=SR::escapeStart;
 for(int K=-1;K<24&&!Space;K++)Space=Course.sample(Run.distance+K*10).section->windows;
 if(Run.distance<SR::sectorLength){
  if(!TransitSky)SR::orbitalView(Run.distance,Run.clock,Surface);
 }
 else if(Space)SR::vista(Run.distance,Run.clock,Surface);
 Surface.Draw(World);
 if(Inspect)return;
 if(Run.distance>SR::finish-200){
  for(int J=0;J<6;J++)Ring(SR::finish-Run.distance-J*3,9.7,J%2?Mint:White,22);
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
  using SR::Device;
  auto At=[&](double A,double R){return SR::polar(G.x,A,R);};
  if(G.kind==Device::Fan){
   if(TransitRotor&&G.blades==3&&Run.distance+G.x<SR::sectorLength)continue;
   FTrackMesh Blades;
   SR::rotor(Course,Run.distance,G,Blades);
   Blades.Draw(World);
   continue;
  }
  if(G.kind==Device::Sweep){
   for(int J=-2;J<=2;J++){
    double A=G.a+G.width*J/2;
    Line(At(A,10),At(A+SR::tau/2,10),J==0?White:Danger,J==0?16:7);
   }
   continue;
  }
  if(SR::collectible(G.kind)){
   int Count=G.kind==Device::Split?2:1;
   for(int K=0;K<Count;K++){
    double A=G.a+SR::tau*.5*K;
    auto Colour=K?Gold:G.kind==Device::Helix?Ice:Mint;
    auto Centre=At(A,SR::flightRadius);
    auto L=At(A-.32,SR::flightRadius),B=At(A+.32,SR::flightRadius);
    auto Top=At(A,6),Bottom=At(A,9.95);
    Line(L,Top,Colour,10);Line(B,Top,Colour,10);
    Line(L,Bottom,Colour,10);Line(B,Bottom,Colour,10);
    DrawDebugSphere(World,CoursePosition(Centre),38,8,Colour,false,0,0,7);
    if(!K&&G.kind!=Device::Helix){
     Line(At(A,7.6),At(A,9.6),White,16);
     Line(At(A-.12,8.6),At(A+.12,8.6),White,16);
    }
   }
   continue;
  }
  if(G.kind==Device::Glass||G.kind==Device::Scanner||G.kind==Device::Seal){
   bool Breakable=G.kind==Device::Seal;
   bool Scan=G.kind==Device::Scanner;
   bool Safe=Scan?Run.speed<24:Run.speed>52;
   FColor Tint=Breakable?Gold:Safe?Mint:Scan?Laser:Ice;
   Ring(G.x,9.65,Tint,19);
   if(Scan){
    for(int K=-8;K<=8;K++){
     double A=asin(K/9.);
     Line(At(A,10),At(SR::tau*.5-A,10),Tint,6);
    }
   }else{
    for(int K=0;K<16;K++){
     double A=K*SR::tau/16,B=A+SR::tau/16;
     double Radius=Breakable?9.7-2.35*G.life:2.8+(K%3);
     if(Breakable)Quad(At(A,Radius),At(B,Radius),At(B,10),At(A,10),K%2?FColor(128,53,18):FColor(77,35,26));
     Line(At(A,Radius),At(B,Radius),Tint,6);
     Line(At(A,Radius),At(B,10),Tint,6);
     if(!Breakable)Line(At(A,Radius),At(A,10),Tint,4);
    }
   }
   continue;
  }

  for(int J=0;J<24;J++){
   double A=G.a+1.05+(SR::tau-2.1)*J/24,B=A+(SR::tau-2.1)/24;
   Quad({G.x,0,0},SR::polar(G.x,A,10),SR::polar(G.x,B,10),{G.x,0,0},FColor(115,30,47));
   Line(SR::polar(G.x,A,1),SR::polar(G.x,A,10),Danger,5);
  }
  for(double A:{G.a-1.05,G.a+1.05})Line({G.x,0,0},SR::polar(G.x,A,10),Mint,15);
 }
 for(auto D:Run.drones){
  if(D.node){
   SR::Point Hub{D.p.x,0,0};
   Line(Hub,D.p,Gold,16);
   Ring(D.p.x,4.2,Gold,22);
   DrawDebugSphere(World,CoursePosition(D.p),125,12,White,false,0,0,9);
  }
  DrawDebugSphere(World,CoursePosition(D.p),83,10,Danger,false,0,0,5);
  for(double Side:{-1.,1.}){
   SR::Point Fin=D.p+SR::Point{.6,Side*1.35,.25};
   Line(D.p,Fin,Danger,18);
   Line(Fin,Fin+SR::Point{1.,0,-.6},Gold,9);
  }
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
 // Keep the two-metre player proxy independent of the tunnel diameter.
 double HullScale=FMath::Max(1.,Course.visual(Run.distance).scale);
 auto Nose=P+SR::Point{1.35,0,0};
 for(double Sign:{-1.,1.}){
  auto Wing=P+SR::Point{-.65,Sign*cos(Run.angle)/HullScale,Sign*sin(Run.angle)/HullScale};
  Line(Nose,Wing,Ice,12);Line(Wing,P,FColor::White,9);
  Line(Wing,Wing+SR::Point{-.06*Run.speed,0,0},Run.speed>40?Gold:Ice,6);
 }
 DrawDebugSolidBox(World,FBox::BuildAABB(CoursePosition(P),FVector(75,25,25)),Run.hit>0?Danger:Ice,FTransform::Identity,false,0);
 // E shield: glowing bubble of rings around the ship, blinking when about to end.
 if(Run.shield>0&&(Run.shield>.8||fmod(Run.clock,.16)<.1)){
  double Pulse=(2.3+.15*sin(Run.clock*9))/HullScale;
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
 if(!Pilot||!Canvas||Pilot->Inspect)return;
 auto& R=Pilot->Run;
 float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Clamp(W/1400.f,.75f,2.f);
 auto Label=[this,S](FString Msg,float X,float Y,FColor Col){
  DrawText(Msg,FLinearColor(Col),X,Y,GEngine->GetMediumFont(),S);
 };
 int Zone=SR::sector(R.distance);
 auto& District=SR::districts[Zone];
 DrawRect(FLinearColor(0,0,0,.6f),0,0,W,75*S);
 DrawRect(FLinearColor(Ice),0,73*S,W*float(R.distance/SR::finish),2*S);
 Label(FString::Printf(TEXT("HALO RUN    /    %02d    %s    /    %05d m    /    %02d m/s"),
  Zone+1,UTF8_TO_TCHAR(District.name),int(R.distance),int(R.speed)),22,12*S,Ice);
 Label(FString::Printf(TEXT("HULL %d/5    KILLS %d    /    %02d:%02d    /    %05d m LEFT"),
  R.hp,R.kills,int(R.clock)/60,int(R.clock)%60,int(SR::finish-R.distance)),22,39*S,R.hit>0?Danger:White);
 if(R.distance>=SR::reactorStart&&!R.complete){
  Label(FString::Printf(TEXT("%s    %d / 4"),R.distance<SR::escapeStart?TEXT("BREAK THE RELAYS"):TEXT("ESCAPE    /    RELAYS DOWN"),R.nodes),W*.36f,89*S,Gold);
 }else if(Zone>0&&fmod(R.distance,SR::sectorLength)<145){
  Label(TEXT("CHECKPOINT    /    HULL RESTORED"),W*.36f,89*S,Mint);
 }
 if(!R.gates.empty()&&R.hp>0&&!R.complete){
  auto& Device=R.gates.front();
  FString Tip=UTF8_TO_TCHAR(SR::hint(Device.kind));
  if(Device.kind==SR::Device::Seal)Tip+=FString::Printf(TEXT("    %d"),Device.life);
  DrawRect(FLinearColor(0,0,0,.64f),W*.27f,117*S,W*.46f,34*S);
  Label(FString::Printf(TEXT("%03d m    %s"),int(Device.x),*Tip),W*.29f,122*S,Gold);
 }
 if(R.rewardTime>0)Label(UTF8_TO_TCHAR(R.feedback),W*.4f,H*.65f,Mint);
 FString ShieldText=R.shield>0?FString::Printf(TEXT("ON %.1fs"),R.shield):R.shieldCd>0?FString::Printf(TEXT("%.1fs"),R.shieldCd):FString(TEXT("READY"));
 DrawRect(FLinearColor(.004f,.009f,.023f,.86f),0,H-75*S,W,75*S);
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
 if(R.complete){
  DrawRect(FLinearColor(0,0,0,.84f),0,H*.38f,W,H*.24f);
  Label(R.nodes==4?TEXT("REACTOR DISABLED    /    HALO RUN COMPLETE"):TEXT("HALO RUN COMPLETE    /    REACTOR SURVIVED"),W*.27f,H*.44f,Mint);
  Label(FString::Printf(TEXT("%02d:%02d     %d KILLS    %d/4 RELAYS    T TO REPLAY"),int(R.clock)/60,int(R.clock)%60,R.kills,R.nodes),W*.27f,H*.51f,White);
 }else if(!Pilot->Started||R.hp<=0){
  DrawRect(FLinearColor(0,0,0,.88f),0,H*.4f,W,H*.2f);
  Label(R.hp<=0?TEXT("ENTER    /    RETRY SECTOR       T    /    RESTART"):(Pilot->TransitRoot&&R.distance<.01?TEXT("SPACE   FLY       F2   INSPECT TRANSIT"):TEXT("SPACE   RESUME")),W*.28f,H*.44f,Ice);
  Label(TEXT("Mouse left / right of centre spins the ship round the tunnel   /   Left boost   /   Right brake"),W*.18f,H*.51f,FColor::White);
 }
}
