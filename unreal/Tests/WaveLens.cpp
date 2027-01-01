// Проверка планов после выбора на мосту, позы с игровых ригов.
#include "StarletCast.h"
#include "StairsSight.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"
#include "BridgeRig.h"
#include <numbers>

namespace
{
using namespace StarletReview;
namespace X=PosadkaSummit;
namespace W=PosadkaWave;
using P=X::Phase;
using PosadkaFirst::Point;
using PosadkaFirst::Get;
using PosadkaRig::Vec;
struct Frame
{
    double Nearest=1.e6,Across=0.,Vertical=0.;
    int Gaze=0,Total=0;
    void Inspect(const PosadkaFirst::Shot& C,Point At,bool Eye=true)
    {
        const auto Sub=[](Point A,Point B){return Point{A.X-B.X,A.Y-B.Y,A.Z-B.Z};};
        const auto D=Sub(C.Target,C.Eye),Q=Sub(At,C.Eye);
        const double R=std::hypot(D.X,D.Y),L=std::hypot(R,D.Z);
        const double Depth=(D.X*Q.X+D.Y*Q.Y+D.Z*Q.Z)/L;
        const double Width=Depth*std::tan(C.Fov*std::numbers::pi/360.);
        assert(Depth>10.);
        Across=std::max(Across,std::abs((D.X*Q.Y-D.Y*Q.X)/(R*Width)));
        Vertical=std::max(Vertical,std::abs(2.39*(Q.Z*R-D.Z*(D.X*Q.X+D.Y*Q.Y)/R)/(L*Width)));
        if (Eye) ++Gaze;
    }
};
void Angles(Cast& People,int Hz,int End,bool Sync)
{
    X::Take V;
    V.Now=P::Done;V.Past.Record=End==5 ? PosadkaChapters::Profile::Violent:PosadkaChapters::Profile::Clean;
    V.Past.GarageDollars=End==7 ? PosadkaChapters::GarageTarget:PosadkaChapters::GarageTarget-1;
    V.Bond=V.Past.Bond=PosadkaChapters::Trust::InSync;
    assert(V.Arrive());
    for (int I=0;I<12*Hz;++I) V.Advance(1./Hz,0,false,false);
    assert(V.Decide(End==4 ? 1:2,false,false));
    for (int I=0;I<3*Hz/2;++I) V.Advance(1./Hz,0,false,false);
    assert(V.Decide(0,true,false) && V.WaveEnding==End);
    for (int I=0;I<6*Hz;++I) V.Advance(1./Hz,0,false,false);
    assert(V.Now==P::Wave);
    Frame R[16]{};
    StairsSight::Actor Casts[]{StairsSight::Actor(People.Writer),StairsSight::Actor(People.Pilot)};
    int Flashes=0;
    bool Lamp=false;
    for (int I=0;I<=12*Hz;++I)
    {
        if (End>=6 && I==12*Hz) {assert(V.Now==(End==7 ? P::Years:P::Shore) && !V.AtWave());break;}
        const double T=V.WaveTime();
        const auto C=X::Camera(V);
        const int Id=C.Cut;
        assert(V.AtWave() && T>=0. && T<=12.+1.e-5 && ((Id>=1082 && Id<=1096) || Id==1133));
        const bool Lit=W::Flash(V)>0.;
        Flashes+=Lit && !Lamp;
        Lamp=Lit;
        if (End==4 && T>=5.07 && T<6.12) assert(Id==1086 && C.Eye.Y<0.);
        const bool Follow=Id==1133;
        assert(Follow==(End==5 && T+1.e-6>=5.86 && T+1.e-6<6.42));
        auto& A=R[Follow ? 15:Id-1082];
        if (Id==1092)
        {
            // Центры кругов и верхняя граница брызг второго прыжка.
            for (int J:{0,1})
            {
                const auto Water=W::Surface(V,W::Outer+J*W::Layers);
                if (Water.Show) A.Inspect(C,Water.At,false);
            }
            const auto Spray=W::Surface(V,W::Crown+W::Layers);
            if (Spray.Show) A.Inspect(C,{Spray.At.X,Spray.At.Y,Spray.At.Z+127.*Spray.Size.Z},false);
        }
        if (Id==1093)
        {
            const auto Disk=PosadkaStairs::DiskPlace(W::Opening(V));
            assert(X::Visible(V,X::HardDisk));
            for (double Side:{-1.,1.}) for (double Edge:{-1.,1.})
                A.Inspect(C,{Disk.X+Side*5.,Disk.Y+Edge*3.5,Disk.Z},false);
            if (T>11.55) assert(C.Eye.X==3. && C.Eye.Y==16.);
        }
        ++A.Total;
        for (int J=0;J<2;++J)
        {
            const auto& Actor=Casts[J];
            Bones B{};
            const bool U=J!=0;
            X::Pose(V,U,People.Gait,Actor.Rig,B.data());
            const auto M=X::Where(V,U);
            A.Nearest=std::min(A.Nearest,double(Actor.Gap(B.data(),M,C.Eye)));
            if (Id==1088)
                for (int K:{15,19})
                {
                    const auto Boot=PosadkaTerms::Players::Place(M,Get(B.data(),K).Point({K==15 ? .095f:-.095f,0,.11f}));
                    A.Inspect(C,{Boot.X,Boot.Y,Boot.Z},false);
                }
            if (Follow)
            {
                if (!U) continue;
                const auto Palm=PosadkaTerms::Players::Place(M,Get(B.data(),21).Point({.1673f,.6914f,-.0081f}));
                A.Inspect(C,{Palm.X,Palm.Y,Palm.Z},false);
            }
            if (Id==1082 || (Id==1086 && !U) || (Id==1089 && U) || Id==1092 || Id==1093 ||
                (Id==1095 && U)) continue;
            if (Id==1086 && U && T>=5.19 && T<=5.61)
            {
                // В том же кадре должны помещаться и глаза, и кисть.
                const auto Hand=PosadkaTerms::Players::Place(M,Get(B.data(),22).Point({-.1673f,.6914f,-.0081f}));
                A.Inspect(C,{Hand.X,Hand.Y,Hand.Z},false);
            }
            for (int K=0;K<2;++K)
            {
                const auto Eye=Get(B.data(),25+K).Point(Actor.Rig.Centers[K]);
                const auto At=Get(B.data(),4).Point(Eye).UE(100);
                const double Yaw=M.Yaw*std::numbers::pi/180.;
                const Point Q{M.X+At.X*std::cos(Yaw)-At.Y*std::sin(Yaw),
                    M.Y+At.Y*std::cos(Yaw)+At.X*std::sin(Yaw),M.Z+At.Z};
                if (Q.Z>=-636.) A.Inspect(C,Q);
            }
        }
        if (I!=12*Hz) V.Advance(1./Hz,0,Sync && !V.TriedBeat && T>=1.62,false);
    }
    assert(V.Now==(End==7 ? P::Years:End==6 ? P::Shore:P::LastFrame) && V.Rhythm==Sync && Flashes==(End==4 ? 2:0));
    for (int I=0;I<16;++I)
    {
        const auto& A=R[I];
        if (!A.Total) continue;
        std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.4f,%.4f\n",Hz,End,Sync,I==15 ? 1133:I+1082,A.Total,A.Gaze,
            A.Nearest,A.Across,A.Vertical);
        std::fflush(stdout);
        assert(A.Nearest>20. && A.Across<.91 && A.Vertical<.94);
    }
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    Cast People(argv[1],argv[2]);
    BridgeRig(People.Writer);BridgeRig(People.Pilot);
    for (const auto T:{1.319,1.32,1.65,1.98,1.981})
    {
        X::Take V;V.Now=P::Wave;V.T=T;V.WaveEnding=4;
        V.Advance(.01,0,true,false);
        V.T=1.64;V.Advance(.01,0,true,false);
        assert(V.TriedBeat && V.Rhythm==(T>=1.32 && T<=1.98));
        assert(V.Arrive() && !V.Rhythm && !V.TriedBeat && !V.WaveEnding);
    }
    std::puts("hz,ending,rhythm,cut,frames,eyes,near_cm,across,vertical");
    for (int Hz:{30,60,120})
    {
        for (int End=4;End<=7;++End) for (bool Sync:{false,true}) Angles(People,Hz,End,Sync);
        if (argc==4) break;
    }
}
