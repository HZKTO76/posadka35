// c++ -std=c++20 -O2 -UNDEBUG Tests/UtugTongue.cpp -o UtugTongue
// ./UtugTongue Content/PosadkaData/runtime/utug.rig
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaUtugTongue.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using PosadkaPortrait::Cross;

// Signed projection gap in millimetres, following KasperTongue.cpp.
// Any positive separating axis is a lower bound on the real distance.
struct Triangle
{
    Vec P[3],Edge[3],Lo,Hi;
    Triangle(const Section& Part,size_t I,float Jaw)
    {
        for (int K=0;K<3;++K)
        {
            const auto& V=Part.Rest[Part.Index[3*I+K]];
            auto Q=V.P.UE(100);
            PosadkaFirst::Mouth(true,{Jaw,0},nullptr,V,Q,Part.Index[3*I+K],true);
            P[K]={-10*Q.Y,10*Q.Z-1600,10*Q.X};
        }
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

struct Report
{
    int gums=0,teeth=0;
    float gap=1;
};

Report check(const Section& part,float jaw)
{
    Report result;
    std::vector<Triangle> arch;
    arch.reserve(7120);
    for (int i=0;i<7120;++i) arch.emplace_back(part,i,jaw);
    for (int i=7120;i<7568;++i)
    {
        const Triangle tongue(part,i,jaw);
        for (size_t j=0;j<arch.size();++j)
        {
            const float gap=tongue.Gap(arch[j]);
            if (gap<=0) ++(part.Index[3*j]<2172 ? result.gums:result.teeth);
            result.gap=std::min(result.gap,gap);
        }
    }
    return result;
}
}

int main(int argc,char** argv)
{
    assert(argc==2);
    std::ifstream file(argv[1],std::ios::binary);
    const std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(file),{}};
    Model model;
    assert(file && model.Load(bytes.data(),bytes.size()) && PosadkaUtug::IsWitness(model));
    auto& part=model.Parts[Teeth];
    const auto raw=part;
    assert(PosadkaOral::OriginalTongue(part));
    // Same buffer counts with a different triangle order or landmark.
    // A refused bake must not leave either arch partially shifted.
    std::swap(part.Index.front(),part.Index.back());
    assert(!PosadkaOral::Fit(model,true));
    assert(!std::memcmp(part.Rest.data(),raw.Rest.data(),part.Rest.size()*sizeof(Vertex)));
    part=raw;
    part.Rest[4712].P.Z-=.002f;
    assert(!PosadkaOral::Fit(model,true) && part.Rest.front().P.Z==raw.Rest.front().P.Z);
    part=raw;
    assert(PosadkaOral::Fit(model,true));
    assert(!PosadkaOral::OriginalTongue(part) && part.Index==raw.Index);
    for (size_t i=4712;i<4976;++i)
    {
        const auto& v=part.Rest.at(i);
        assert(v.P.Valid(2) && std::abs(v.N.Size2()-1)<1.e-5f && std::abs(v.T.Size2()-1)<1.e-5f);
        assert(std::abs(v.N.Dot(v.T))<1.e-5f);
        assert(PosadkaOral::Dental(true,i,v.P*1000)==.8f);
    }
    for (int i=7120;i<7568;++i)
    {
        const Triangle a(raw,i,0),b(part,i,0);
        assert(Cross(a.Edge[0],a.Edge[1]).Dot(Cross(b.Edge[0],b.Edge[1]))>0);
    }

    // Dental() stays in [0,1]. All tongue vertices follow at weight .8.
    // Relative displacement in the gap direction is bounded by the
    // longest relative motion to the nearest grid point plus rounding.
    constexpr int steps=20;
    const float allowance=std::hypot(6.8f,1.5f)*.8f/(2*steps)+.001f;
    std::puts("jaw,raw_gum_pairs,raw_tooth_pairs,fit_gum_pairs,fit_tooth_pairs,min_grid_gap_mm,continuous_lower_mm");
    for (int k=0;k<=steps;++k)
    {
        const float jaw=float(k)/steps;
        const auto before=check(raw,jaw),after=check(part,jaw);
        std::printf("%.2f,%d,%d,%d,%d,%.5f,%.5f\n",jaw,before.gums,before.teeth,after.gums,after.teeth,
                    after.gap,after.gap-allowance);
        assert(before.gums>0 && before.teeth>0);
        assert(after.gums==0 && after.teeth==0 && after.gap-allowance>.05f);
    }
}
