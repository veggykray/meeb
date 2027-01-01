#pragma once
#include "CoreMinimal.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

// Blender exports little-endian data with corner normals and material attributes.
// Every instance uses the exact topology of its authored 30 degree sector.
struct FTransitKit {
 TArray<FVector> Positions,Normals;
 TArray<FColor> Colors;
 TArray<FVector2D> Surface;
 TArray<int32> Indices;
 TArray<FProcMeshTangent> Tangents;

 bool Read(const TCHAR* Name){
  TArray<uint8> File;
  FString Path=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Transit"),Name);
  if(!FFileHelper::LoadFileToArray(File,*Path)||File.Num()<=8||
     FMemory::Memcmp(File.GetData(),"PT07",4)!=0)return false;
  uint32 Size;
  FMemory::Memcpy(&Size,File.GetData()+4,4);
  if(Size<8||Size>8000000)return false;
  TArray<uint8> Raw;
  Raw.SetNumUninitialized(int32(Size));
  if(!FCompression::UncompressMemory(NAME_Zlib,Raw.GetData(),Size,File.GetData()+8,File.Num()-8))return false;
  const uint8* Data=Raw.GetData();
  uint32 Count,IndexCount;
  FMemory::Memcpy(&Count,Data,4);
  FMemory::Memcpy(&IndexCount,Data+4,4);
  if(!Count||Count>65535||!IndexCount||IndexCount>900000||IndexCount%3||
     8+21*Count+2*IndexCount!=Size)return false;
  Data+=8;
  for(uint32 J=0;J<Count;++J,Data+=21){
   float P[3];int8 N[3];
   FMemory::Memcpy(P,Data,12);
   FMemory::Memcpy(N,Data+12,3);
   FVector Position(P[0]*100.,P[1]*100.,P[2]*100.);
   if(Position.ContainsNaN()||Position.Size()>500000)return false;
   Positions.Add(Position);
   FVector Normal=FVector(N[0],N[1],N[2]).GetSafeNormal();
   if(Normal.IsNearlyZero())return false;
   Normals.Add(Normal);
   FVector AxisX,AxisY;
   Normal.FindBestAxisVectors(AxisX,AxisY);
   Tangents.Emplace(AxisX,false);
   Colors.Emplace(Data[15],Data[16],Data[17],Data[18]);
   Surface.Emplace(Data[19]/255.,Data[20]/255.);
  }
  for(uint32 J=0;J<IndexCount;J++,Data+=2){
   uint16 Index;
   FMemory::Memcpy(&Index,Data,2);
   if(Index>=Count)return false;
   Indices.Add(Index);
  }
  return true;
 }
 UProceduralMeshComponent* Attach(AActor* Owner,USceneComponent* Parent,
     UMaterialInterface* Material,const FVector& Offset,float Roll)const{
  auto* Piece=NewObject<UProceduralMeshComponent>(Owner);
  Piece->SetupAttachment(Parent);
  Piece->SetRelativeLocationAndRotation(Offset,FRotator(0,0,Roll));
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Piece->SetCanEverAffectNavigation(false);
  Piece->SetCastShadow(false);
  Piece->SetMaterial(0,Material);
  Piece->CreateMeshSection(0,Positions,Indices,Normals,Surface,Colors,Tangents,false);
  Piece->RegisterComponent();
  return Piece;
 }
};
