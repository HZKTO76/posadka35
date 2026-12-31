// №59. Кадр 2,39:1 и контакт пальцев с общаком, ключом клуба и калькулятором.
#include "../Source/Posadka35/PosadkaFundStage.h"
#include "FundReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaFund;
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
    int Poses=0,Talk[2]{},Touches[3]{},SlideFrames=0;
    float Floor=100,Table=100,Speed=0,CameraSq=1.e6f,Contact=1,Gap[3]{},Depth[3]{100,100,100};
    float Jam=100,Smile=0,Lid=100;
    double Frame=0.,Insert=0.,SpeedOfLens=0.;
    Vec Last[2][2]{};
    Vec Eye{};
    int Previous=0;

    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=361 && Cut<=371 && C.Eye.X>0.);
        Cuts|=1u<<(Cut-361);
        const Lens L(C);
        if (Previous==Cut) SpeedOfLens=std::max(SpeedOfLens,double(std::sqrt((Eye+L.Eye*(-1)).Size2())*Hz));
        Eye=L.Eye;Previous=Cut;
        const auto Marker=Pad(V,true);
        const auto Box=[&](float X,float Y,float Z,float H,float W)
        {
            Insert=std::max(Insert,L.Box(X,Y,Z,H,W));
        };
        if (Cut==364 || Cut==367)
        {
            Box(60.f,-32.f,106.f,6.f,19.f);
            Box(63.f,32.f,94.f,10.f,15.f);
        }
        if (Cut==365) Box(56,-32,106,2,7);
        if (Cut==366 || Cut==369 || Cut==370) Box(Marker.X+2.45f,Marker.Y+2.45f,94,5.22f,4.85f);
        if (Cut==369 || Cut==370) Box(63,Marker.Y+6,92.72f,3,3);
        if (Cut==368) Box(49,0,96.5f,2,2);
        if (Cut==364 || Cut==367 || Cut==368 || Cut==370) Box(72,0,96.5f,3,8);
        Vec Eyes[2],Look[2];
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(Friend);
            const Vec Origin{M.X,M.Y,M.Z};
            assert(!M.X && M.Y==(Friend ? 50.f:-50.f) && !M.Z && !M.Yaw);
            const auto A=Pad(V,Friend);
            const int Item=Friend ? 1:V.Now==Phase::Answer ? 2:0;
            const bool Down=Press(V,Friend)>.99999f;
            if (Down && Cut!=362 && Cut!=363) Insert=std::max(Insert,L.Project(A));
            const auto F=Face(V,Friend);
            float B[27*12]{};
            const float Blink=Pose(V,Friend,R.Gait,Rig,B);
            for (float K:B) assert(std::isfinite(K));
            assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f && F.Jaw>=0.f && F.Jaw<=1.f);
            if (F.Jaw>.01f)
            {
                assert(Speaking(V,Friend));
                ++Talk[Friend];
            }
            if (V.Ready()) assert(F.Smile==0.f && F.Jaw==0.f && F.Brow==0.f);
            Smile=std::max(Smile,F.Smile);
            const auto Head=Get(B,4);
            Eyes[Friend]=Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f).UE(100)+Origin;
            Look[Friend]=Head.Rotate((Get(B,25).Rotate({0,0,1})+Get(B,26).Rotate({0,0,1})).Unit()).UE();
            if (Cut==361 || Cut==371 || Cut==(Friend ? 363:362))
            {
                for (auto Q:Rig.Centers) Frame=std::max(Frame,L.Project(Head.Point(Q).UE(100)+Origin));
                // Крышка кассы остаётся открытой на переднем плане. Для каждого
                // луча к лицу проверяем запас до её верхней и боковых кромок.
                for (const auto& K:Rig.Parts[PosadkaRig::Face].Rest)
                {
                    const auto Q=PosadkaRig::Bone(B,K).Point(K.P).UE(100)+Origin;
                    assert(Q.X<94.6f);
                    const auto At=[&](float X)
                    {
                        return Q+(L.Eye+Q*(-1))*((X-Q.X)/(L.Eye.X-Q.X));
                    };
                    const auto Front=At(94.6f),Back=At(std::min(97.65f,L.Eye.X));
                    Lid=std::min(Lid,std::max({std::min(Front.Z,Back.Z)-145.24f,
                        std::min(Front.Y,Back.Y)+11.f,-53.f-std::max(Front.Y,Back.Y)}));
                }
            }
            for (int I:{0,1})
            {
                const float X=I ? -.1803f:.1803f;
                const auto Shoulder=Get(B,2).Point({X,1.383f,-.005f});
                const auto E=Get(B,I ? 10:6).Point({X,1.093f,-.005f});
                const auto H=Get(B,I ? 11:7).Point({X,.838f,-.005f});
                assert(std::abs((E+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((H+E*(-1)).Size2()-.255f*.255f)<.0001f);
                auto& Prev=Last[Friend][I];
                if (Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+H*(-1)).Size2())*Hz);
                Prev=H;
            }
            float Nearest=100.f;
            for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
            {
                const auto Q=PosadkaRig::Bone(B,K).Point(K.P).UE(100)+Origin;
                Floor=std::min(Floor,Q.Z);
                CameraSq=std::min(CameraSq,(Q+L.Eye*(-1)).Size2());
                if (Q.X<24.f) continue;
                Nearest=std::min(Nearest,(Q+A*(-1)).Size2());
                Table=std::min(Table,std::max(36.f-Q.X,Q.Z-92.f));
                // Огибающие корпусов без краски. Кольцо и ключ смещены к +Y.
                // Прямоугольник покрывает их вместе с движущейся биркой.
                const auto Block=[&](int I,Vec Base,float W)
                {
                    Depth[I]=std::min(Depth[I],std::max({Base.X-Q.X,std::abs(Q.Y-Base.Y)-W,Q.Z-Base.Z}));
                };
                Block(0,{52.58f,-32,106},21);
                Block(1,{51.24f,Marker.Y,Marker.Z},7.25f);
                Block(2,{38.93f,0,96.5f},9.48f);
                Jam=std::min(Jam,std::max({49.65f-Q.X,std::abs(Q.Y-Marker.Y)-10.5f,Q.Z-92.73f}));
            }
            if (Down)
            {
                Gap[Item]=std::max(Gap[Item],std::sqrt(Nearest));
                ++Touches[Item];
            }
            if (Friend && V.Now==Phase::Answer && V.T+1.e-6>=2.4 && V.T<3.6-1.e-6)
            {
                assert(Down);
                ++SlideFrames;
            }
            ++Poses;
        }
        if (Meet(V,.18f)>.995f && Meet(V,0.f)>.995f)
        {
            const auto Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
            Contact=std::min({Contact,Line.Dot(Look[0]),-Line.Dot(Look[1])});
        }
    }
};

void Run(const Cast& R,int Hz,int Plan)
{
    Report L;
    auto N=FundReview::Start(Plan);
    for (int I=0;I<FundReview::Length*120;I+=120/Hz)
    {
        L.Visit(N.Pool,R,Hz);
        FundReview::Next(N,Plan,I,Hz);
    }
    assert(N.Pool.Ready() && N.Pool.Pick==Plan);
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.3f,%.4f,%.4f,%d,%d",Hz,Plan,L.Poses,
        std::popcount(L.Cuts),L.Floor,L.Table,std::sqrt(L.CameraSq),L.Frame,L.Insert,L.Speed,L.Contact,L.Smile,
        L.Talk[0],L.Talk[1]);
    for (int I=0;I<3;++I) std::printf(",%d,%.5f,%.5f",L.Touches[I],L.Gap[I],L.Depth[I]);
    std::printf(",%d,%.3f,%.4f,%.4f\n",L.SlideFrames,L.Jam,L.SpeedOfLens,L.Lid);
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && L.SlideFrames==Hz*6/5 && L.Cuts==0x7ff);
    assert(L.Floor>-.1f && L.Table>0.f && L.Jam>0.f && L.CameraSq>100.f && L.Lid>0.f);
    assert(L.Insert<1. && L.Frame<1. && L.Speed<4.f && L.Contact>.94f && L.SpeedOfLens<25.);
    assert((L.Smile>0.f)==(Plan==3));
    for (int I=0;I<3;++I) assert(L.Touches[I] && L.Gap[I]<.01f && L.Depth[I]>-.01f);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,bench_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,eye_contact,smile,tsarev,utug,box_frames,box_gap_cm,box_depth_cm,key_frames,key_gap_cm,key_depth_cm,calc_frames,calc_gap_cm,calc_depth_cm,slide_frames,ledger_cm,camera_cm_s,lid_cm");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) Run(R,Hz,Plan);
}
