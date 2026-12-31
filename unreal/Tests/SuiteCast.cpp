// №60. Контакты рук и ног, камера 2,39:1, пробуждение и переписка.
#include "../Source/Posadka35/PosadkaSuiteStage.h"
#include "SuiteReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaSuite;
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
    bool Outside(Vec P) const
    {
        const Vec R=P+Eye*(-1);
        return std::max(std::abs(double(R.Dot(Across))),2.39*std::abs(R.Dot(Up)))>R.Dot(Axis)*Scale;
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
    int Previous=0,Poses=0,Sleeping=0,Messages=0,Hits=0,Touches[2]{};
    float Floor=100,Table=100,Seat=100,Back=100,Speed=0,CameraSq=1.e6f,Contact=1,Gap=0,Depth=100,Smile=0;
    double Frame=0.,Insert=0.,SpeedOfLens=0.;
    Vec Last[2][2]{},Eye{};

    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=381 && Cut<=395 && C.Eye.X>0.);
        Cuts|=1u<<(Cut-381);
        const Lens L(C);
        if (Previous==Cut) SpeedOfLens=std::max(SpeedOfLens,double(std::sqrt((Eye+L.Eye*(-1)).Size2())*Hz));
        if (Previous && Previous<388 && Cut>=388) for (auto& Pair:Last) for (auto& P:Pair) P={};
        Eye=L.Eye;Previous=Cut;
        const auto Box=[&](float X,float Y,float Z,float H,float W)
        {
            Insert=std::max(Insert,L.Box(X,Y,Z,H,W));
        };
        if (Cut==384 || Cut==387) Box(78.f,0.f,101.f,8.5f,16.f);
        if (Cut==391 || Cut==392) Box(49,Cut==391 ? -47.f:47.f,74.9f,7.35f,3.68f);
        Vec Eyes[2],Look[2];
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(V,Friend);
            const Vec Origin{M.X,M.Y,M.Z};
            const auto A=Pad(V,Friend);
            const bool Down=Press(V,Friend)>.99999f && Lift(V,Friend)==0.f;
            if (Cut==384 || Cut==(Friend ? 386:385))
            {
                const auto Card=CardAt(V,Friend);
                Box(float(Card.X),float(Card.Y),float(Card.Z),2.8f,4.40f);
            }
            // Сверить физические касания с отсчётами шумов, а не только число кадров.
            if (V.Now==Phase::Card && V.Utug==Friend && V.T>=.74 && V.T<=1.89) assert(Down);
            if (V.Now==Phase::Support && Friend && V.Helped && !V.Part())
            {
                if (V.T<1.e-6 || std::abs(V.T-.8)<1.e-6) assert(Down);
                if (V.T>.39 && V.T<.56) assert(!Down && Lift(V,true)>3.f);
            }
            const bool OtherFloor=V.InRoom() && V.Pick==2 && Friend!=(Cut==392 || Cut==394);
            const auto F=Face(V,Friend);
            float B[27*12]{};
            const float Blink=Pose(V,Friend,R.Gait,Rig,B);
            for (float K:B) assert(std::isfinite(K));
            assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f && F.Jaw>=0.f && F.Jaw<=1.f);
            if (F.Jaw>.01f) assert(Speaking(V,Friend));
            if (V.Say().Silent) {assert(F.Jaw==0.f);++Messages;}
            if (!Friend && V.Pick==1 && V.InRoom() && V.Now<=Phase::Signal)
            {
                assert(F.Lids(Blink)==1.f && F.Smile==0.f);
                ++Sleeping;
            }
            if (V.Ready()) assert(F.Smile==0.f && F.Jaw==0.f && F.Brow==0.f);
            if (V.Now!=Phase::Entry && !(V.Now==Phase::Review && V.Helped)) assert(F.Smile==0.f);
            Smile=std::max(Smile,F.Smile);
            const auto Head=Get(B,4);
            Eyes[Friend]=Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f).UE(100)+Origin;
            Look[Friend]=Head.Rotate((Get(B,25).Rotate({0,0,1})+Get(B,26).Rotate({0,0,1})).Unit()).UE();
            if (Cut==381 || Cut==388 || Cut==395 || Cut==(Friend ? 383:382) ||
                Cut==(Friend ? 390:389) || Cut==(Friend ? 394:393))
                for (auto Q:Rig.Centers) Frame=std::max(Frame,L.Project(Head.Point(Q).UE(100)+Origin));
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
            float Nearest=10000.f;
            for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
            {
                const auto Q=PosadkaRig::Bone(B,K).Point(K.P).UE(100)+Origin;
                if (OtherFloor) assert(L.Outside(Q));
                Floor=std::min(Floor,Q.Z);
                CameraSq=std::min(CameraSq,(Q+L.Eye*(-1)).Size2());
                if (V.InRoom())
                {
                    if (Q.Z>=44 && Q.Z<=110) Back=std::min(Back,Q.X+15.f);
                    if (Q.X<=29.f && Q.Z>30.f) Seat=std::min(Seat,Q.Z-44.f);
                }
                if (Q.X<24.f) continue;
                Nearest=std::min(Nearest,(Q+A*(-1)).Size2());
                const float Edge=V.InRoom() ? 74.f:96.f;
                Table=std::min(Table,std::max({38.f-Q.X,Q.Z-Edge,Edge-4.f-Q.Z}));
                if (!V.InRoom() || V.Pick==2)
                {
                    const auto P=V.InRoom() ? PhoneAt(Friend):CardAt(V,Friend);
                    const float DX=V.InRoom() ? 7.35f:2.8f,DY=V.InRoom() ? 3.68f:4.4f;
                    Depth=std::min(Depth,std::max({std::abs(float(P.X)-Q.X)-DX,std::abs(float(P.Y)-Q.Y)-DY,
                        Q.Z-float(P.Z),Edge-Q.Z}));
                }
            }
            if (Down)
            {
                Gap=std::max(Gap,std::sqrt(Nearest));
                if (V.InRoom()) ++Hits;else ++Touches[Friend];
            }
            ++Poses;
        }
        if (V.Now==Phase::Night && V.Pick==1 && V.T>1.23 && V.T<4.15)
        {
            const auto Target=(Eyes[0]+Eyes[1]*(-1)).Unit();
            assert(Target.Dot(Look[1])>.98f);
        }
        if (Meet(V,true,.18f)>.995f && Meet(V,false,.18f)>.995f && Meet(V,true,0.f)>.995f)
        {
            const auto Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
            Contact=std::min({Contact,Line.Dot(Look[0]),-Line.Dot(Look[1])});
        }
    }
};

// Если пропустить ответ, Утюг убирает руку, не коснувшись стола или
// экрана в первом окне. При перезапуске из контрольной точки поза та же.
void Alternate(const Cast& R,int Hz,int Plan)
{
    const auto B=SuiteReview::Book(Plan);
    Take V;
    V.Begin(B,{},true);
    for (int I=0;I<Hz*36/5;++I) V.Advance(1./Hz,0,false);
    assert(V.Now==Phase::Desk && V.Utug);
    V.Advance(1./Hz,1,false);
    assert(V.Now==Phase::Wrong && Camera(V).Cut==383);
    for (int I=0;I<Hz*24/5;++I)
    {
        assert(!Press(V,false) && !Press(V,true));
        assert(Speaking(V,true)==(V.Part()==1) && !Speaking(V,false));
        V.Advance(1./Hz,0,false);
    }
    assert(V.Now==Phase::Desk && V.Seen==0);
    V=SuiteReview::At(Plan,35.).Suite;
    assert(V.Now==Phase::Signal);
    V.Advance(1./Hz,2,false);
    Take Resume;
    Resume.Begin(B,V.Progress());
    assert(Resume.Now==Phase::Support && Resume.Reply==2 && !Resume.Helped);
    for (int I=0;I<Hz*12/5;++I)
    {
        assert(V.Now==Phase::Support && !V.Part() && !V.Helped);
        assert(Camera(V).Cut==(Plan==1 ? 390:394));
        assert(Camera(V).Cut==Camera(Resume).Cut);
        assert(Press(V,true)==Press(Resume,true) && Lift(V,true)>0.f);
        assert(!Press(V,false) && !Speaking(V,false) && Speaking(V,true)==(Plan==1));
        assert(Sleep(V,false)==(Plan==1 ? Sleep(Resume,false):0.f));
        float Bones[27*12]{};
        Pose(V,true,R.Gait,R.Rig[1],Bones);
        const auto P=Pad(V,true);
        const Vec Contact{P.X,P.Y,P.Z-Lift(V,true)};
        for (const auto& K:R.Rig[1].Parts[PosadkaRig::Body].Rest)
        {
            const Vec Q=PosadkaRig::Bone(Bones,K).Point(K.P).UE(100)+Vec{0,50,0};
            if (Q.Z>68.f && std::abs(Q.X-Contact.X)<7.35f && std::abs(Q.Y-Contact.Y)<3.68f)
                assert(Q.Z>Contact.Z+.1f);
        }
        V.Advance(1./Hz,0,false);
        Resume.Advance(1./Hz,0,false);
    }
    assert(V.Part()==1 && Sleep(V,false)==0.f);
}

void Run(const Cast& R,int Hz,int Plan)
{
    Report L;
    auto N=SuiteReview::Start(Plan);
    for (int I=0;I<SuiteReview::Length*120;I+=120/Hz)
    {
        const auto& V=N.Suite;
        if (Plan==1 && V.Now==Phase::Support && V.Helped && !V.Part())
        {
            const bool Lead=V.T+1.e-6<.9;
            assert(Speaking(V,true)==!Lead);
            if (Lead) assert(Face(V,true).Jaw==0.f);
        }
        L.Visit(N.Suite,R,Hz);
        SuiteReview::Next(N,Plan,I,Hz);
    }
    assert(N.Suite.Ready() && N.Suite.Pick==Plan && N.Suite.Helped);
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.3f,%.4f,%.4f,%d,%d,%d,%d,%d,%.5f,%.5f,%.3f\n",
        Hz,Plan,L.Poses,std::popcount(L.Cuts),L.Floor,L.Table,L.Seat,L.Back,std::sqrt(L.CameraSq),L.Frame,L.Insert,
        L.Speed,L.Contact,L.Smile,L.Sleeping,L.Messages,L.Touches[0],L.Touches[1],L.Hits,L.Gap,L.Depth,L.SpeedOfLens);
    std::fflush(stdout);
    assert((L.Sleeping>0)==(Plan==1) && (L.Messages>0)==(Plan==2));
    assert(L.Touches[0]>Hz && L.Touches[1]>Hz && L.Hits);
    assert(L.Floor>-.1f && L.Table>-.01f && L.CameraSq>100.f);
    assert(L.Insert<1. && L.Frame<1. && L.Speed<4.f && L.Contact>.94f && L.SpeedOfLens<25.);
    // Мягкое сиденье обминается меньше сантиметра, рамка и спинка свободны.
    assert(L.Seat>-1.f && L.Seat<.1f && L.Back>2.35f);
    assert(L.Gap<.01f && L.Depth>-.01f);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,desk_cm,seat_cm,back_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,eye_contact,smile,sleep_poses,sms_poses,v_card,s_card,taps,gap_cm,depth_cm,cam_cm_s");
    for (int Hz:{30,60,120}) for (int Plan:{1,2}) {Run(R,Hz,Plan);Alternate(R,Hz,Plan);}
}
