// №51. Касание фейдеров, геометрия кадра 2,39:1 и взгляд на сетках P35H.
#include "../Source/Posadka35/PosadkaStudioStage.h"
#include "../Source/Posadka35/PosadkaStudioProps.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaStudio;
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
    double Box(float X,float Y,float Z,float H,float W) const
    {
        double Edge=0.;
        for (float A:{-H,H}) for (float B:{-W,W})
            Edge=std::max(Edge,Project({X+A,Y+B,Z}));
        return Edge;
    }
};

struct Report
{
    unsigned Cuts=0;
    int Poses=0,Talk[2]{},Touch[2]{};
    float Floor=100,Table=100,Gap=0,Speed=0,LensSq=1.e6f,Contact=1,Handle=100;
    double Frame=0.,Insert=0.;
    Vec Last[2][2]{};
    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=288 && Cut<=303);
        Cuts|=1u<<(Cut-288);
        const Lens L(C);
        if (Cut==303 || Cut==288)
            for (float Y:{-48.f,48.f}) for (float Z:{209.f,239.f})
                Insert=std::max(Insert,L.Project({-212,Y,Z}));
        if (V.Passing() && Cut==301)
        {
            const auto P=Place(V,Phones);
            for (float Z:{-5.3f,16.f})
                Insert=std::max(Insert,L.Box(float(P.X),float(P.Y),float(P.Z)+Z,4.5f,10.f));
        }
        if (Cut==296) Insert=std::max(Insert,L.Box(77,0,101.6f,3,6.4f));
        if (Cut==297 || Cut==300)
        {
            assert(L.Across.Y>.999f);
            Insert=std::max(Insert,L.Box(56,54,100.16f,10,15));
        }
        Vec Eyes[2],Look[2];
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(Friend);
            const Vec Origin{M.X,M.Y,M.Z};
            assert(!M.X && M.Y==(Friend ? 50.f:-50.f) && !M.Z && !M.Yaw);
            const auto P=Place(V,Friend ? Right:Left);
            const Vec Fader{float(P.X),float(P.Y),float(P.Z)+2.8f};
            if (Cut==291 || Cut==293 || Cut==295 || (Cut==292 && Friend==V.Friend))
                Insert=std::max(Insert,L.Box(Fader.X,Fader.Y,Fader.Z,1.8f,2.5f));
            const bool CloseFader=Cut==295 || (Cut==292 && Friend==V.Friend);
            if (CloseFader) assert(L.Across.Y>0.f);
            const Vec Sight=(Fader+L.Eye*(-1)).Unit();
            const auto F=Face(V,Friend);
            float B[27*12]{};
            const float Blink=Pose(V,Friend,R.Gait,Rig,B);
            for (float K:B) assert(std::isfinite(K));
            assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f && F.Jaw>=0.f && F.Jaw<=1.f);
            if (F.Jaw>.01f)
            {
                assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
                ++Talk[Friend];
            }
            const auto Head=Get(B,4);
            Eyes[Friend]=Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f).UE(100)+Origin;
            Look[Friend]=Head.Rotate((Get(B,25).Rotate({0,0,1})+Get(B,26).Rotate({0,0,1})).Unit()).UE();
            const bool Both=Cut==288 || Cut==294 || Cut>=301;
            if (Both || (Friend ? Cut==289 || Cut==299:Cut==290 || Cut==298))
                for (auto Q:Rig.Centers) Frame=std::max(Frame,L.Project(Head.Point(Q).UE(100)+Origin));
            for (int I:{0,1})
            {
                const float X=I ? -.1803f:.1803f;
                const auto A=Get(B,2).Point({X,1.383f,-.005f});
                const auto E=Get(B,I ? 10:6).Point({X,1.093f,-.005f});
                const auto H=Get(B,I ? 11:7).Point({X,.838f,-.005f});
                assert(std::abs((E+A*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((H+E*(-1)).Size2()-.255f*.255f)<.0001f);
                auto& Prev=Last[Friend][I];
                if (V.T>1.e-5 && Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+H*(-1)).Size2())*Hz);
                Prev=H;
            }
            float Nearest=100.f;
            for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
            {
                const auto Q=PosadkaRig::Bone(B,K).Point(K.P).UE(100)+Origin;
                Floor=std::min(Floor,Q.Z);
                LensSq=std::min(LensSq,(Q+L.Eye*(-1)).Size2());
                assert(Friend ? Q.Y>0:Q.Y<0);
                if (CloseFader && Q.Z>121.f)
                {
                    // Линия на рукоятку проходит мимо плеча и локтя.
                    // Рядом с самой клавишей касание пальцем обязательно.
                    const auto Ray=Q+L.Eye*(-1);
                    if (Ray.Dot(Sight)>0.f)
                        assert((Ray+Sight*(-Ray.Dot(Sight))).Size2()>25.f);
                }
                if (Q.X<24.f) continue;
                const Vec D=Q+Fader*(-1);
                Nearest=std::min(Nearest,D.Size2());
                Handle=std::min(Handle,std::max({std::abs(D.X)-1.8f,std::abs(D.Y)-2.5f,D.Z}));
                Table=std::min(Table,std::max(34.f-Q.X,Q.Z-101.4f));
            }
            if (V.Fader(Friend)>0.)
            {
                Gap=std::max(Gap,std::sqrt(Nearest));
                ++Touch[Friend];
            }
            ++Poses;
        }
        if (V.Now==Phase::Answer && V.T>.86 && V.T<3.55)
        {
            const auto Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
            Contact=std::min({Contact,Line.Dot(Look[0]),-Line.Dot(Look[1])});
        }
    }
};

unsigned Run(const Cast& R,int Hz,int Deal,int Pick,bool Coin)
{
    Report L;
    Take V;
    V.Deal=Deal;V.Coin=Coin;V.Friend=Coin;
    V.Cut(Phase::Entry);
    bool Missed=false;
    for (int I=0;I<48*Hz;++I)
    {
        L.Visit(V,R,Hz);
        if (V.Ready() && V.T>=4.25) break;
        int Key=0;
        bool Act=false,Swap=false;
        if (V.Now==Phase::Desk && V.T>.25 && !V.Passing())
        {
            if (V.Heard==3) Key=1;
            else if (V.Heard&V.Bit()) Swap=true;
            else Act=true;
        }
        if (V.Now==Phase::Cue && V.T>(Missed ? 1.98:.86)) {Act=true;Missed=true;}
        if (V.Now==Phase::Choose && V.T>.25) Key=Pick;
        V.Advance(1./Hz,Key,Act,Swap);
    }
    assert(V.Ready() && V.Assisted && V.Pick==Pick);
    std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.3f,%.4f,%.5f,%.5f,%d,%d,%d,%d\n",
        Hz,Deal,Pick,int(Coin),L.Poses,std::popcount(L.Cuts),L.Floor,L.Table,std::sqrt(L.LensSq),
        L.Frame,L.Insert,L.Speed,L.Contact,L.Gap,L.Handle,L.Talk[0],L.Talk[1],L.Touch[0],L.Touch[1]);
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && L.Touch[0] && L.Touch[1]);
    assert(L.Floor>-.1f && L.Table>0.f && L.LensSq>100.f);
    assert(L.Frame<1. && L.Insert<1. && L.Speed<4.f && L.Contact>.94f);
    assert(L.Gap<.08f && L.Handle>-.05f);
    return L.Cuts;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,deal,pick,coin,poses,cuts,floor_cm,desk_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,eye_contact,pad_cm,handle_cm,tsarev,utug,left,right");
    for (int Hz:{30,60,120})
    {
        unsigned Cuts=0;
        for (int I:{1,2,3}) Cuts|=Run(R,Hz,I==3 ? 2:I==2 ? 3:1,I,I!=2);
        assert(Cuts==0xffff);
    }
}
