// №78. Движение клавиши разрешено только под пальцем.
// На границе фаз сравниваем одни и те же кости в системе конкретного актёра.
#include "PosadkaSpoolStage.h"
#include "PosadkaDelivery.h"
#include "PosadkaUtug.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
namespace X=PosadkaSpool;
using namespace PosadkaRig;
using Phase=X::Phase;
using PosadkaReunion::Gesture::Get;
template<class T> void Read(T& ModelData,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && ModelData.Load(Bytes.data(),Bytes.size()));
}

double Distance(Vec A,Vec B){return 100.*std::sqrt((A+B*(-1.f)).Size2());}
struct Sample
{
    Vec Nose;
    PosadkaFace::Cue F;
    float Lids;
    double Gap;
};
Sample Inspect(const X::Take& V,bool Friend,const Model& Rig,const PosadkaGait::Library& G)
{
    float B[27*12]{};
    const auto F=X::Face(V,Friend);
    const float Lids=F.Lids(X::Pose(V,Friend,G,Rig,B));
    const auto FacePoint=Get(B,4).Point({0,1.637f,.146f});
    double Gap=1000.;
    if (Friend && V.Now==Phase::Listen)
    {
        const auto Key=X::Place(V,X::CueKey);
        const auto Mark=X::Where(V,true);
        for (const auto& U:Rig.Parts[Body].Rest)
        {
            if (U.P.Y<.56f || U.P.Y>.82f || U.P.X<.09f) continue;
            const auto Q=Bone(B,U).Point(U.P).UE(100);
            const double D=std::max({std::abs(Q.X+Mark.X-Key.X)-2.21,
                std::abs(Q.Y+Mark.Y-Key.Y)-3.1,Q.Z-Key.Z-1.824});
            Gap=std::min(Gap,D);
        }
        assert(Gap>-.005 && Gap<3.51);
    }
    return {FacePoint,F,Lids,Gap};
}
void Run(int Hz,bool Friend,int Wait,int Press,const Model& Rig,const PosadkaGait::Library& G)
{
    X::Take V;
    V.Engineer=true;
    V.Recorded=Press!=0;
    V.Cut(Phase::Entry);
    const double Dt=1./Hz;
    int Dips=0,Floating=0,Switches=0;
    double FloatGap=0.,Head=0.,Gaze=0.,Jaw=0.,Brow=0.,Lids=0.,PeakTap=0.,Lowest=1.;
    const int HitTick=Press ? Press==1 ? Hz*3/2:Hz*22/10-1:-1;
    bool Replay=false;
    Sample Prev{};
    auto PhaseBefore=Phase::Idle;
    int Previous=-1;
    double Key=0.;
    for (int I=0;I<75*Hz;++I)
    {
        const auto Now=Inspect(V,Friend,Rig,G);
        if (I && (PhaseBefore!=V.Now || Previous!=V.Part()))
        {
            ++Switches;
            Head=std::max(Head,Distance(Prev.Nose,Now.Nose));
            Gaze=std::max(Gaze,double(std::max(std::abs(Prev.F.Pitch-Now.F.Pitch),std::abs(Prev.F.Glance-Now.F.Glance))));
            Jaw=std::max(Jaw,double(std::abs(Prev.F.Jaw-Now.F.Jaw)));
            Brow=std::max(Brow,double(std::abs(Prev.F.Brow-Now.F.Brow)));
            Lids=std::max(Lids,double(std::abs(Prev.Lids-Now.Lids)));
        }
        if (!X::Speaking(V,Friend)) assert(Now.F.Jaw==0.f && Now.F.Round==0.f);
        if (V.Now==Phase::Listen && Friend)
        {
            const double Current=X::Press(V);
            if (PhaseBefore==Phase::Listen)
                PeakTap=std::max(PeakTap,std::abs((Prev.Gap-Now.Gap)+.36*(Current-Key)));
            if (Current>0.)
            {
                ++Dips;
                FloatGap=std::max(FloatGap,Now.Gap);
                if (Now.Gap>.005) ++Floating;
            }
            Lowest=std::min(Lowest,Now.Gap);
            Key=Current;
        }
        Prev=Now;
        PhaseBefore=V.Now;
        Previous=V.Part();
        const int Digit=V.Now==Phase::Choice && V.T+1.e-6>=Wait*Dt ? Press+1:0;
        if (V.Ready())
        {
            assert(V.Caught==bool(Press));
            if (Replay) break;
            V.Advance(Dt,0,false,true);
            Replay=true;
        }
        else V.Advance(Dt,Digit,V.Now==Phase::Listen && std::lround(V.T*Hz)==HitTick);
    }
    assert(Replay && V.Ready() && V.Caught==bool(Press) && Switches>17);
    if (Friend) assert((Dips>0)==bool(Press));
    std::printf("%d,%s,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d,%.5f,%.5f\n",Hz,
        Friend ? "Utug":"Tsarev",Wait,HitTick,Switches,Head,Gaze,Jaw,Brow,Lids,Dips,Floating,FloatGap,PeakTap);
    std::fflush(stdout);
#ifndef P35_ACTING_BASELINE
    assert(!Floating && Head<1. && Gaze<.04 && Brow<.055 && Jaw<.06);
    if (Friend && Press) assert(Lowest<.005 && PeakTap<54./Hz);
#endif
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Model R[2];
    PosadkaGait::Library G;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(R[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(R[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(R[1]) && PosadkaOral::Fit(R[1],true));
    std::puts("hz,actor,choice_wait_ticks,hit_tick,edges,head_cm,gaze,jaw,brow,lids,pressed_ticks,air_ticks,air_gap_cm,finger_step_cm");
    for (int Hz:{30,60,120}) for (bool U:{false,true})
        for (int Wait:{0,Hz/6,Hz*2}) for (int Press:{0,1,2}) Run(Hz,U,Wait,Press,R[U],G);
}
