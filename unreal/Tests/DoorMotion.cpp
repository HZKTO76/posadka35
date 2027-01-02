// From unreal/: c++ -std=c++20 -O2 Tests/DoorMotion.cpp -o Saved/DoorMotion
// Saved/DoorMotion Content/PosadkaData Saved/UtugData
#include "../Source/Posadka35/PosadkaDoorway.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaDoorwayPose.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
namespace D=PosadkaDoorway;
namespace R=PosadkaRig;
using R::Vec;
using PosadkaReunion::Gesture::Get;
using Matrices=std::array<float,27*12>;
template<class T> void Read(T& Dest,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    if (!In || !Dest.Load(Bytes.data(),Bytes.size())) throw std::runtime_error("Missing or invalid runtime input");
}

float Length(Vec V) {return std::sqrt(V.Size2());}

void Controls(int Hz)
{
    const double Dt=1./Hz;
    D::Action A;
    // A single press while decelerating. No boarding until both actors stop.
    assert(!A.Step(Dt,true,false,true,false));
    for (int Frame=1;Frame<=Hz/3;++Frame)
        assert(!A.Step(Dt,false,false,true,Frame==Hz/3));
    assert(A.Now==D::Phase::Approach && A.Time==0.);
    for (int Frame=1;Frame<=Hz;++Frame)
        assert(A.Step(Dt,false,false,true,true)==(Frame==3*Hz/5));
    assert(A.Now==D::Phase::Idle);
    // Time out, lose the path, start moving again, second press, scene
    // takes over, lag spike, invalid time. All require a fresh input.
    for (int Stop=0;Stop<7;++Stop)
    {
        A={};
        assert(!A.Step(Dt,true,false,true,Stop!=0));
        if (!Stop)
        {
            for (int I=0;I<Hz;++I) assert(!A.Step(Dt,false,false,true,false));
        }
        else
        {
            for (int I=0;I<Hz/2;++I) assert(!A.Step(Dt,false,false,true,true));
            const double Gap=Stop==5 ? .4:Stop==6 ? std::numeric_limits<double>::quiet_NaN():Dt;
            assert(!A.Step(Gap,Stop==3,Stop==4,Stop!=1,Stop!=2));
        }
        assert(A.Now==D::Phase::Idle);
        for (int I=0;I<Hz;++I) assert(!A.Step(Dt,false,false,true,true));
    }
    A.Leave();
    for (int I=0;I<Hz/2;++I)
    {
        assert(A.Now==D::Phase::Outside);
        assert(std::abs(A.Progress()-(1.-2.*I/Hz))<.00001);
        assert(!A.Step(Dt,false,false,true,true));
    }
    assert(A.Now==D::Phase::Idle);
    A.Leave();
    for (int I=0;I<Hz/6;++I) assert(!A.Step(Dt,false,false,true,true));
    const float Before=A.Progress();
    assert(!A.Step(Dt,true,false,true,true));
    assert(A.Now==D::Phase::Approach && std::abs(Before-A.Progress())<1.e-5f);
    assert(D::MayLeave(true,false,.99,-.149));
    assert(!D::MayLeave(false,false,0,0));
    assert(!D::MayLeave(true,true,0,0));
    assert(!D::MayLeave(true,false,1.,0));
    assert(!D::MayLeave(true,false,0,-.15));
}

void Angles(const PosadkaGait::Library& G)
{
    for (int Model=0;Model<PosadkaLineup::Count;++Model)
    {
        const auto Shape=PosadkaLineup::Layout(Model);
        const double X=Shape.Driver.X+38.,Y=Shape.Parked.Y+66.;
        const auto A=D::Locate(Model,X,Y),B=D::Locate(Model,X,-Y);
        assert(A.Panel && B.Panel && A.X==B.X && A.Y==-B.Y && A.Z==B.Z);
        assert(!D::Locate(Model,X,0).Panel && !D::Locate(Model,Shape.Parked.X+50.,Y).Panel);
    }
    assert(D::Locate(PosadkaLineup::Torp,-91.,148.5).X==-86.2);
    for (int I=-180;I<=180;I+=5)
        for (float Distance:{.35f,.48f,.66f,.84f,1.1f})
        {
            D::Pose P;
            const float A=I*.01745329252f;
            P.Track(1.f,{Distance*std::sin(A),.795f,Distance*std::cos(A)},true,1.f/60);
            const auto Chosen=P.Side;
            auto Layer=PosadkaDuoPose::State{}.Frame(.55f,false,false);
            P.Look(Layer);
            Matrices B{};
            G.Sample(.55f,0,0,0,0,0,2,B.data(),&Layer.Posture);
            const auto Before=B;
            P.Hand(B.data());
            for (float V:B) assert(std::isfinite(V));
            if (Distance>=1.f || std::abs(I)==180) assert(B==Before);
            if (I==0 && Distance==.66f) assert(B!=Before);
            P.Track(1.f,{-Chosen*.05f,.795f,.52f},true,1.f/60);
            assert(P.Side==Chosen);
            for (int K=0;K<12;++K) P.Track(0.f,{},false,1.f/60);
            assert(!P.Gain && !P.Side && !P.Bend());
        }
}

void Test(const PosadkaGait::Library& G,const R::Model& Actor,bool Utug,int Hz,float Side,bool Exit)
{
    D::Action A;
    D::Pose Door;
    const float Dt=1.f/Hz;
    if (Exit) A.Leave();
    else assert(!A.Step(Dt,true,false,true,true));
    const int Arm=Side>0 ? 5:9;
    const int Count=Exit ? Hz/2:3*Hz/5;
    float Speed=0,Error=0,Tip=0,MaxY=0,Gap=1000.f;
    Vec Last{};
    for (int I=0;I<=Count;++I)
    {
        const float Time=(Exit ? 1.f:.4f)+I*Dt;
        const float Progress=I==Count ? (Exit ? 0.f:1.f):A.Progress();
        const auto M=D::Locate(PosadkaLineup::Torp,8.,Side*148.5);
        Door.Track(Progress,{float(Side*148.5-M.Y)*.01f,float(M.Z)*.01f,float(M.X-8.)*.01f},M.Panel,Dt,{Side,0,0});
        auto Layer=PosadkaDuoPose::State{}.Frame(Time,Utug,false);
        Matrices Neutral{},B{};
        G.Sample(Time,0,0,0,0,0,2,Neutral.data(),&Layer.Posture);
        Door.Look(Layer);
        G.Sample(Time,0,0,0,0,0,2,B.data(),&Layer.Posture);
        PosadkaFooting::Align(Actor,Neutral.data(),0,0,0);
        PosadkaFooting::Align(Actor,B.data(),0,0,0);
        Door.Hand(B.data());
        Layer.Gaze(Actor,B.data(),2.f);
        for (float Q:B) assert(std::isfinite(Q));
        // The walking feet must not be moved by a shoulder animation.
        for (int K=13*12;K<21*12;++K) assert(B[K]==Neutral[K]);
        const auto Point=[&](int J,float Height)
        {
            return Get(B.data(),J).Point({Side*.1803f,Height,-.005f});
        };
        const Vec Shoulder=Point(Arm,1.383f),Elbow=Point(Arm+1,1.093f),Wrist=Point(Arm+2,.838f);
        Error=std::max({Error,std::abs(Length(Shoulder+Elbow*(-1))-.29f),
                        std::abs(Length(Elbow+Wrist*(-1))-.255f)});
        if (I) Speed=std::max(Speed,Hz*Length(Wrist+Last*(-1)));
        Last=Wrist;
        // Check the skinned hand against a reference plane on both sides.
        const auto& Body=Actor.Parts[R::Body];
        R::Skin(Body,B.data(),0,[&](size_t J,Vec P,Vec N,Vec)
        {
            const auto Joint=Body.Rest[J].Joint[0];
            if (Joint!=Arm+2 && Joint!=Arm+3 && Joint!=(Side>0 ? 21:22) && Joint!=(Side>0 ? 23:24)) return;
            assert(P.Valid(300) && std::abs(N.Size2()-1)<.001f);
            MaxY=std::max(MaxY,-Side*P.Y);
            if (Progress==1.f)
            {
                Tip=std::max(Tip,-Side*P.Y);
                if (std::abs(P.X+8.12f)<5.f && P.Z>78.37f && P.Z<80.85f)
                    Gap=std::min(Gap,66.34f+Side*P.Y);
            }
        });
        if (I<Count) assert(A.Step(Dt,false,false,true,true)==(!Exit && I+1==Count));
    }
    std::printf("%d,%s,%s,%s,%d,%.6f,%.4f,%.4f,%.4f,%.4f\n",Hz,Utug?"utug":"tsarev",
        Side>0?"left":"right",Exit?"leave":"board",Count+1,Error*1000,Speed,Tip,MaxY,Gap);
    std::fflush(stdout);
    assert(Error<.0001f && Speed<3.f && Gap>=0.f && Gap<.5f && MaxY<=66.34f);
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaGait::Library G;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Angles(G);
    std::puts("hz,actor,hand,phase,poses,max_length_error_mm,peak_wrist_m_s,final_reach_cm,max_reach_cm,pull_plane_gap_cm");
    for (bool U:{false,true})
    {
        R::Model Actor;
        Read(Actor,std::filesystem::path(argv[U?2:1])/(U?"runtime/utug.rig":"runtime/hero.rig"));
        assert(PosadkaUtug::IsWitness(Actor)==U);
        for (int Hz:{30,60,120})
        {
            Controls(Hz);
            for (float Side:{-1.f,1.f}) for (bool Exit:{false,true}) Test(G,Actor,U,Hz,Side,Exit);
        }
    }
}
