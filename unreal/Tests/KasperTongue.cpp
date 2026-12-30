// c++ -std=c++20 -O2 -UNDEBUG Tests/KasperTongue.cpp -o /tmp/tongue
// /tmp/tongue Content/PosadkaData/runtime/kasper*.rig
// Head-local millimetres. Test the actual dental arches, including gums.
// The last 448 oral triangles form the tongue. Hardware starts after them.
#include "../Source/Posadka35/PosadkaKasperTongue.h"
#include "../Source/Posadka35/PosadkaRescuePose.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using PosadkaStory::Rescue::Cross;
using PosadkaStory::Rescue::Expression;

struct Triangle
{
    Vec P[3],Edge[3],Lo,Hi;
    Triangle(const Section& Part,size_t I,Expression Pose)
    {
        for (int K=0;K<3;++K)
        {
            const auto& V=Part.Rest[Part.Index[3*I+K]];
            P[K]=V.P*1000.f+Vec{0,10.f*Pose.Lift(V,false)-1600.f,0};
        }
        Build();
    }
    Triangle(Vec A,Vec B,Vec C) : P{A,B,C} { Build(); }
    void Build()
    {
        for (int K=0;K<3;++K) Edge[K]=P[(K+1)%3]+P[K]*(-1);
        Lo={std::min({P[0].X,P[1].X,P[2].X}),std::min({P[0].Y,P[1].Y,P[2].Y}),std::min({P[0].Z,P[1].Z,P[2].Z})};
        Hi={std::max({P[0].X,P[1].X,P[2].X}),std::max({P[0].Y,P[1].Y,P[2].Y}),std::max({P[0].Z,P[1].Z,P[2].Z})};
    }
    float Support(Vec Axis) const
    {
        return std::max({Axis.Dot(P[0]),Axis.Dot(P[1]),Axis.Dot(P[2])});
    }
    float Gap(const Triangle& B) const
    {
        float D=std::max({B.Lo.X-Hi.X,B.Lo.Y-Hi.Y,B.Lo.Z-Hi.Z,Lo.X-B.Hi.X,Lo.Y-B.Hi.Y,Lo.Z-B.Hi.Z});
        if (D>=1.f) return D;
        auto Axis=[&](Vec N)
        {
            if (N.Size2()<1.e-14f) return;
            N=N.Unit();
            D=std::max({D,-Support(N)-B.Support(N*(-1)),-Support(N*(-1))-B.Support(N)});
        };
        Axis(Cross(Edge[0],Edge[1]));
        Axis(Cross(B.Edge[0],B.Edge[1]));
        for (auto A:Edge) for (auto E:B.Edge) Axis(Cross(A,E));
        return D;
    }
};

float Check(const Section& Part,Expression Pose,int& Contacts)
{
    std::vector<Triangle> Arch;
    for (int I=0;I<7120;++I) Arch.emplace_back(Part,I,Pose);
    float Minimum=1.f;
    for (int I=7120;I<7568;++I)
    {
        const Triangle Tongue(Part,I,Pose);
        for (const auto& Tooth:Arch)
        {
            const float Gap=Tongue.Gap(Tooth);
            if (Gap<=0.f) ++Contacts;
            Minimum=std::min(Minimum,Gap);
        }
    }
    return Minimum;
}

// The mouth is carried by the head but the jaw fold also follows the
// neck. Check both actual mixer trajectories. Keep all triangles touching
// the lower face in bind space, including the skin under the chin.
int Fold(const Model& M)
{
    namespace Desk=PosadkaStory::Rescue;
    const auto& FacePart=M.Parts[Face];
    const auto& Id=FacePart.Index;
    std::vector<size_t> Region;
    for (size_t I=0;I<Id.size();I+=3)
        for (int K=0;K<3;++K)
        {
            const auto P=FacePart.Rest[Id[I+K]].P;
            if (P.Y<1.505f || P.Y>1.621f || P.Z<.12f || std::abs(P.X)>.09f) continue;
            Region.push_back(I);
            break;
        }
    assert(!Region.empty());
    std::vector<Vec> Points(FacePart.Rest.size());
    std::vector<Triangle> Surface;
    int Worst=0;
    for (bool Called:{false,true}) for (int Frame=0;Frame<4*30;++Frame)
    {
        const double T=12.+Frame/30.;
        float Bones[27*12];
        const float BlinkAmount=Desk::Pose(M,Bones,T,Called);
        const auto Reaction=Expression::At(T,Called);
        Transform Head;
        std::memcpy(Head.M,Bones+4*12,sizeof(Head.M));
        Skin(FacePart,Bones,BlinkAmount,[&](size_t I,Vec P,Vec,Vec)
        {
            Reaction.Apply(FacePart.Rest[I],P,true,Head);
            Points[I]=P*10.f+Vec{0,0,-1600};
        });
        Surface.clear();
        for (auto I:Region) Surface.emplace_back(Points[Id[I]],Points[Id[I+1]],Points[Id[I+2]]);
        std::sort(Surface.begin(),Surface.end(),[](const auto& A,const auto& B){return A.Lo.Y<B.Lo.Y;});
        int Pairs=0;
        for (size_t I=0;I<Surface.size();++I)
        {
            const auto& A=Surface[I];
            for (size_t J=I+1;J<Surface.size() && Surface[J].Lo.Y<A.Hi.Y;++J)
            {
                const auto& B=Surface[J];
                if (A.Lo.X>=B.Hi.X || B.Lo.X>=A.Hi.X || A.Lo.Z>=B.Hi.Z || B.Lo.Z>=A.Hi.Z) continue;
                bool Shared=false;
                for (auto X:A.P) for (auto Y:B.P) Shared|=(X+Y*(-1)).Size2()==0;
                if (!Shared && A.Gap(B)<-.0002f) ++Pairs;
            }
        }
        Worst=std::max(Worst,Pairs);
    }
    return Worst;
}

void Test(const char* Path)
{
    std::ifstream F(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(F),{}};
    Model M;
    assert(F && M.Load(Bytes.data(),Bytes.size()));
    auto& Detail=M.Parts[Teeth];
    assert(Detail.Index.size()>=3*7568 && Detail.Rest.size()>=4976);
    const auto Base=Detail;
    int Before=0,After=0;
    Check(Base,{},Before);
    assert(Before>0 && PosadkaKasper::FitTongue(M));
    assert(!PosadkaKasper::FitTongue(M) && Detail.Index==Base.Index);
    for (size_t I=0;I<Detail.Rest.size();++I)
    {
        const auto& V=Detail.Rest[I];
        if (I<4712 || I>=4976) assert(!std::memcmp(&V,&Base.Rest[I],sizeof(Vertex)));
        else
        {
            assert(V.P.Valid(2.f) && std::abs(V.N.Size2()-1)<1.e-5f && std::abs(V.T.Size2()-1)<1.e-5f);
            assert(std::abs(V.N.Dot(V.T))<1.e-5f);
        }
    }
    // Each projection shifts only vertically, by at most 4.7 mm per
    // unit of opening and 10 mm per unit of relief. Both solids move in
    // the same direction for each parameter, so the relative bound is
    // also 4.7 / 10. Cover the intervals between nearest grid samples.
    float Bound=1.f;
    for (int I=0;I<=12;++I)
        for (int J=0;J<=6;++J)
            Bound=std::min(Bound,Check(Detail,{I/12.f,-.07f+.03f*J},After));
    Bound-=4.7f/24+10.f*.015f;
    const int Worst=Base.Rest[4712].P.Y<1.598f ? Fold(M):-1; // Only Melange performs at the desk.
    std::printf("%s,%d,%d,%.5f,%d\n",Path,Before,After,Bound,Worst);
    assert(Worst<=0);
    assert(After==0 && Bound>.05f);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc>1);
    std::puts("path,neutral_pairs_before,grid_pairs_after,continuous_clearance_lower_mm,desk_max_fold_pairs_or_minus_one");
    for (int I=1;I<Argc;++I) Test(Argv[I]);
}
