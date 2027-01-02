// №79. Переход от ответа к тишине и возвращение к койке, на игровом P35H.
// Опорная точка подошвы проверяется в мире, включая поворот на месте.
#include "PosadkaHaltStage.h"
#include "StarletCast.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace H=PosadkaHalt;
using PosadkaRig::Vec;
using PosadkaFirst::Mark;
using PosadkaReunion::Gesture::Get;

Vec World(Mark M,Vec P)
{
    const auto V=P.UE(100);
    const float A=M.Yaw*std::numbers::pi_v<float>/180.f,C=std::cos(A),S=std::sin(A);
    return {M.X+C*V.X-S*V.Y,M.Y+S*V.X+C*V.Y,M.Z+V.Z};
}
double Flat(Vec A,Vec B){return std::hypot(A.X-B.X,A.Y-B.Y);}
void Run(const StarletReview::Cast& R,int Hz)
{
    H::Take V;
    V.Done=V.Caught=true;
    V.Pick=1;V.Cut(H::Phase::Source);
    V.Clock=14.;
    int Touches=0,Planted=0,Last=-1;
    double Speed=0.,Travel=0.,Reach=0.,Slide=0.,Height=0.,Between=1.e4,Joint=0.;
    Vec Support{},Prev{},LastHead{},LastHand[2]{};
    Vec Anchor[2][2]{},PreviousKnee[2]{};
    double Before=0.,After=0.,Loaded=0.;
    const auto& Model=R.Writer;
    for (int I=0;I<=16*Hz;++I)
    {
        const double T=double(I)/Hz;
        const auto M=H::Where(V,false);
        const Vec Centre{M.X,M.Y,M.Z};
        float B[27*12]{};
        H::Pose(V,false,R.Gait,Model,B);
        for (float F:B) assert(std::isfinite(F));
        const auto Head=World(M,Get(B,4).Point({0,1.637f,.146f}));
        if (I)
        {
            Travel+=Flat(Prev,Centre);
            Speed=std::max(Speed,Hz*Flat(Prev,Centre));
            Joint=std::max(Joint,Hz*std::sqrt(double((Head+LastHead*(-1)).Size2())));
        }
        LastHead=Head;Prev=Centre;
        if (H::Exit::Latch(T)>.999f)
        {
            assert(std::abs(M.X-256.f)<.001 && std::abs(M.Y-40.f)<.001);
            assert(H::Camera(V).Cut==1791);
            ++Touches;
        }
        if (T>=15.5 || T<4.1) assert(Flat(Centre,{-7,-41,0})<.001);
        const H::Exit::Path Trip(T);
        Vec Feet[2];
        for (int J:{0,1})
        {
            const float S=J ? -1.f:1.f;
            const int K=13+4*J;
            const Vec Hip=Get(B,K).Point({.095f*S,.94f,0});
            const Vec Knee=Get(B,K+1).Point({.095f*S,.5f,0});
            const Vec Ankle=Get(B,K+2).Point({.095f*S,.08f,0});
            assert(std::abs(std::sqrt((Hip+Knee*(-1)).Size2())-.44f)<.0001f);
            assert(std::abs(std::sqrt((Knee+Ankle*(-1)).Size2())-.42f)<.0001f);
            Feet[J]=World(M,Ankle);
            // До первого отрыва и после последнего шага у койки.
            // Две точки ботинка ловят в том числе вращение вокруг пятки.
            if (T<=H::Exit::OutMs*.001 || T>=H::Exit::Land(true,H::Exit::BackCount)*.001)
            {
                for (int Toe:{0,1})
                {
                    const auto P=World(M,Get(B,K+2).Point({S*.095f,.002f,Toe ? .17f:-.05f}));
                    if (!I) Anchor[J][Toe]=P;
                    auto& Drift=T<8. ? Before:After;
                    Drift=std::max(Drift,Flat(Anchor[J][Toe],P));
                }
                if (I && T<8.) Loaded=std::max(Loaded,Hz*std::sqrt(double((Knee+PreviousKnee[J]*(-1)).Size2())));
            }
            PreviousKnee[J]=Knee;
            const auto Hand=World(M,Get(B,J ? 22:21).Point({.1673f*S,.661f,-.0081f}));
            if (I) Reach=std::max(Reach,Hz*std::sqrt(double((Hand+LastHand[J]*(-1)).Size2())));
            LastHand[J]=Hand;
        }
        Between=std::min(Between,Flat(Feet[0],Feet[1]));
        if (H::Exit::Abroad(T)==1.f)
        {
            const int Index=int(Trip.N);
            const int J=(Index%2==0 ? 1:0);
            const int Shoe=J ? 19:15;
            const auto Sole=World(M,Get(B,Shoe).Point({J ? -.095f:.095f,.002f,.082f}));
            if (Index!=Last) {Last=Index;Support=Sole;++Planted;}
            else Slide=std::max(Slide,Flat(Support,Sole));
            float Low=1000.f;
            for (const auto& U:Model.Parts[PosadkaRig::Body].Rest)
            {
                if (U.P.Y>.125f || (U.P.X<0)!=bool(J)) continue;
                Low=std::min(Low,PosadkaRig::Bone(B,U).Point(U.P).Y);
            }
            Height=std::max(Height,std::abs(100.*Low));
        }
        V.Advance(1./Hz,0,false);
    }
    std::printf("%d,%d,%d,%.3f,%.3f,%.6f,%.3f,%.3f,%.3f,%.3f,%.6f,%.6f,%.4f\n",
                Hz,Planted,Touches,Travel,Speed,Slide,Height,Between,Joint,Reach,Before,After,Loaded);
    std::fflush(stdout);
#ifndef P35_CRADLE_BASELINE
    assert(Before<.003 && After<.003 && Loaded<.2);
#endif
    assert(Touches>=Hz*.32 && Planted==36);
    assert(Travel>1150. && Travel<1200. && Speed<205. && Between>18.);
    assert(Slide<.002 && Height<.45 && Joint<270. && Reach<560.);
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,stances,handle_frames,distance_cm,speed_cm_s,sole_drift_cm,support_height_cm,ankle_spacing_cm,head_cm_s,hand_cm_s,bed_start_cm,bed_end_cm,loaded_knee_m_s");
    for (int Hz:{30,60,120}) Run(R,Hz);
}
