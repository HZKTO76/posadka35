// Upload validated P35H vertices to the same UE procedural mesh format for each portrait.
#pragma once
#include "CoreMinimal.h"
#include "PosadkaRig.h"
#include "ProceduralMeshComponent.h"

namespace PosadkaRig
{
struct Streams
{
    TArray<FVector> P,N;
    TArray<FProcMeshTangent> Tangents;

    void Send(UProceduralMeshComponent* Target,int32 LayerIndex,const PosadkaRig::Section& Part,
              const float* Matrices,float Closed,bool bCreate)
    {
        SendShaped(Target,LayerIndex,Part,Matrices,Closed,bCreate,[](const Vertex&,Vec&){});
    }

    template<class Shape>
    void SendShaped(UProceduralMeshComponent* Target,int32 LayerIndex,const PosadkaRig::Section& Part,
                    const float* Matrices,float Closed,bool bCreate,Shape Adjust)
    {
        SendOriented(Target,LayerIndex,Part,Matrices,Closed,bCreate,
            [&](const Vertex& V,Vec& Position,Vec&,Vec&){ Adjust(V,Position); });
    }

    // A joint below a shared finger bone must rotate its shading basis too.
    template<class Shape>
    void SendOriented(UProceduralMeshComponent* Target,int32 LayerIndex,const PosadkaRig::Section& Part,
                      const float* Matrices,float Closed,bool bCreate,Shape Adjust)
    {
        const int32 Size=int32(Part.Rest.size());
        if (bCreate)
        {
            P.SetNumUninitialized(Size);
            N.SetNumUninitialized(Size);
            Tangents.SetNum(Size);
        }
        PosadkaRig::Skin(Part,Matrices,Closed,[&](size_t I,Vec Position,Vec Normal,Vec Tangent)
        {
            Adjust(Part.Rest[I],Position,Normal,Tangent);
            const int32 J=int32(I);
            P[J]=FVector(Position.X,Position.Y,Position.Z);
            N[J]=FVector(Normal.X,Normal.Y,Normal.Z);
            // Обмен осей меняет ориентацию базиса.
            Tangents[J]=FProcMeshTangent(FVector(Tangent.X,Tangent.Y,Tangent.Z),Part.Rest[I].Sign>0);
        });
        TArray<FColor> Tint;
        TArray<FVector2D> UV;
        if (!bCreate)
        {
            // Геометрия меняется, данные UV и цвет сохраняются в секции.
            Target->UpdateMeshSection(LayerIndex,P,N,UV,Tint,Tangents);
            return;
        }
        TArray<int32> Index;
        Index.Append(Part.Index.data(),int32(Part.Index.size()));
        UV.Reserve(Size);
        Tint.Reserve(Size);
        for (const auto& V:Part.Rest)
        {
            UV.Emplace(V.U,V.V);
            Tint.Emplace(V.Color[0],V.Color[1],V.Color[2],V.Color[3]);
        }
        Target->CreateMeshSection(LayerIndex,P,Index,N,UV,Tint,Tangents,false);
    }
};
}
