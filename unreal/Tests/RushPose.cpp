// №93. RushPose <PosadkaData> <UtugBake> > rush-pose.csv.
#include "PosadkaRushPose.h"
#include "PosadkaCrossCordon.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaRush;
namespace fs=std::filesystem;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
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

double Distance(Point A,Point B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
}
struct Space
{
    PosadkaFirst::Mark M;
    double C,S;
    explicit Space(PosadkaFirst::Mark At):M(At),C(std::cos(At.Yaw*Pi/180.)),S(std::sin(At.Yaw*Pi/180.)){}
    Point World(Vec P) const
    {
        return {M.X+100.*(C*P.Z+S*P.X),M.Y+100.*(S*P.Z-C*P.X),M.Z+100.*P.Y};
    }
};
struct Report
{
    Point Previous[2][9]{};
    Span Arms,Legs,Blink,Join,Speed,Head[2],Contact,Air,Between,Curb,Disc,Knee[2],Shoulder[2],Slide,Still;
    double Inside=0.;
    int Tick=0;
    void Inspect(const Take& V,bool U,int Hz,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig)
    {
        const double T=V.WaveTime(),Hit=T-(U ? X::SecondHit:X::FirstHit);
        const auto F=X::Face(V,U);
        const Space M(X::Where(V,U));
        float B[27*12]{};
        const auto Closed=X::Pose(V,U,Gait,Rig,B);
        for (float A:B) assert(std::isfinite(A));
        Blink.Add(F.Lids(Closed));
        if (Hit>=1.55) assert(Closed==1.f);
        if (std::abs(Hit)<.00001) assert(std::abs(M.M.X-(U ? 698.:622.))<.01);
        if (T<=1.16)
        {
            float Old[27*12]{};
            auto A=V;
            if (!Tick) {A.Now=Phase::Answer;A.T=6.;}
            const auto Blink0=Tick ? PosadkaStairs::Pose(A,U,Gait,Rig,Old):PosadkaCross::Pose(A,U,Gait,Rig,Old);
            assert(Blink0==Closed && (Tick ? PosadkaStairs::Face(A,U):PosadkaCross::Face(A,U))==F);
            const Space Start(Tick ? PosadkaStairs::Where(A,U):PosadkaCross::Where(A,U));
            for (int I=0;I<27*12;++I) assert(B[I]==Old[I]);
            Join.Add(Distance(M.World({}),Start.World({})));
        }
        const X::Movement::Run R(V,U);
        const double Beat=R.Step-std::floor(R.Step);
        const auto Track=[&](int K,Vec P)
        {
            const auto Q=M.World(P);
            auto& Last=Previous[U][K];
            if (Tick) Speed.Add(Distance(Q,Last)*Hz);
            if (Hit>1.6) Still.Add(Distance(Q,Last));
            // Сдвиг по горизонтали во время опоры, исключая переходные кадры.
            if (K>=7 && int(R.Step)%2==K-7 && R.Step>=1. && Beat>.12 && Beat<.72 && Hit<0.)
            {
                const double DX=std::hypot(Q.X-Last.X,Q.Y-Last.Y);
                Slide.Add(DX*Hz);
            }
            Last=Q;
            return Q;
        };
        const auto Skull=Track(0,Get(B,4).Point({0,1.65f,.01f}));
        if (Hit>=1.55) Head[U].Add(Skull.Z);
        for (int K:{5,9})
        {
            const float S=K==5 ? 1.f:-1.f;
            const auto A=Get(B,K).Point({S*.1803f,1.383f,-.005f});
            const auto E=Get(B,K+1).Point({S*.1803f,1.093f,-.005f});
            const auto W=Get(B,K+2).Point({S*.1803f,.838f,-.005f});
            const auto H=Get(B,K+8).Point({S*.095f,.94f,0});
            const auto L=Get(B,K+9).Point({S*.095f,.5f,0});
            const auto Foot=Get(B,K+10).Point({S*.095f,.08f,0});
            Arms.Add(std::sqrt((E+A*(-1)).Size2())-.29);
            Arms.Add(std::sqrt((W+E*(-1)).Size2())-.255);
            Legs.Add(std::sqrt((L+H*(-1)).Size2())-.44);
            Legs.Add(std::sqrt((Foot+L*(-1)).Size2())-.42);
            const int J=K==5 ? 1:4;
            Track(J,E);Track(J+1,W);Track(J+2,L);Track(K==5 ? 7:8,Foot);
        }
        auto Drop=V;
        Drop.T=T;Drop.Now=Phase::Stairs;
        const auto Disk=PosadkaStairs::DiskPlace(Drop);
        Span Ground,Edge,Cap,Arm;
        for (const auto& J:Rig.Parts[PosadkaRig::Body].Rest)
        {
            const auto P=M.World(PosadkaRig::Bone(B,J).Point(J.P));
            Ground.Add(P.Z);
            Edge.Add(P.Y);
            if (T>=1.16 && P.Z<=3.) Disc.Add(std::max(std::abs(P.X-Disk.X)-5.2,std::abs(P.Y-Disk.Y)-3.5));
            if (J.Joint[0]==14 || J.Joint[0]==18) Cap.Add(P.Z);
            if (J.Joint[0]==5 || J.Joint[0]==9) Arm.Add(P.Z);
        }
        if (Hit>.2 && Tick%(Hz/10)==0)
            for (int Part:{PosadkaRig::Hair,PosadkaRig::Face}) for (const auto& J:Rig.Parts[Part].Rest)
            {
                const auto P=M.World(PosadkaRig::Bone(B,J).Point(J.P));
                Ground.Add(P.Z);Edge.Add(P.Y);
            }
        if (!U) Inside=Edge.Lo;
        else Between.Add(Inside-Edge.Hi);
        // Край тротуара на −148 см, кромка перил на +184 см.
        Curb.Add(std::min(148.+Edge.Lo,184.-Edge.Hi));
        if (R.Step>0. && Hit<=.23 && Beat>.721) Air.Add(Ground.Lo);
        else Contact.Add(Ground.Lo);
        if (Hit>.68 && Hit<.99) Knee[U].Add(Cap.Lo);
        if (Hit>1.6) Shoulder[U].Add(Arm.Lo);
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    for (const auto& P:PosadkaCross::Cordon::Fence().Vertices) assert(P.Position[1]<-197.f);
    std::puts("hz,rhythm,poses,join_cm,peak_cm_s,contact_lo_cm,contact_hi_cm,flight_cm,between_cm,curb_cm,disk_cm,head0_cm,head1_cm,knee0_cm,knee1_cm,arm0_cm,arm1_cm,ankle_cm_s,rest_cm");
    for (int Hz:{30,60,120}) for (bool Rhythm:{false,true})
    {
        Take V;
        V.Pick=1;V.WaveEnding=4;V.Now=Phase::Answer;
        V.Pass=true;V.T=6.-1./Hz;
        V.Clock=42.+Hz*.39;
        assert(V.Advance(1./Hz,0,false,false) && V.Now==Phase::Wave);
        Report R;
        for (;R.Tick<=12*Hz;++R.Tick)
        {
            R.Inspect(V,false,Hz,Gait,Rig[0]);
            R.Inspect(V,true,Hz,Gait,Rig[1]);
            if (R.Tick!=12*Hz) V.Advance(1./Hz,0,Rhythm && R.Tick==int(1.92*Hz),false);
        }
        assert(V.Now==Phase::LastFrame && V.Rhythm==Rhythm);
        std::printf("%d,%d,%d,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.5f\n",
            Hz,int(Rhythm),2*R.Tick,R.Join.Hi,R.Speed.Hi,R.Contact.Lo,R.Contact.Hi,R.Air.Hi,
            R.Between.Lo,R.Curb.Lo,R.Disc.Lo,R.Head[0].Hi,R.Head[1].Hi,R.Knee[0].Lo,R.Knee[1].Lo,
            R.Shoulder[0].Hi,R.Shoulder[1].Hi,R.Slide.Hi,R.Still.Hi);
        std::fflush(stdout);
        assert(R.Arms.Within(-.00001,.00001) && R.Legs.Within(-.00001,.00001));
        assert(R.Join.Within(0.,.0001) && R.Blink.Within(0.,1.));
        assert(R.Speed.Within(0.,820.));
        assert(R.Contact.Within(-.015,.025) && R.Air.Within(-.015,4.5));
        assert(R.Between.Lo>1. && R.Curb.Lo>3. && R.Disc.Lo>15.);
        assert(R.Slide.Within(0.,.01) && R.Still.Within(0.,.0001));
        for (bool U:{false,true})
        {
            assert(R.Head[U].Within(24.,46.));
            assert(R.Knee[U].Lo<1.6 && R.Shoulder[U].Hi<1.7);
        }
    }
}
