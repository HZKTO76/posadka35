// №52. Касание сабвуфера, ящика и кнопки, геометрия кадра 2,39:1 и взгляд на сетках P35H.
#include "../Source/Posadka35/PosadkaAdvanceStage.h"
#include "AdvanceReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaAdvance;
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
    int Poses=0,SeenSlip=0,Talk[2]{},Touch[3]{};
    float Floor=100,Table=100,Speed=0,LensSq=1.e6f,Contact=1,Edge=1.e6f,Receipt=1.e6f,Detail=100;
    float Gap[3]{},Depth[3]{100,100,100};
    double Frame=0.,Insert=0.,Onset=0.;
    Vec Last[2][2]{};
    double LastSlipCamera=0.;
    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=304 && Cut<=317);
        Cuts|=1u<<(Cut-304);
        if (Cut==315)
        {
            assert(C.Eye.X>=LastSlipCamera && (!LastSlipCamera || (C.Eye.X-LastSlipCamera)*Hz<5.));
            LastSlipCamera=C.Eye.X;
        }
        const Lens L(C);
        const auto SlipAt=Place(V,Slip);
        const Vec ReceiptRay=(Vec{float(SlipAt.X),float(SlipAt.Y),92.1f}+L.Eye*(-1)).Unit();
        if (Cut==307 || Cut==308) Insert=std::max(Insert,L.Box(56,-32,105.5f,1,3));
        if (Cut==307 || Cut==309) Insert=std::max(Insert,L.Box(53,32,99,1,3));
        if (Cut>=311 && Cut<=313) Insert=std::max(Insert,L.Box(49,0,101.5f,2,2));
        if (Cut==316)
        {
            // И вещь, и освободившееся место должны читаться при любом исходе.
            for (float Y:{-32.f,32.f})
            {
                Insert=std::max(Insert,L.Box(83,Y,100,28,20));
                Insert=std::max(Insert,L.Box(45,Y,92.1f,6.5f,11));
            }
        }
        if (Cut==313) Insert=std::max(Insert,L.Box(72,0,99.07f,2,6));
        // Бланк въезжает сбоку. Отслеживаем всю площадь после остановки.
        if (Cut==315 && std::abs(SlipAt.Y)<32.001)
        {
            ++SeenSlip;
            const auto P=SlipAt;
            Insert=std::max(Insert,L.Box(float(P.X),float(P.Y),92.1f,6.5f,11));
        }
        const Vec Pads[]={{56,-32,105.5f},{53,32,99},{49,0,101.5f}};
        Vec Eyes[2],Look[2];
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(Friend);
            const Vec Origin{M.X,M.Y,M.Z};
            assert(!M.X && M.Y==(Friend ? 50.f:-50.f) && !M.Z && !M.Yaw);
            const int Ipad=V.Now==Phase::Trial ? 2:int(Friend);
            const auto Pad=Pads[Ipad];
            const bool Down=Press(V,Friend)>.99999f;
            // Первый кадр с неподвижной подушечкой пальца у поверхности.
            if (Down && (Ipad==2 ? V.T<.62:V.T<.68)) Onset=std::max(Onset,L.Project(Pad));
            const Vec Sight=(Pad+L.Eye*(-1)).Unit();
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
            const bool Both=Cut==304 || Cut==314 || Cut==317;
            if (Both || Cut==(Friend ? 305:306))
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
                if (Cut==315)
                {
                    const auto Ray=Q+L.Eye*(-1);
                    const auto D=Ray.Dot(ReceiptRay);
                    if (D>0.f) Receipt=std::min(Receipt,(Ray+ReceiptRay*(-D)).Size2());
                }
                if (Q.X<24.f) continue;
                if (Down && Q.Z>121.f)
                {
                    const auto Ray=Q+L.Eye*(-1);
                    if (Ray.Dot(Sight)>0.f) Edge=std::min(Edge,(Ray+Sight*(-Ray.Dot(Sight))).Size2());
                }
                Nearest=std::min(Nearest,(Q+Pad*(-1)).Size2());
                Table=std::min(Table,std::max(36.f-Q.X,Q.Z-92.f));
                const auto Block=[&](int I,float X,float W,float H)
                {
                    const auto D=Q+Pads[I]*(-1);
                    Depth[I]=std::min(Depth[I],std::max({X-Q.X,std::abs(D.Y)-W,D.Z-H}));
                };
                // Консервативные объёмы передних кромок и выступающих деталей.
                Block(0,54.f,21.f,0.f);
                Block(1,51.62f,8.71f,0.f);
                const auto D=Q+Pads[2]*(-1);
                const auto Sub=Q+Vec{-75.9f,32.f,-107.85f};
                Detail=std::min({Detail,
                    std::max(std::sqrt(Sub.X*Sub.X+Sub.Y*Sub.Y)-17.59f,Sub.Z),
                    std::max({40.f-Q.X,std::abs(Q.Y)-8.7f,Q.Z-99.f}),
                    std::max({55.1f-Q.X,std::abs(Q.Y-32.f)-21.f,Q.Z-99.f})});
                Depth[2]=std::min(Depth[2],std::max(std::sqrt(D.X*D.X+D.Y*D.Y)-3.17f,D.Z));
            }
            if (Down)
            {
                Gap[Ipad]=std::max(Gap[Ipad],std::sqrt(Nearest));
                ++Touch[Ipad];
            }
            ++Poses;
        }
        if ((V.Now==Phase::Answer || V.Now==Phase::Entry || V.Now==Phase::Live) && V.T>2.22 && V.T<3.35)
        {
            const auto Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
            Contact=std::min({Contact,Line.Dot(Look[0]),-Line.Dot(Look[1])});
        }
    }
};

unsigned Run(const Cast& R,int Hz,int Plan)
{
    Report L;
    auto N=AdvanceReview::Start(Plan);
    for (int I=0;I<AdvanceReview::Length*120;I+=120/Hz)
    {
        L.Visit(N.Fund,R,Hz);
        AdvanceReview::Next(N,Plan,I,Hz);
    }
    assert(N.Fund.Ready());
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.3f,%.4f,%.3f,%d,%d",Hz,Plan,L.Poses,
        std::popcount(L.Cuts),L.Floor,L.Table,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Speed,
        L.Contact,std::sqrt(L.Edge),L.Talk[0],L.Talk[1]);
    for (int I=0;I<3;++I) std::printf(",%d,%.5f,%.5f",L.Touch[I],L.Gap[I],L.Depth[I]);
    if (Plan!=3) std::printf(",%.3f",std::sqrt(L.Receipt));
    else std::printf(",");
    std::printf(",%.3f,%.4f,%d\n",L.Detail,L.Onset,L.SeenSlip);
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && L.Touch[0] && L.Touch[1] && bool(L.Touch[2])==(Plan==3));
    assert(L.Floor>-.1f && L.Table>0.f && L.Detail>0.f);
    assert(L.LensSq>100.f && L.Edge>25.f && L.Receipt>4.f);
    assert(L.Insert<1. && (Plan==3 ? !L.SeenSlip:L.SeenSlip>=Hz));
    assert(L.Frame<1. && L.Onset>0. && L.Onset<1. && L.Speed<4.f && L.Contact>.94f);
    for (int I=0;I<3;++I) assert(L.Gap[I]<.01f && L.Depth[I]>-.01f);
    return L.Cuts;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,bench_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,eye_contact,sight_cm,tsarev,utug,sub_frames,sub_gap_cm,sub_depth_cm,kit_frames,kit_gap_cm,kit_depth_cm,key_frames,key_gap_cm,key_depth_cm,receipt_ray_cm,detail_cm,contact_frame,slip_frames");
    for (int Hz:{30,60,120})
    {
        unsigned Cuts=0;
        for (int I:{1,2,3}) Cuts|=Run(R,Hz,I);
        assert(Cuts==0x3fff);
    }
}
