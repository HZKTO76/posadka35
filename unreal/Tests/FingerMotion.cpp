// Локальная проверка жестов в «На спор». Вход DATA UTUG WARDROBE.
#include "PosadkaFingers.h"
#include "PosadkaWardrobe.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaEncore;
namespace fs=std::filesystem;
std::vector<unsigned char> Read(const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}
template<class T>
void Load(T& Obj,const fs::path& Path)
{
    auto Data=Read(Path);
    assert(Obj.Load(Data.data(),Data.size()));
}
Vec operator-(Vec A,Vec B) {return A+B*(-1.f);}
float Length(Vec V) {return std::sqrt(V.Size2());}
float Distance(Vec A,Vec B){return Length(A-B);}
Vec Cross3(Vec A,Vec B){return PosadkaReunion::Gesture::Cross(A,B);}
void Run(bool Utug,const Model& Rig,const PosadkaGait::Library& Gait,int Hz)
{
    const auto& Mesh=Rig.Parts[Body];
    std::vector<int> Indices,Triangles;
    for (size_t I=0;I<Mesh.Rest.size();++I)
    {
        const Vec P=Mesh.Rest[I].P;
        if (P.Y<.81f && P.X>.07f && P.Y>.56f && P.X<.28f)
            Indices.push_back(int(I));
    }
    assert(Indices.size()>1200);
    for (size_t I=0;I<Mesh.Index.size();I+=3)
    {
        bool Finger=true;
        for (int K=0;K<3;++K)
        {
            const auto& V=Mesh.Rest[Mesh.Index[I+K]];
            const int J=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            if (J!=7 && J!=8 && J!=21 && J!=23) Finger=false;
            if (V.P.Y>.80f) Finger=false;
        }
        if (Finger) Triangles.push_back(int(I));
    }
    assert(Triangles.size()>2000);
    const auto Size=Mesh.Rest.size();
    std::vector<Vec> P(Size),Orig(Size),Last(Size),LastDiff(Size);
    float Low=1,High=1,Proj=1,Peak=0,Local=0,Max=0,Orthogonal=0;
    int Hits=0;
    for (int I=(Utug ? 3:6)*Hz;I<=(Utug ? 7:12)*Hz;++I)
    {
        const float T=I/float(Hz);
        float Bones[324]{};
        Pose(Utug,T,Gait,Rig,Bones);
        const Fingers Grip(Utug,T,Bones);
        float Point=0.f,Fold=0.f;
        for (int K:Indices)
        {
            const auto& V=Mesh.Rest[K];
            const auto M=Bone(Bones,V);
            auto A=M.Point(V.P).UE(100);
            auto N=M.Rotate(V.N).Unit().UE();
            auto X=M.Rotate(V.T).UE();
            X=(X-N*N.Dot(X)).Unit();
            const auto Old=A;
            Orig[K]=Old;
            Grip.Apply(V,A,&N,&X);
            P[K]=A;
            const auto Delta=A-Old;
            if (!Grip.Active || V.P.Y>.786f) assert(Delta.Size2()==0);
            if (Utug && V.P.Y<.67f && Grip.Active)
            {
                if (V.P.Z>.032f) Point=std::min(Point,Delta.Dot(Grip.Inward));
                if (V.P.Z>-.006f && V.P.Z<.016f) Fold=std::max(Fold,Delta.Dot(Grip.Inward));
            }
            Orthogonal=std::max({Orthogonal,std::abs(N.Size2()-1.f),std::abs(X.Size2()-1.f),std::abs(N.Dot(X))});
            if (I>(Utug ? 3:6)*Hz)
            {
                Peak=std::max(Peak,Distance(A,Last[K])*Hz*.01f);
                Local=std::max(Local,Distance(Delta,LastDiff[K])*Hz*.01f);
            }
            LastDiff[K]=Delta;
            Last[K]=A;
            Max=std::max(Max,10*Length(Delta));
        }
        // В момент указания на ободок указательный распрямляется, средний сгибается.
        if (Utug && T>=4.4f && T<=4.8f) assert(Point<-.8f && Fold>1.f);
        for (const int J:Triangles)
        {
            const auto* Idx=Mesh.Index.data()+J;
            for (int K=0;K<3;++K)
            {
                const int A=Idx[K],B=Idx[(K+1)%3];
                const float D=Distance(Orig[A],Orig[B]);
                if (D<.03f) continue;
                const float Ratio=Distance(P[A],P[B])/D;
                High=std::max(High,Ratio);
                Low=std::min(Low,Ratio);
            }
            const auto Normal=[&](const auto& V)
            {
                return Cross3(V[Idx[1]]-V[Idx[0]],V[Idx[2]]-V[Idx[0]]);
            };
            const auto Old=Normal(Orig),Next=Normal(P);
            if (Old.Size2()<.000001f) continue;
            const float Relative=Length(Next)/Length(Old);
            Proj=std::min(Proj,Relative);
            if (Relative<.10f) ++Hits;
        }
    }
    std::printf("%s,%d,%zu,%zu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.7f,%d\n",
        Utug ? "utug":"tsarev",Hz,Indices.size(),Triangles.size(),Low,High,Proj,Peak,Local,Max,Orthogonal,Hits);
    std::fflush(stdout);
    assert(Hits==0);
    if (Utug) assert(Low>.68f && High<1.30f && Proj>.68f);
    else assert(Low>.76f && High<1.20f && Proj>.76f);
    assert(Peak<3.55f && Local<.32f && Max>30.f && Max<75.f);
    assert(Orthogonal<1e-5f);
}
}

int main(int argc,char** argv)
{
    assert(argc==4);
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    std::puts("actor,hz,vertices,triangles,min_edge_ratio,max_edge_ratio,min_area_ratio,peak_mps,delta_mps,offset_mm,max_basis_error,collapsed");
    for (bool Utug:{true,false})
    {
        Model Rig;
        Load(Rig,fs::path(argv[Utug ? 2:1])/(Utug ? "runtime/utug.rig":"runtime/hero.rig"));
        const auto Wear=Read(fs::path(argv[3])/"runtime/wardrobe"/(Utug ? "utug_1.wear":"hero_2.wear"));
        assert(PosadkaWardrobe::Read(Rig.Parts[Body],Utug,Utug ? 1:2,Wear.data(),Wear.size()));
        for (int Hz:{30,60,120}) Run(Utug,Rig,Gait,Hz);
    }
}
