// g++ -std=c++20 -O2 Tests/CrouchBlend.cpp -o Saved/CrouchBlend
// Saved/CrouchBlend Content/PosadkaData <UtugData>
#include "../Source/Posadka35/PosadkaCheckoutPose.h"
#include "../Source/Posadka35/PosadkaBraceStage.h"
#include "../Source/Posadka35/PosadkaCargoStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using PosadkaReunion::Gesture::Get;
using PosadkaRig::Vec;
using Bones=std::array<float,27*12>;
template<class T> void Read(T& Asset,const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && Asset.Load(Bytes.data(),Bytes.size()));
}
void Pose(int Page,double T,double Time,bool Friend,const PosadkaGait::Library& Gait,
          const PosadkaRig::Model& Model,float* B)
{
    if (Page==33)
    {
        PosadkaCheckout::Take V{};
        V.Now=PosadkaCheckout::Phase::Alarm;V.T=T;V.Clock=Time;
        PosadkaCheckout::Pose(V,Friend,Gait,Model,B);
    }
    if (Page==56)
    {
        PosadkaBrace::Take V{};
        V.Now=T<4. ? PosadkaBrace::Phase::Result:PosadkaBrace::Phase::Lift;
        V.T=T<4. ? T:T-4.;V.Clock=Time;V.Held=std::max(0.,T-4.);V.Pick=2;
        PosadkaBrace::Pose(V,Friend,Gait,Model,B);
    }
    if (Page==72)
    {
        PosadkaCargo::Take V{};
        V.Now=PosadkaCargo::Phase::After;V.T=T;V.Clock=Time;V.Pick=1;
        PosadkaCargo::Pose(V,Friend,Gait,Model,B);
    }
}
float Dist(Vec A,Vec B){return 100.f*std::sqrt((A+B*(-1.f)).Size2());}
}
int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaRig::Model Rig[2];
    PosadkaGait::Library Gait;
    Read(Rig[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(Rig[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    Read(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    bool Pass=true;
    std::puts("page,utug,hz,frames,max_horizontal_cm,max_frame_cm,min_sole_cm,max_sole_cm,knee_cm_s");
    for (int Page:{33,56,72}) for (bool Friend:{false,true}) for (int Hz:{30,60,120})
    {
        if (!Friend && Page!=33) continue;
        float Drift=0,Jump=0,Lo=1.f,Hi=0.f,KneeSpeed=0;
        int Frames=0;
        const auto& Model=Rig[Friend];
        for (double Wait:{0.,3.7,8.5,10.5})
        {
            Bones First{},Prev{};
            for (int I=0;I<=(Page==33 ? 5*Hz/2:Page==56 ? 6*Hz:10*Hz);++I)
            {
                Bones B{};
                const double T=double(I)/Hz;
                Pose(Page,T,T+Wait,Friend,Gait,Model,B.data());
                if (!I) First=Prev=B;
                float Sole[2]{1.f,1.f};
                for (const auto& V:Model.Parts[PosadkaRig::Body].Rest) if (V.P.Y<.10f)
                {
                    auto& Low=Sole[V.P.X<0.f];
                    Low=std::min(Low,100.f*PosadkaRig::Bone(B.data(),V).Point(V.P).Y);
                }
                if (Page==56 && T>2.2 && T<3.5)
                    for (const auto& V:Model.Parts[PosadkaRig::Body].Rest)
                    {
                        if (V.P.Y<.13f || V.P.Y>1.11f) continue;
                        const auto P=PosadkaRig::Bone(B.data(),V).Point(V.P).UE(100);
                        if (std::abs(std::abs(P.Y)-20.f)<9.5f)
                            assert(std::hypot(P.X-28.f,P.Z-45.f)>1.449f);
                    }
                for (int J:{0,1})
                {
                    Lo=std::min(Lo,Sole[J]);Hi=std::max(Hi,Sole[J]);
                    const int K=J ? 17:13;
                    const float X=J ? -.095f:.095f;
                    const Vec H{X,.94f,0},N{X,.5f,0},A{X,.08f,0};
                    const auto Thigh=Get(B.data(),K),Shin=Get(B.data(),K+1),Boot=Get(B.data(),K+2);
                    assert(std::abs(Dist(Thigh.Point(H),Shin.Point(N))-44.f)<.001f);
                    assert(std::abs(Dist(Shin.Point(N),Boot.Point(A))-42.f)<.001f);
                    KneeSpeed=std::max(KneeSpeed,Hz*Dist(Shin.Point(N),Get(Prev.data(),K+1).Point(N)));
                    for (Vec P:{A,Vec{X,0,-.06f},Vec{X,0,.17f}})
                    {
                        const auto Q=Boot.Point(P),R=Get(First.data(),K+2).Point(P);
                        Drift=std::max(Drift,100.f*std::hypot(Q.X-R.X,Q.Z-R.Z));
                        Jump=std::max(Jump,Dist(Q,Get(Prev.data(),K+2).Point(P)));
                    }
                }
                ++Frames;
                Prev=B;
            }
        }
        std::printf("%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.3f\n",Page,Friend,Hz,Frames,Drift,Jump,Lo,Hi,KneeSpeed);
        // При смене нагрузки за стопой двигается низ голени. Ограничиваем
        // вертикальную подстройку в см/с одинаково для всех частот кадров.
        Pass=Pass && Drift<.005f && Jump*Hz<3.f && Lo>-.01f && Hi<.3f && KneeSpeed<100.f;
    }
    return Pass ? 0:1;
}
