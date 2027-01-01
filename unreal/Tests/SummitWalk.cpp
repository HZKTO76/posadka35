// №93. Проверка прохода, опоры, касания костяшек и ожидания на игровых P35H.
// Запуск из unreal/ — SummitWalk <PosadkaData> <UtugData> > summit-walk.csv
#include "../Source/Posadka35/PosadkaSummitWalk.h"
#include "../Source/Posadka35/PosadkaRotorCraft.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
namespace W=PosadkaSummit::Walk;
namespace fs=std::filesystem;
using namespace PosadkaReunion::Gesture;
using W::Detail::Place;
using Pose=std::array<float,27*12>;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Range
{
    float Min=1.e7f,Max=-1.e7f;
    void Add(float X)
    {
        assert(std::isfinite(X));
        Min=std::min(Min,X);Max=std::max(Max,X);
    }
};

// Огибающая носа и плоскости вращения берётся из игровых деталей.
// Нос полностью позади актёров, винт над ними при любом угле.
struct Envelope
{
    Range Hull,Disc;
    Envelope()
    {
        namespace C=PosadkaRotor::Craft;
        for (int Part:{C::Hull,C::Interior,C::Engine})
            for (const auto& V:C::Part(Part).Vertices) Hull.Add(V.Position[0]);
        for (const auto& V:C::Part(C::Main).Vertices)
            Disc.Add(float(C::Mast.Z-C::Ground)+V.Position[2]);
    }
};
struct Run
{
    const Envelope& Aircraft;
    explicit Run(const Envelope& E):Aircraft(E) {}
    Range Lead,Ground,Lengths[2],Door,Pass,Wind,Step,Lids,Slip,Hit[2],Clear;
    Vec Previous[7]{};
    int Frames=0;

    void Test(double T,int Hz,bool U,const PosadkaFirst::Mark& M,const PosadkaRig::Model& Rig,const Pose& P)
    {
        const float* B=P.data();
        const W::Detail::Steps Walk(T,U);
        for (float X:P) assert(std::isfinite(X));
        const auto Follow=[&](int I,Vec Local,bool Standing=false)
        {
            const auto Q=Place(M,Local);
            if (Frames)
            {
                const float Delta=std::sqrt((Q+Previous[I]*(-1)).Size2());
                Step.Add(Delta*Hz);
                if (Standing) Slip.Add(std::hypot(Q.X-Previous[I].X,Q.Y-Previous[I].Y));
            }
            Previous[I]=Q;
        };
        Follow(0,Get(B,4).Point({0,1.65f,.01f}));
        for (int K:{5,9})
        {
            const float S=K==5 ? 1.f:-1.f;
            const auto A=Get(B,K).Point({S*.1803f,1.383f,-.005f});
            const auto E=Get(B,K+1).Point({S*.1803f,1.093f,-.005f});
            const auto H=Get(B,K+2).Point({S*.1803f,.838f,-.005f});
            const auto Hip=Get(B,K+8).Point({S*.095f,.94f,0});
            const auto Knee=Get(B,K+9).Point({S*.095f,.5f,0});
            const auto Heel=Get(B,K+10).Point({S*.095f,.08f,0});
            Lengths[0].Add(std::sqrt((A+E*(-1)).Size2())-.29f);
            Lengths[0].Add(std::sqrt((E+H*(-1)).Size2())-.255f);
            Lengths[1].Add(std::sqrt((Hip+Knee*(-1)).Size2())-.44f);
            Lengths[1].Add(std::sqrt((Knee+Heel*(-1)).Size2())-.42f);
            const int Start=K==5 ? 1:4;
            const bool Plant=int(Walk.N)%2==(S>0.f ? 1:0) &&
                Walk.N-std::floor(Walk.N)>Walk.Count/(5.4*Hz);
            Follow(Start,E);Follow(Start+1,H);Follow(Start+2,Heel,Plant);
        }
        Range Floor,Knuckle,Feet[2];
        for (const auto& V:Rig.Parts[PosadkaRig::Body].Rest)
        {
            const auto K=V.Joint[0];
            if (T>1.7 && V.P.Y>.14f && K!=7 && K!=8 && K!=21 && K!=23 && Frames%10) continue;
            const auto Q=Place(M,PosadkaRig::Bone(B,V).Point(V.P));
            if (V.P.Y<.14f)
            {
                Floor.Add(Q.Z);Feet[V.P.X>0].Add(Q.Z);
            }
            if (T<1.7)
            {
                Pass.Add(Q.X-Aircraft.Hull.Max);
                Wind.Add(Aircraft.Disc.Min-Q.Z);
            }
            Door.Add(1400.f-Q.X);
            if (K==7 || K==8 || K==21 || K==23)
            {
                const float Gap=1400.f-Q.X;
                Knuckle.Add(Gap);
                if (U && Gap<.25f) assert(Q.Y>=22.f && Q.Y<=46.f && Q.Z>=131.f && Q.Z<=154.f);
            }
        }
        if (T<1.7 && Frames%3==0)
        {
            for (int Part:{PosadkaRig::Hair,PosadkaRig::Face})
            for (const auto& V:Rig.Parts[Part].Rest)
            {
                const auto Q=Place(M,PosadkaRig::Bone(B,V).Point(V.P));
                Pass.Add(Q.X-Aircraft.Hull.Max);
                Wind.Add(Aircraft.Disc.Min-Q.Z);
            }
        }
        Ground.Add(Floor.Min);
        if (Walk.N>=1 && Walk.N<Walk.Count) Lead.Add(Feet[int(Walk.N)%2].Min);
        if (U && T>=100.)
        {
            if (T<=100.58) Hit[0].Add(Knuckle.Min);
            else if (T<=101.22) Hit[1].Add(Knuckle.Min);
            if (T>=101.58) Clear.Add(Knuckle.Min);
            if (Knuckle.Min<.01f) assert(std::abs(T-100.32)<.02 || std::abs(T-100.94)<.02);
        }
        ++Frames;
    }
    void Report(int Hz,bool U) const
    {
        const auto Worst=[](const Range& R){return std::max(std::abs(R.Min),std::abs(R.Max));};
        std::printf("%d,%d,%d,%.5f,%.5f,%.4f,%.4f,%.2f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f\n",
            Hz,int(U),Frames,Ground.Min*10.f,Ground.Max*10.f,Lead.Max*10.f,Slip.Max*10.f,Step.Max,
            Worst(Lengths[0])*1000.f,Worst(Lengths[1])*1000.f,Door.Min*10.f,
            U ? Hit[0].Min*10.f:0.f,U ? Hit[1].Min*10.f:0.f,U ? Clear.Min:0.f,Pass.Min,Wind.Min,Lids.Max);
        std::fflush(stdout);
        assert(Worst(Ground)<.001f && Lead.Max<.4f && Slip.Max<.001f);
        assert(Worst(Lengths[0])<.000005f && Worst(Lengths[1])<.000005f);
        assert(Step.Max<720.f && Lids.Min>=0.f && Lids.Max>.99f && Lids.Max<1.0001f);
        assert(Pass.Min>9.f && Wind.Min>95.f && Door.Min>=0.f);
        if (U) assert(Hit[0].Min<.01f && Hit[1].Min<.01f && Clear.Min>23.f);
    }
};
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    const Envelope Aircraft;
    std::puts("hz,utug,poses,sole_min_mm,sole_max_mm,stance_mm,slip_xy_mm,peak_cm_s,arm_error_mm,leg_error_mm,door_mm,hit1_mm,hit2_mm,release_cm,nose_cm,rotor_cm,blink");
    for (int Hz:{30,60,120}) for (bool U:{false,true})
    {
        Run R(Aircraft);
        for (int I=0;I<=15*Hz;++I)
        {
            const double T=I<12*Hz ? I/double(Hz):100.+(I-12*Hz)/double(Hz);
            const auto M=W::Where(T,U);
            Pose P{};
            R.Lids.Add(W::Pose(T,U,Gait,Rig[U],P.data()));
            R.Test(T,Hz,U,M,Rig[U],P);
        }
        R.Report(Hz,U);
        const auto Start=W::Where(0.,U),End=W::Where(6.,U);
        assert(Start.X==(U ? 190.f:212.f) && Start.Y==(U ? 61.f:-54.f));
        assert(End.X==(U ? 1340.f:1275.f) && End.Y==(U ? 47.f:-46.f));
        Pose Rest{};
        const float Eye=W::Pose(6.,U,Gait,Rig[U],Rest.data());
        for (double T:{12.,96.,100.})
        {
            Pose Continuation{};
            assert(Eye==W::Pose(T,U,Gait,Rig[U],Continuation.data()) && Continuation==Rest);
        }
    }
}
