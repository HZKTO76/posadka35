// №26. Самостоятельная проверка меша P35H в см. Те же каталоги, что у ShiftCast.
// c++ -std=c++20 -O2 -UNDEBUG Tests/ShiftClearance.cpp -o ShiftClearance
// ./ShiftClearance Content/PosadkaData UTUG
#include "../Source/Posadka35/PosadkaShiftStage.h"
#include "../Source/Posadka35/PosadkaShiftProps.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "ShiftReview.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
namespace S=PosadkaShift;
using PosadkaRig::Vec;
template<class T> void Load(T& M,const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}

// Проверяем всю грань, включая случай, когда одно ребро пересекло угол,
// а обе вершины снаружи. Минимум max(X0-X,Z-Z0) достигается в вершине
// либо там, где две линейные функции сравнялись на ребре. Y не ограничен.
constexpr float Slopes[]{0.f,.1f,-.1f,.25f,-.25f,.55f,-.55f,1.f,-1.f};
struct Guard
{
    float Z;
    std::array<float,std::size(Slopes)> Front{};
    explicit Guard(float Height,float X=100):Z(Height) {Front.fill(X);}
    float Gap(const Vec& A,const Vec& B,const Vec& C,const Vec& Offset={}) const
    {
        if (Offset.X!=0 && (std::min({A.Z,B.Z,C.Z})>Offset.Z+Z+1 ||
            std::max({A.X,B.X,C.X})<Offset.X+Front[0]-1)) return 1;
        float Best=-1000;
        // Для каждой грани руки достаточно найти одну опорную плоскость,
        // отделяющую её от выпуклой оболочки соответствующей части стакана.
        for (size_t K=0;K<(Offset.X==0 ? 1:Front.size());++K)
        {
            const float Slope=Slopes[K],Norm=std::sqrt(1+Slope*Slope);
            const auto X=[&](Vec P){return (Offset.X+Front[K]-P.X-(P.Y-Offset.Y)*Slope)/Norm;};
            const auto Edge=[&](Vec P,Vec Q)
            {
                const float Xp=X(P),Xq=X(Q),Zp=P.Z-Offset.Z-Z;
                const float U=Zp-Xp,W=Q.Z-Offset.Z-Z-Xq;
                const float D=std::max(Xp,Zp);
                return U*W<0 ? std::min(D,Xp+(Xq-Xp)*U/(U-W)):D;
            };
            Best=std::max(Best,std::min({Edge(A,B),Edge(B,C),Edge(C,A)}));
            if (Best>=.25f) break;
        }
        return Best;
    }
};
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Model;
    Load(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Model,std::filesystem::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(Model) && S::Partner.Yaw==0);
    const auto& Body=Model.Parts[PosadkaRig::Body];
    std::vector<Vec> Points(Body.Rest.size());
    // Ограничиваем подстаканник, стекло и ложку сверху и со стороны руки.
    // Берём каждую грань целиком, чтобы получить нижнюю оценку зазора.
    const auto Glass=S::Props::Glass();
    Guard Parts[]{Guard(6.3f),Guard(9.62f),Guard(11.63f)};
    const Guard DeskEdge(105,0);
    for (size_t I=0;I<Glass.Indices.size();I+=3)
    {
        float Z=0;
        for (int J=0;J<3;++J) Z=std::max(Z,Glass.Vertices[Glass.Indices[I+J]].Position[2]);
        assert(Z<=Parts[2].Z);
        auto& Front=Parts[Z<=Parts[0].Z ? 0:Z<=Parts[1].Z ? 1:2].Front;
        for (int J=0;J<3;++J)
        {
            const auto& P=Glass.Vertices[Glass.Indices[I+J]].Position;
            for (size_t K=0;K<Front.size();++K) Front[K]=std::min(Front[K],P[0]+Slopes[K]*P[1]);
        }
    }
    auto N=ShiftReview::Start();
    std::array<float,27*12> Bones{};
    float Desk=100,Tea=100,Release=100;
    int Frames=0;
    for (int Tick=0;Tick<ShiftReview::Ticks;++Tick)
    {
        if (N.Now==S::Phase::Inspect || N.Now==S::Phase::Slide || N.Now==S::Phase::Catch)
        {
            S::Pose(N,Gait,Model,Bones.data());
            for (size_t I=0;I<Body.Rest.size();++I)
            {
                const auto& P=Body.Rest[I];
                Points[I]=PosadkaRig::Bone(Bones.data(),P).Point(P.P).UE(100)+
                          Vec{S::Partner.X,S::Partner.Y,S::Partner.Z};
            }
            const auto Cup=S::Placement(N,3);
            const Vec Center{float(Cup.P.X),float(Cup.P.Y),float(Cup.P.Z)};
            float Edge=100;
            for (size_t I=0;I<Body.Index.size();I+=3)
            {
                const auto A=Points[Body.Index[I]],B=Points[Body.Index[I+1]],C=Points[Body.Index[I+2]];
                Edge=std::min(Edge,DeskEdge.Gap(A,B,C));
                for (const auto& Part:Parts) Tea=std::min(Tea,Part.Gap(A,B,C,Center));
            }
            Desk=std::min(Desk,Edge);
            if (N.Now==S::Phase::Catch && N.T>=.62) Release=std::min(Release,Edge);
            ++Frames;
        }
        N.Advance(1./120.,ShiftReview::Keys(Tick));
    }
    std::printf("frames,desk_mm,release_mm,tea_bound_mm\n%d,%.3f,%.3f,%.3f\n",Frames,10*Desk,10*Release,10*Tea);
    assert(N.Clean() && Frames>600 && Desk>0 && Release>1 && Release<100 && Tea>0 && Tea<.2f);
}
