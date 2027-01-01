#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "Flight.h"
#include "Ring.generated.h"

UCLASS()
class ARingMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ARingMode();
};
UCLASS()
class ARingPilot : public APawn {
 GENERATED_BODY()
public:
 ARingPilot();
 SR::Run Run;
 bool Follow=true, Started=false;
 double RollAngle=0, Sensitivity=1;
 bool CursorReady=false, MouseValid=false;
 double MouseX=0, MouseY=0;
 virtual void Tick(float Seconds) override;
 virtual void CalcCamera(float Seconds,FMinimalViewInfo& View) override;
 void RenderCourse();
};
UCLASS()
class ARingHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
