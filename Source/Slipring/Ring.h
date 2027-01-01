#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "Course.h"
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
 SR::Course Course;
 virtual void BeginPlay() override;
 FVector CoursePosition(SR::Point P) const;
 bool Follow=true, Started=false;
 double RollAngle=0, Sensitivity=1;
 bool CursorReady=false, MouseValid=false;
 double MouseX=0, MouseY=0;
 virtual void Tick(float Seconds) override;
 virtual void CalcCamera(float Seconds,FMinimalViewInfo& View) override;
 void RenderCourse();
 void FanAudio();
 void UpdatePearl();
 void LoadTransit();
 void UpdateTransit();
 bool Inspect=false;
 UPROPERTY(Transient)
 TObjectPtr<USceneComponent> TransitRoot;
 UPROPERTY(Transient)
 TArray<TObjectPtr<class UProceduralMeshComponent>> TransitPanels;
 UPROPERTY(Transient)
 TObjectPtr<class UProceduralMeshComponent> TransitRotor;
 UPROPERTY(Transient)
 TObjectPtr<class UProceduralMeshComponent> TransitSky;
 UPROPERTY(Transient)
 TArray<TObjectPtr<class UProceduralMeshComponent>> PearlParts;
 UPROPERTY(Transient)
 TArray<TObjectPtr<class UPointLightComponent>> PearlLights;
 TArray<int32> Stations;
 UPROPERTY(Transient)
 TObjectPtr<class USoundWaveProcedural> RotorSound;
 UPROPERTY(Transient)
 TObjectPtr<class UAudioComponent> RotorAudio;
 double RotorPhase=0;
};
UCLASS()
class ARingHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
