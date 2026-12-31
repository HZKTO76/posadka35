// №56. P35H обоих героев, опора на обе ручки и кадр 2,39:1.
#include "../Source/Posadka35/PosadkaBraceStage.h"
#include "BraceReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaBrace;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Cast
{
    PosadkaRig::Model Rig[2];
    PosadkaGait::Library Gait;
    Cast(std::filesystem::path Data,std::filesystem::path Pilot)
    {
        const auto Load=[](auto& Asset,const std::filesystem::path& File)
        {
            std::ifstream In(File,std::ios::binary);
            std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
            assert(In && Asset.Load(Bytes.data(),Bytes.size()));
        };
        Load(Rig[0],Data/"runtime/hero.rig");
        Load(Rig[1],Pilot/"runtime/utug.rig");
        Load(Gait,Data/"runtime/hero.gait");
    }
};

struct Lens
{
    Vec Eye,Axis,Across,Up;
    double Scale;
    explicit Lens(const Shot& C)
    {
        Eye={float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
        const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
        Axis=(Aim+Eye*(-1)).Unit();
        Across=Vec{-Axis.Y,Axis.X,0}.Unit();
        Up=PosadkaReunion::Gesture::Cross(Across,Axis);
        Scale=std::tan(C.Fov*.00872664626);
    }
    double Project(Vec P) const
    {
        const Vec R=P+Eye*(-1);
        const double Depth=R.Dot(Axis);
        assert(Depth>10.);
        return std::max(std::abs(double(R.Dot(Across))),2.39*std::abs(R.Dot(Up)))/(Depth*Scale);
    }
};

struct Report
{
    unsigned Cuts=0;
    int Poses=0,Talk[2]{},Touches=0;
    float Floor=100,Speed=0,LensSq=1.e6f,Gap=0.f,Bar=100,Curtain=100;
    double Frame=0.,Insert=0.,Crown=0.;
    double Previous[2]{115.,115.};
    Vec Last[2][2]{};
    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=340 && Cut<=351);
        Cuts|=1u<<(Cut-340);
        const Lens L(C);
        const float Height=float(V.Height());
        const bool Touch=Pressure(V)>.999999f;
        if (Crossing(V))
        {
            const bool Elder=V.Senior();
            assert(Cut==(Elder ? 347:346));
            assert(std::abs(C.Eye.Y-(Elder ? 24.:-18.))<5.);
            auto& X=Previous[Elder];
            assert(C.Eye.X<=X+.0001 && X-C.Eye.X<=135./Hz);
            if (C.Eye.X<55 && C.Eye.X>16) assert(C.Eye.Z+14.<Height);
            X=C.Eye.X;
        }
        if (Cut==343 && Touch)
            for (float X:{26.f,30.f}) for (float Y:{62.f,80.f})
                Insert=std::max(Insert,L.Project({X,Y,Height-1}));
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(V,Friend);
            const Vec Actor{M.X,M.Y,M.Z};
            const auto F=Face(V,Friend);
            float B[27*12]{};
            const float Blink=Pose(V,Friend,R.Gait,Rig,B);
            for (float A:B) assert(std::isfinite(A));
            assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f && F.Jaw>=0.f && F.Jaw<=1.f);
            if (F.Jaw>.01f)
            {
                assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
                ++Talk[Friend];
            }
            if (V.Ready()) assert(!F.Smile && !F.Tension && !F.Jaw);
            const auto Head=Get(B,4);
            const bool Both=Cut==340 || Cut==350;
            if (Both || Cut==(Friend ? 342:341) || Cut==(Friend ? 347:346) || (Friend && Cut==351 && V.T<2.8))
            {
                for (auto Q:Rig.Centers) Frame=std::max(Frame,L.Project(Head.Point(Q).UE(100)+Actor));
                for (const auto& H:Rig.Parts[PosadkaRig::Hair].Rest)
                {
                    const auto Rho=Head.Point(H.P).UE(100)+Actor+L.Eye*(-1);
                    Crown=std::max(Crown,-2.39*Rho.Dot(L.Up)/(Rho.Dot(L.Axis)*L.Scale));
                }
            }
            for (int I:{0,1})
            {
                const float X=I ? -.1803f:.1803f;
                const auto A=Get(B,2).Point({X,1.383f,-.005f});
                const auto E=Get(B,I ? 10:6).Point({X,1.093f,-.005f});
                const auto H=Get(B,I ? 11:7).Point({X,.838f,-.005f});
                assert(std::abs((E+A*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((H+E*(-1)).Size2()-.255f*.255f)<.0001f);
                auto& Prev=Last[Friend][I];
                if (Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+H*(-1)).Size2())*Hz);
                Prev=H;
            }
            ++Poses;
            float Nearest[2]{100.f,100.f};
            const auto& Vertices=Rig.Parts[PosadkaRig::Body].Rest;
            for (const auto& Vertex:Vertices)
            {
                const auto Q=PosadkaRig::Bone(B,Vertex).Point(Vertex.P).UE(100)+Actor;
                Floor=std::min(Floor,Q.Z);
                LensSq=std::min(LensSq,(Q+L.Eye*(-1)).Size2());
                Curtain=std::min(Curtain,std::max(33.f-Q.X,Height-Q.Z));
                if (!Friend || Q.X<16) continue;
                const int I=int(Q.Y>91);
                if (std::abs(Q.Y-(I ? 111:71))>9.5f) continue;
                const float GapToRail=std::hypot(Q.X-28,Q.Z-Height+1)-1.45f;
                Nearest[I]=std::min(Nearest[I],GapToRail);
                Bar=std::min(Bar,GapToRail);
            }
            if (Friend && Touch)
            {
                Touches+=2;
                Gap=std::max({Gap,std::abs(Nearest[0]),std::abs(Nearest[1])});
            }
        }
    }
};

unsigned Run(const Cast& R,int Hz,int Plan)
{
    Report L;
    auto N=BraceReview::Start(Plan);
    const auto& V=N.Brace;
    for (int I=0;I<BraceReview::Length*120;I+=120/Hz)
    {
        L.Visit(V,R,Hz);
        BraceReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==BraceReview::Choice(Plan));
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.4f,%.4f,%.3f,%d,%d,%d,%.5f,%.4f,%.4f,%.4f\n",Hz,Plan,L.Poses,
        std::popcount(L.Cuts),L.Floor,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Speed,L.Talk[0],L.Talk[1],
        L.Touches,L.Gap,L.Crown,L.Bar,L.Curtain);
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && L.Touches);
    assert(L.Previous[0]<-109. && L.Previous[1]<-109.);
    assert(L.Crown<.9 && L.Floor>-.1f && L.LensSq>100.f && L.Frame<1. && L.Insert<1.);
    assert(L.Speed<2.5f && L.Gap<.001f && L.Bar>-.001f && L.Curtain>0.f);
    return L.Cuts;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,tsarev,utug,touch_frames,contact_cm,crown_frame,bar_cm,curtain_cm");
    for (int Hz:{30,60,120})
    {
        unsigned Cuts=0;
        for (int I:{1,2,3,4}) Cuts|=Run(R,Hz,I);
        assert(Cuts==0xfff);
    }
}
