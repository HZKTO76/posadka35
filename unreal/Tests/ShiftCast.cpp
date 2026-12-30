// №26. Проверка P35H на общей временной сетке и экспорт в Cycles.
#include "../Source/Posadka35/PosadkaShiftStage.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "WardExport.h"
#include "ShiftReview.h"
#include <cstdio>
#include <iterator>

namespace
{
namespace S=PosadkaShift;
namespace fs=std::filesystem;
template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}
void PrintFrame(const S::Take& N)
{
    const auto C=S::Camera(N);
    std::printf("%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%.5f,%.5f,%.5f,%.5f",
        C.Eye.X,C.Eye.Y,C.Eye.Z,C.Target.X,C.Target.Y,C.Target.Z,C.Fov,C.Cut,
        S::Partner.X,S::Partner.Y,S::Partner.Z,S::Partner.Yaw);
    for (int I=0;I<4;++I)
    {
        const auto A=S::Placement(N,I);
        std::printf(",%d,%.6f,%.6f,%.6f,%.5f,%.5f",int(A.Visible),A.P.X,A.P.Y,A.P.Z,A.Yaw,A.Pitch);
    }
    int I=0;
    for (const auto& L:PosadkaBulletin::Lamps)
        std::printf(",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",L.P.X,L.P.Y,L.P.Z,L.R,L.G,L.B,S::Output(N,I++));
    std::puts("");
}
struct Actor
{
    PosadkaRig::Model Friend;
    PosadkaGait::Library Gait;
    float Sample(const S::Take& N,const fs::path& Out={}) const
    {
        std::array<float,27*12> Bones{};
        const auto C=S::Face(N);
        const float Closed=C.Lids(S::Pose(N,Gait,Friend,Bones.data()));
        assert(!C.Smile && Closed>=0 && Closed<=1.0001f);
        for (float F:Bones) assert(std::isfinite(F));
        if (!Out.empty()) WardSkin(Out/"utug.bin",Friend,Bones,C,Closed,true,false);
        const bool Stamp=N.Now==S::Phase::Inspect && N.T>=.31 && N.T<.88;
        const bool Glass=N.Now==S::Phase::Catch && N.T<.15;
        if (!Stamp && !Glass) return -1;
        const auto Finger=S::Finger(N);
        const auto V=PosadkaFirst::Local(S::Partner,{float(Finger.X),float(Finger.Y),float(Finger.Z)});
        float Best=1.f;
        for (const auto& P:Friend.Parts[PosadkaRig::Body].Rest)
        {
            if (P.P.X<.1f || P.P.Y>.76f || P.P.Y<.59f) continue;
            const auto Q=PosadkaRig::Bone(Bones.data(),P).Point(P.P);
            Best=std::min(Best,(Q+V*(-1.f)).Size2());
        }
        return 1000.f*std::sqrt(Best);
    }
};
}
int main(int argc,char** argv)
{
    using namespace ShiftReview;
    if (argc!=3 && argc!=5) return 2;
    Actor A;
    Load(A.Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(A.Friend,fs::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(A.Friend) && PosadkaOral::Fit(A.Friend,true));
    if (argc==5)
    {
        const auto N=At(std::atoi(argv[4]));
        A.Sample(N,argv[3]);
        PrintFrame(N);
        return 0;
    }
    std::puts("hz,time,phase,cut,selected,tea_x,tea_z,roll_deg,jaw,finger_error_mm");
    std::array<S::Take,Ticks/4> Frames{};
    int Poses=0,Measurements=0;
    float Worst=0;
    for (int Hz:{30,60,120})
    {
        auto N=Start();
        for (int I=0;I<Ticks;I+=120/Hz)
        {
            const auto Glass=S::Placement(N,3),Paper=S::Placement(N,1);
            const auto Error=A.Sample(N);
            if (Error>=0) {++Measurements;Worst=std::max(Worst,Error);}
            const auto C=S::Camera(N);
            assert(Paper.P.Z-7.8*std::sin(Paper.Pitch*.017453292519943)>=105.);
            if (I%4==0)
            {
                auto& F=Frames[I/4];
                if (Hz==30) F=N;
                assert(F.Now==N.Now && F.Clock==N.Clock && F.Caught==N.Caught && F.Choice==N.Choice &&
                    S::Face(F)==S::Face(N) && S::Placement(F,3).P.X==Glass.P.X && S::Camera(F).Cut==C.Cut);
            }
            if (I%12==0)
                std::printf("%d,%.1f,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.3f\n",Hz,I/120.,int(N.Now),
                    C.Cut,N.Selected,Glass.P.X,Glass.P.Z,Paper.Pitch,S::Face(N).Jaw,Error);
            ++Poses;
            N.Advance(1./Hz,Keys(I));
        }
        assert(N.Ready() && N.Choice==1 && N.Clean());
    }
    std::fprintf(stderr,"ShiftCast: %d poses, %d fingertip samples, %.3f mm max to IK target\n",Poses,Measurements,Worst);
    assert(Measurements>120 && Worst<2.f);
}
