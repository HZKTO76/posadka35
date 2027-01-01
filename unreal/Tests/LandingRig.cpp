// №89. Запуск LandingRig <PosadkaData> <UtugBake> с моделями героев из игры.
#include "../Source/Posadka35/PosadkaLandingStage.h"
#include "../Source/Posadka35/PosadkaRoccoDog.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <vector>

namespace
{
namespace X=PosadkaLanding;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point World(const PosadkaFirst::Mark& M,Vec V)
{
    const auto P=V.UE(100);
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);}
}
int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    // Сравниваем вершины морды и правой ладони уже после позирования.
    const auto Head=X::Hound::Build(X::Hound::Head);
    Span Sole,Ring,Nose;
    int Poses=0;
    for (int Pick:{0,1,2,3})
    {
        X::Take V{};
        V.Now=Pick ? X::Phase::Pull:X::Phase::Trail;V.Signal=3;V.Pick=Pick;
        for (int I=0;I<=(Pick ? 900:360);++I)
        {
            V.T=I/60.;V.Clock=V.T+(Pick ? 43.5:9.);
            V.Metres=Pick ? 7.5:V.T*1.5;
            V.Speed=Pick ? 0.:1.5;
            for (int J:{0,1})
            {
                if (!X::ActorVisible(V,J)) continue;
                float B[27*12]{};
                const auto Closed=X::Pose(V,J,Gait,Rig[J],B);
                ++Poses;
                assert(Closed>=0.f && Closed<=1.f);
                for (float F:B) assert(std::isfinite(F));
                Span Floor,Grip,Tips;
                const bool Throw=!J && V.T<=X::Release;
                const bool Touch=J && Pick==3 && V.T>=12. && I%6==0;
                std::vector<Point> Snout;
                if (Touch)
                {
                    const auto A=X::Motion<X::Actor>(V,X::DogBase+int(X::Hound::Head));
                    for (const auto& U:Head.Vertices)
                    {
                        const auto [X0,Y,Z]=U.Position;
                        if (X0>19.) Snout.push_back(X::Mount(A,{X0,Y,Z}));
                    }
                }
                const auto H=X::Hoop(V);
                const double A=X::Tilt(V)*X::Rad;
                const auto M=X::Where(V,J);
                for (const auto& U:Rig[J].Parts[PosadkaRig::Body].Rest)
                {
                    const int K=U.Joint[0];
                    const bool Right=K==11 || K==12 || K==22 || K==24;
                    if (!(Right && (Throw || Touch)) && U.P.Y>.13f) continue;
                    const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                    Floor.Add(P.Z);
                    if (!Right) continue;
                    if (Throw)
                    {
                        // Сечение круга в собственной системе координат.
                        const double L=P.X-H.X,D=P.Z-H.Z;
                        const double Ux=L*std::cos(A)+D*std::sin(A),Uz=D*std::cos(A)-L*std::sin(A);
                        Grip.Add(std::hypot(std::hypot(Ux,P.Y-H.Y)-29.,Uz)-6.7);
                    }
                    if (Touch && P.X>-151.) for (auto Q:Snout) Tips.Add(Distance(P,Q));
                }
                Sole.Add(Floor.Lo);
                if (Throw) Ring.Add(Grip.Lo);
                if (Touch) Nose.Add(Tips.Lo);
            }
        }
    }
    std::printf("%d poses, sole (cm) %.4f..%.4f, ring %.4f..%.4f, muzzle %.4f..%.4f\n",
                Poses,Sole.Lo,Sole.Hi,Ring.Lo,Ring.Hi,Nose.Lo,Nose.Hi);
    assert(Sole.Within(-.01,.01) && Ring.Within(-.05,.05) && Nose.Within(0.,.25));
}
