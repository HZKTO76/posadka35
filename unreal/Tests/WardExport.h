// Проверочные сетки в локальных координатах каталки, сантиметры UE.
#pragma once
#include "../Source/Posadka35/PosadkaWardPush.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <type_traits>

template<class Adjust=std::nullptr_t>
inline void WardStream(std::ostream& Out,const PosadkaRig::Model& Hero,
                     std::array<float,27*12>& B,const PosadkaFace::Cue& Cue,float Closed,bool Utug,bool AtHandle=true,Adjust Shape=nullptr)
{
    using namespace PosadkaRig;
    using PosadkaReunion::Gesture::Get;
    Section Expression=Hero.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,Utug);
    Cheeks.Apply(Expression,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round,Cue.Downturn);
    const auto Head=Get(B.data(),4);
    for (int I:{25,26})
    {
        auto* M=B.data()+12*I;
        for (int J=0;J<4;++J)
        {
            const Vec Local{M[J],M[J+4],M[J+8]};
            const Vec V=J<3 ? Head.Rotate(Local):Head.Point(Local);
            M[J]=V.X; M[J+4]=V.Y; M[J+8]=V.Z;
        }
    }
    Out.write("WALK",4);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Hero.Parts[L];
        Skin(L==Face ? Expression:Bind,B.data(),Closed,[&](size_t K,Vec P,Vec N,Vec)
        {
            const auto& V=Bind.Rest[K];
            if constexpr (!std::is_same_v<Adjust,std::nullptr_t>)
            {
                if (L==Body) Shape(V,P,N);
            }
            if (L==Teeth) PosadkaFirst::Mouth(Utug,{Cue.Jaw,Cue.Round},B.data(),V,P,K,true);
            if (L==Face || L==Hair)
            {
                Vec Delta{};
                PosadkaFace::Brow(V,Delta,Cue.Brow,Utug);
                P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            }
            if (Utug && AtHandle)
            {
                P={-P.Y,P.X+float(PosadkaWard::AtHead),P.Z};
                N={-N.Y,N.X,N.Z};
            }
            assert(P.Valid(300) && std::abs(N.Size2()-1)<.0001f);
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
}

template<class Adjust=std::nullptr_t>
inline void WardSkin(const std::filesystem::path& File,const PosadkaRig::Model& Hero,
                     std::array<float,27*12>& B,const PosadkaFace::Cue& Cue,float Closed,bool Utug,bool AtHandle=true,Adjust Shape=nullptr)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    WardStream(Out,Hero,B,Cue,Closed,Utug,AtHandle,Shape);
    Out.close();
}
