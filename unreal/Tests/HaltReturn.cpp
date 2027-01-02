// №79. Переигрываем ответ после финальной паузы. Обе руки поддержки и мимика.
#include "PosadkaHaltStage.h"
#include "PosadkaDelivery.h"
#include "PosadkaUtug.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
namespace X=PosadkaHalt;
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
    Vec Head,Elbow,Wrist,End,Other;
    PosadkaFace::Cue F;
};
Sample Inspect(const X::Take& V,bool Friend,const Model& Rig,const PosadkaGait::Library& G)
{
    float B[27*12]{};
    X::Pose(V,Friend,G,Rig,B);
    const int I=Friend ? 5:9;
    const float S=Friend ? 1.f:-1.f;
    return {Get(B,4).Point({0,1.637f,.146f}),
            Get(B,I+1).Point({S*.1803f,1.093f,-.005f}),
            Get(B,I+2).Point({S*.1803f,.838f,-.005f}),
            Get(B,Friend ? 21:22).Point({S*.1673f,.665f,-.0081f}),
            Get(B,Friend ? 11:7).Point({-S*.1803f,.838f,-.005f}),X::Face(V,Friend)};
}
void Run(int Hz,bool Friend,int Wait,int Plan,const Model& Rig,const PosadkaGait::Library& G)
{
    X::Take V;
    V.Called=Plan>=5;
    V.Pick=V.Called ? 3:0;
    V.Cut(Phase::Entry);
    const bool Hit=Plan%2==1;
    const int Choice=(Plan+1)/2;
    const double Dt=1./Hz;
    double Head=0.,Arm=0.,Brow=0.,Peak=0.,Retry=0.,Reach=0.;
    int Switches=0;
    bool Replay=false;
    Sample Prev{};
    auto PhaseBefore=Phase::Idle;
    int Previous=-1;
    for (int I=0;I<100*Hz;++I)
    {
        const auto Now=Inspect(V,Friend,Rig,G);
        if (I)
        {
            const double Shift=std::max({Distance(Prev.Elbow,Now.Elbow),Distance(Prev.Wrist,Now.Wrist),Distance(Prev.End,Now.End)});
            // На пути вокруг койки руки идут в противофазе шагу.
            // Отдельные пределы скорости для взмаха и неподвижной опоры.
            const bool Going=!Friend && V.Pick==1 &&
                ((V.Now==Phase::Source && V.T>3.1) || V.Now==Phase::Listen);
            if (!Going) Peak=std::max(Peak,Shift);
#ifndef P35_ACTING_BASELINE
            if (Going) assert(Shift*Hz<300. && Distance(Prev.Head,Now.Head)*Hz<95.);
#endif
            if (PhaseBefore!=V.Now || Previous!=V.Part())
            {
                ++Switches;
                if (!Going)
                {
                    Head=std::max(Head,Distance(Prev.Head,Now.Head));
                    Arm=std::max(Arm,Shift);
                }
                Brow=std::max(Brow,double(std::abs(Prev.F.Brow-Now.F.Brow)));
                if (PhaseBefore==Phase::Review) Retry=std::max(Shift,Distance(Prev.Other,Now.Other));
                if (Friend && V.Now==Phase::Review) assert(Distance(Prev.Other,Now.Other)*Hz<3.);
            }
            if (Replay && (V.Now==Phase::Choice || (V.Now==Phase::Source && V.T<2.)))
                Reach=std::max(Reach,Shift);
        }
        Prev=Now;
        PhaseBefore=V.Now;
        Previous=V.Part();
        if (V.Ready())
        {
            assert(V.Caught==Hit && V.Done && V.Pick==(Replay ? 3-Choice:Choice));
            if (V.Called || Replay) break;
            V.Advance(Dt,0,false,true);
            assert(V.Now==Phase::Choice && V.Done && V.Caught==Hit && V.Pick==0);
            Replay=true;
        }
        else
        {
            const int Digit=V.Now==Phase::Choice && V.T+1.e-6>=Wait*Dt ? (Replay ? 3-Choice:Choice):0;
            V.Advance(Dt,Digit,Hit && V.Window());
        }
    }
    assert(V.Ready() && Replay!=V.Called);
    std::printf("%d,%s,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",Hz,
        Friend ? "Utug":"Tsarev",Wait,Plan,Switches,Head,Brow,Arm,Retry,Reach,Peak);
    std::fflush(stdout);
#ifndef P35_ACTING_BASELINE
    // Во время перевода взгляда на друга (6-я секунда After) голова
    // движется даже на смене плана. Сравниваем скорости при разном шаге.
    assert(Head*Hz<18. && Brow*Hz<.20 && Arm*Hz<25. && Retry*Hz<3.);
    assert(Reach*Hz<138. && Peak*Hz<168.);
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
    std::puts("hz,actor,choice_wait_ticks,plan,edges,head_cm,brow,arm_cm,retry_cm,return_peak_cm,peak_cm");
    for (int Hz:{30,60,120}) for (bool U:{false,true})
        for (int Wait:{0,Hz/6,Hz*2}) for (int Plan=1;Plan<=6;++Plan) Run(Hz,U,Wait,Plan,R[U],G);
}
