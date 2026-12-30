// №25. Портреты двух актёров и текущий кадр у стойки из игровых сеток.
#include "../Source/Posadka35/PosadkaBulletinStage.h"
#include "BulletinReview.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "WardExport.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace
{
namespace S=PosadkaBulletin;
namespace fs=std::filesystem;
using Bones=std::array<float,27*12>;
template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}
struct Cast
{
    PosadkaRig::Model Writer,Pilot;
    PosadkaGait::Library Gait;
    Cast(const fs::path& Data,const fs::path& Friend)
    {
        Load(Gait,Data/"runtime/hero.gait");
        Load(Writer,Data/"runtime/hero.rig");
        Load(Pilot,Friend/"runtime/utug.rig");
        assert(!PosadkaUtug::IsWitness(Writer) && PosadkaPortrait::Fit(Writer) && PosadkaScalp::Fit(Writer));
        assert(PosadkaOral::Fit(Writer,false) && PosadkaUtug::IsWitness(Pilot) && PosadkaOral::Fit(Pilot,true));
    }
    float Place(const S::Take& N,const fs::path& Out) const
    {
        Bones B{};
        const float Blink=S::Pose(N,Gait,Pilot,B.data());
        const auto C=S::Face(N);
        const float Closed=C.Lids(Blink);
        for (float V:B) assert(std::isfinite(V));
        assert(Closed>=0 && Closed<=1.0001f && !C.Smile);
        if (!Out.empty()) WardSkin(Out/"utug.bin",Pilot,B,C,Closed,true,false);
        if (N.Now!=S::Phase::Replay || !N.Mark || N.T>1.2) return -1.f;
        const auto Target=PosadkaFirst::Local(S::Partner,{6.2f,-6.f,107.27f});
        float Best=1.f;
        for (const auto& V:Pilot.Parts[PosadkaRig::Body].Rest)
        {
            if (V.P.X<.1f || V.P.Y>.76f || V.P.Y<.59f) continue;
            const auto P=PosadkaRig::Bone(B.data(),V).Point(V.P);
            Best=std::min(Best,(P+Target*(-1.f)).Size2());
        }
        return std::sqrt(Best)*1000.f;
    }
    void Portrait(const fs::path& Out,bool Friend) const
    {
        Bones B{};
        const auto& Model=Friend ? Pilot:Writer;
        auto Layer=PosadkaDuoPose::State{}.Frame(.34f,Friend,false);
        Layer.Posture.Focus=1;
        Layer.Posture.Pitch=-.02f;
        Layer.Posture.Turn=Friend ? .028f:-.035f;
        Layer.EyePitch=0;
        Layer.EyeYaw=0;
        Layer.Gaze(Model,B.data(),2.f);
        Gait.Sample(.34f,0,0,0,0,0,2,B.data(),&Layer.Posture);
        PosadkaFooting::Align(Model,B.data(),0,0,0);
        PosadkaFace::Cue C;
        C.Brow=-.17f;
        C.Tension=Friend ? .84f:.28f;
        WardSkin(Out/(Friend ? "utug.bin":"hero.bin"),Model,B,C,.055f,Friend,false);
    }
};
void Frame(const S::Take& N)
{
    const auto C=S::Camera(N);
    std::printf("%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f",
        C.Eye.X,C.Eye.Y,C.Eye.Z,C.Target.X,C.Target.Y,C.Target.Z,C.Fov,C.Cut,
        S::Pad.X,S::Pad.Y,S::Pad.Z,S::Partner.X,S::Partner.Y,S::Partner.Z,S::Partner.Yaw);
    int I=0;
    for (const auto& L:S::Lamps)
        std::printf(",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",L.P.X,L.P.Y,L.P.Z,L.R,L.G,L.B,S::Output(N,I++));
    std::puts("");
}
}
int main(int argc,char** argv)
{
    using namespace BulletinReview;
    if (argc!=3 && argc!=5) return 2;
    Cast Actors(argv[1],argv[2]);
    if (argc==5)
    {
        const fs::path Out=argv[3];
        const int End=std::atoi(argv[4]);
        if (End<0)
        {
            Actors.Portrait(Out,false);
            Actors.Portrait(Out,true);
            return 0;
        }
        if (End>3000) return 2;
        const auto N=AtTick(End);
        Actors.Place(N,Out);
        Frame(N);
        return 0;
    }
    std::puts("hz,time,phase,shot,offset,marked,matched,answer,jaw,remote_gap_mm");
    std::array<S::Take,751> Check{};
    int Poses=0,Touches=0;
    float Maximum=0.f;
    for (const int Hz:{30,60,120})
    {
        auto N=Start();
        for (int I=0;I<25*Hz;++I)
        {
            const float Distance=Actors.Place(N,{});
            if (Distance>=0.f){++Touches;Maximum=std::max(Maximum,Distance);}
            const auto C=S::Camera(N);
            if (I%(Hz/30)==0)
            {
                auto& P=Check[I/(Hz/30)];
                if (Hz==30) P=N;
                assert(P.Now==N.Now && P.Mark==N.Mark && P.Offset==N.Offset && P.Choice==N.Choice &&
                       P.Matched==N.Matched && P.T==N.T && S::Camera(P).Cut==C.Cut && S::Face(P)==S::Face(N));
            }
            if (I%(Hz/10)==0)
                std::printf("%d,%.1f,%d,%d,%d,%d,%d,%d,%.5f,%.3f\n",Hz,double(I)/Hz,int(N.Now),
                    C.Cut,N.Offset,N.Mark,N.Matched,N.Choice,S::Face(N).Jaw,Distance);
            N.Advance(1./Hz,Keys(I*(120/Hz)));
            ++Poses;
        }
        assert(N.Ready() && N.Matched && N.Choice==3);
    }
    std::fprintf(stderr,"BulletinCast: %d poses, %d button samples, max %.3f mm\n",Poses,Touches,Maximum);
    assert(Touches>20 && Maximum<2.f);
}
