// №90. Запуск PardonRig <PosadkaData> <UtugBake> с моделями героев из игры.
#include "PosadkaPardonStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string_view>
#include <vector>

namespace
{
namespace X=PosadkaPardon;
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
}
int main(int argc,char** argv)
{
    const bool Skip=argc==4 && std::string_view(argv[3])=="--skip";
    if (argc!=3 && !Skip) return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    Span Sole,Touch,Back,Thumb,Over,Table,Height,Radius;
    int Poses=0;
    using namespace PosadkaReunion::Gesture;
    using Phase=X::Phase;
    for (int Hz:{30,60,120}) for (int Pick:{1,2})
    {
        X::Take V{},Prior{};
        V.Now=Phase::Call;V.Rescue=Pick==1 ? 4:1;V.Roma=true;
        Span PhoneCut,ArmStep,Release,Raise,Camera;
        std::vector<Point> Last;
        for (int I=0;I<75*Hz;++I)
        {
            const int End=I+1;
            const bool Friend=V.WantsFriend();
            assert(X::ActorVisible(V,Friend) && !X::ActorVisible(V,!Friend));
            const auto M=X::Where(V,Friend);
            // Монтаж на другое место и на второго героя не сравниваем.
            const bool Continuous=I && Friend==Prior.WantsFriend() && X::AtWindow(V)==X::AtWindow(Prior);
            const bool Read=V.Now==Phase::Scan || (Prior.Now==Phase::Scan && V.Now==Phase::Clue)
                || (Prior.Now==Phase::Choice && V.Now==Phase::Message && Pick==2);
            if (Continuous && ((Read && Prior.Now!=Phase::Call) || (Prior.Now==Phase::Pass && V.Now==Phase::Trap)))
            {
                const auto A=X::Camera(Prior).Eye,D=X::Camera(V).Eye;
                Camera.Add(std::hypot(A.X-D.X,A.Y-D.Y,A.Z-D.Z));
            }
            if (!Continuous) Last.clear();
            size_t Index=0;
            float B[27*12]{};
            const auto Closed=X::Pose(V,Friend,Gait,Rig[Friend],B);
            ++Poses;
            assert(Closed>=0.f && Closed<=1.f);
            for (float F:B) assert(std::isfinite(F));
            for (int N:{5,9})
            {
                const float S=N==5 ? 1.f:-1.f;
                const auto A=Get(B,N).Point({S*.1803f,1.383f,-.005f});
                const auto C=Get(B,N+1).Point({S*.1803f,1.093f,-.005f});
                const auto D=Get(B,N+2).Point({S*.1803f,.838f,-.005f});
                Radius.Add(std::sqrt((A+C*(-1)).Size2())-.29);
                Radius.Add(std::sqrt((D+C*(-1)).Size2())-.255);
            }
            Span Floor,Push,Buttons,Fingers,Up[2],MinX;
            const auto H=X::Handset(V);
            const auto D=X::Disk(V);
            const auto A=H.Pitch*X::Rad;
            for (const auto& U:Rig[Friend].Parts[PosadkaRig::Body].Rest)
            {
                const int K=U.Joint[0];
                const bool Right=K==11 || K==12 || K==22 || K==24;
                const bool Left=K==7 || K==8 || K==21 || K==23;
                if (!(Right || Left) && U.P.Y>.125f) continue;
                const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                Floor.Add(P.Z);
                if (Right || Left)
                {
                    Up[Right].Add(P.Z);
                    if (Continuous)
                    {
                        assert(Index<Last.size());
                        auto& Q=Last[Index];
                        const double Step=std::hypot(P.X-Q.X,P.Y-Q.Y,P.Z-Q.Z);
                        ArmStep.Add(Step);
                        if (X::Visible(V,X::Phone) && Prior.Now!=V.Now) PhoneCut.Add(Step);
                        if (Right && V.Now==Phase::Trap && V.T<3.) Release.Add(Step);
                        if (X::GiveUp(V)>0. && X::GiveUp(Prior)<1.) Raise.Add(Step);
                        Q=P;
                    }
                    else Last.push_back(P);
                    ++Index;
                }
                if ((Right || Left) && X::AtWindow(V) && P.X>25. && P.X<73. &&
                    std::abs(P.Y)<79. && P.Z>75.) Table.Add(P.Z-X::Level);
                if (Right && V.Now==X::Phase::Pass)
                {
                    const double W=std::max(0.,std::abs(P.Y-D.Y)-3.49);
                    const double Z=std::max(0.,std::abs(P.Z-D.Z-.52)-.52);
                    Push.Add(std::hypot(P.X-D.X+5.,W,Z));
                    if (W==0. && Z==0.) MinX.Add(D.X-5.-P.X);
                }
                if (Left && X::Visible(V,X::Phone))
                {
                    const double L=P.X-H.P.X,T=P.Z-H.P.Z;
                    const double X0=L*std::cos(A)+T*std::sin(A),Z=T*std::cos(A)-L*std::sin(A);
                    if (std::abs(P.Y-H.P.Y)>6.83 || std::abs(Z)>3.14) continue;
                    if (K==23) Buttons.Add(X0);else if (K==8 || K==21) Fingers.Add(X0);
                }
            }
            Sole.Add(Floor.Lo);
            if (X::Visible(V,X::Phone)){Back.Add(Fingers.Lo);Thumb.Add(Buttons.Hi);}
            if (V.Now==X::Phase::Pass)
            {
                Touch.Add(Push.Lo);
                if (MinX.Lo<1.e4) Over.Add(MinX.Lo);
            }
            if (X::GiveUp(V)>=1.) for (const auto& Hand:Up) Height.Add(Hand.Hi);
            assert(Index==Last.size());
            const int Digit=End==21*Hz ? (Skip ? 3:2):End==33*Hz ? Pick:0;
            const bool E=(!Skip && End==24*Hz) || (I>=44*Hz && I<45*Hz);
            Prior=V;
            V.Advance(1./Hz,Digit,E,End==60*Hz);
        }
        assert(V.Ready() && V.Pick==Pick && V.Heard!=Skip);
        std::printf("%d Hz pick %d max cm/frame  phone %.4f release %.4f raise %.4f camera %.4f all %.4f\n",
            Hz,Pick,PhoneCut.Hi,Release.Hi,Raise.Hi,Camera.Hi,ArmStep.Hi);
#ifndef P35_ACTING_BASELINE
        // Допуски в см/с, измерение по вершинам обеих кистей.
        assert(PhoneCut.Within(0.,10./Hz) && Camera.Within(0.,2./Hz));
        assert(Release.Within(0.,125./Hz) && Raise.Within(0.,160./Hz) && ArmStep.Within(0.,255./Hz));
#endif
    }
    // Мировые расстояния в см, погрешность длины костей в метрах.
    assert(Poses==75*2*(30+60+120) && Sole.Within(-.01,.01) && Radius.Within(-1.e-5,1.e-5));
    assert(Back.Within(.4,.56) && Thumb.Within(-.54,-.41));
    assert(Touch.Within(0.,.04) && Over.Within(-.01,.04));
    assert(Table.Within(0.,105.) && Height.Within(174.,193.));
    std::printf("%d poses\n",Poses);
    auto Log=[](const char* Tag,Span P){std::printf("%s %.6f ... %.6f\n",Tag,P.Lo,P.Hi);};
    Log("sole",Sole);Log("touch",Touch);Log("back",Back);Log("thumb",Thumb);Log("over",Over);
    Log("table",Table);Log("height",Height);Log("arm",Radius);
}
