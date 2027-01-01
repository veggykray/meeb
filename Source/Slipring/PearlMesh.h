#pragma once
#include "CoreMinimal.h"
#include "Pearl.h"
#include "ProceduralMeshComponent.h"

struct FPearlMesh {
 TArray<FVector> V,Normals;
 TArray<int32> Tri;
 TArray<FColor> Colors;
 void quad(SR::Point A,SR::Point B,SR::Point C,SR::Point D,unsigned RGB){
  const int32 N=V.Num();
  for(auto P:{A,B,C,D})V.Emplace(P.x*100.,P.y*100.,P.z*100.);
  FVector Normal=FVector::CrossProduct(V[N+1]-V[N],V[N+3]-V[N]).GetSafeNormal();
  // Face the bore. Reverse winding as well so the two-sided shader agrees.
  bool Flip=FVector::DotProduct(Normal,FVector(0,V[N].Y,V[N].Z))>0;
  if(Flip){Normal=-Normal;Tri.Append({N,N+1,N+2,N,N+2,N+3});}
  else Tri.Append({N,N+2,N+1,N,N+3,N+2});
  FColor Color((RGB>>16)&255,(RGB>>8)&255,RGB&255,
    RGB==SR::neon?128:RGB==SR::lamp?105:0);
  for(int32 K=0;K<4;K++){Colors.Add(Color);Normals.Add(Normal);}
 }
 void Upload(UProceduralMeshComponent* Target){
  TArray<FVector2D> UV;UV.Init(FVector2D(.32,.25),V.Num());
  TArray<FProcMeshTangent> Tangents;
  Target->CreateMeshSection(0,V,Tri,Normals,UV,Colors,Tangents,false);
 }
};
