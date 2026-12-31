// №62. Модели P35H из игры, касания бумаг и штампа, взгляд в окно или на друга.
#include "../Source/Posadka35/PosadkaTourStage.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaTour;
using PosadkaFirst::Shot;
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
    int Previous=0,Poses=0,Contacts[4]{},Dialogue=0;
    double EyeFrame=0,Insert=0,Pan=0;
    float Floor=100,Seat=100,Back=100,Table=100,LensSq=10000,Meet=1,Gap[4]{},Prop=100,Speed=0,Yard=1;
    Vec Last[2][2]{},Eye{};

    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=401 && Cut<=418);
        Cuts|=1u<<(Cut-401);
        const Lens L(C);
        if (Previous==Cut) Pan=std::max(Pan,double(std::sqrt((Eye+L.Eye*(-1)).Size2())*Hz));
        Eye=L.Eye;Previous=Cut;
        const auto Check=[&](int Item,float H,float W)
        {
            const auto P=Place(V,Item);
            Insert=std::max(Insert,L.Box(float(P.X),float(P.Y),Item==Cell ? 74.9f:74.08f,H,W));
        };
        if (Cut==405 || Cut==404 || Cut==408) Check(Poster,14,11.5f);
        if (Cut==406 || Cut==404 || Cut==408) Check(Ledger,15,13);
        if (V.Now==Phase::Joint && V.Part()==2) assert(Cut==406);
        if (Cut==407 || Cut==404) Check(Cell,7.35f,3.7f);
        if (Cut==410 || Cut==415 || Cut==416)
        {
            Check(StubA,3,6.5f);Check(StubB,3,6.5f);
            const auto Button=Acting::Button(V);
            Insert=std::max(Insert,L.Box(Button.X,Button.Y,Button.Z,1.8f,1.8f));
        }
        Vec Eyes[2],Aim[2];
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(V,Friend);
            const Vec Origin{M.X,M.Y,M.Z};
            const auto F=Face(V,Friend);
            float B[27*12]{};
            const auto Blink=Pose(V,Friend,R.Gait,Rig,B);
            for (float K:B) assert(std::isfinite(K));
            assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1 && F.Jaw>=0 && F.Jaw<=1);
            if (F.Jaw>.01f) assert(Acting::Speaking(V,Friend));
            if (Friend) assert(F.Jaw<.42f && F.Round>-.18f && F.Tension<=1.f);
            if (V.Now!=Phase::Entry && !(V.Now==Phase::Review && V.Pick!=2 && V.Slip==1))
                assert(F.Smile==0.f);
            if (V.Ready()) assert(F.Brow==0 && F.Jaw==0 && F.Smile==0);
            const auto H=Get(B,4);
            Eyes[Friend]=H.Point((Rig.Centers[0]+Rig.Centers[1])*.5f).UE(100)+Origin;
            Aim[Friend]=H.Rotate((Get(B,25).Rotate({0,0,1})+Get(B,26).Rotate({0,0,1})).Unit()).UE();
            if (Cut==401 || Cut==411 || Cut>=417 || Cut==(Friend ? 403:402) ||
                Cut==(Friend ? 413:412) || (Friend && (Cut==409 || Cut==414)))
                for (auto Q:Rig.Centers) EyeFrame=std::max(EyeFrame,L.Project(H.Point(Q).UE(100)+Origin));
            if (!Friend && Acting::Window(V,0.f)==1.f)
            {
                Yard=std::min(Yard,-Aim[0].Y);
                if (V.Pick==2) assert(F.Tension==0 && F.Smile==0 && F.Jaw==0);
            }
            for (int I:{0,1})
            {
                const float X=I ? -.1803f:.1803f;
                const auto Shoulder=Get(B,2).Point({X,1.383f,-.005f});
                const auto E=Get(B,I ? 10:6).Point({X,1.093f,-.005f});
                const auto Hand=Get(B,I ? 11:7).Point({X,.838f,-.005f});
                assert(std::abs((E+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Hand+E*(-1)).Size2()-.255f*.255f)<.0001f);
                auto& Prev=Last[Friend][I];
                if (Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+Hand*(-1)).Size2())*Hz);
                Prev=Hand;
            }
            float Nearest=10000.f;
            const auto Point=V.Now==Phase::Stamp ? Acting::Button(V):Acting::Spot(V);
            for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
            {
                const auto Q=PosadkaRig::Bone(B,K).Point(K.P).UE(100)+Origin;
                Floor=std::min(Floor,Q.Z);
                LensSq=std::min(LensSq,(Q+L.Eye*(-1)).Size2());
                if (Q.Z>=44 && Q.Z<=110) Back=std::min(Back,Q.X+15.f);
                if (Q.X<=29.f && Q.Z>30.f) Seat=std::min(Seat,Q.Z-44.f);
                if (Q.X<33.f || Q.Z<65.f) continue;
                Table=std::min(Table,std::max({38.f-Q.X,Q.Z-74.f,70.f-Q.Z}));
                Nearest=std::min(Nearest,(Q+Point*(-1)).Size2());
                const auto Test=[&](float X,float Y,float A,float W,float Z)
                {
                    Prop=std::min(Prop,std::max({std::abs(Q.X-X)-A,std::abs(Q.Y-Y)-W,Q.Z-Z,74.f-Q.Z}));
                };
                Test(54,39,14,11.5f,74.08f);Test(57,11,15,13,74.08f);
                Test(49,-6,7.35f,3.7f,74.9f);Test(50,62,3,6.5f,74.08f);Test(58,62,3,6.5f,74.08f);
                Test(50,62,1.5f,1.5f,Acting::Button(V).Z);
                Test(50,62-7.29f,.73f,.73f,82.f);
                Test(50,62+7.29f,.73f,.73f,82.f);
            }
            if (Friend && (V.Now==Phase::Stamp || (V.T>=.74 && V.T<=1.15 &&
                (V.Now==Phase::Poster || V.Now==Phase::Phone || V.Now==Phase::Ledger)) ||
                (V.Now==Phase::Ledger && V.T>=1.15 && V.T<=1.65)))
            {
                const int I=V.Now==Phase::Poster ? 0:V.Now==Phase::Ledger ? 1:V.Now==Phase::Phone ? 2:3;
                Gap[I]=std::max(Gap[I],std::sqrt(Nearest));
                ++Contacts[I];
            }
            ++Poses;
        }
        if (Acting::Meet(V,true,.18f)>.999f && Acting::Meet(V,false,.18f)>.999f &&
            Acting::Meet(V,true,0.f)>.999f)
        {
            const Vec Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
            Meet=std::min({Meet,Line.Dot(Aim[0]),-Line.Dot(Aim[1])});
            ++Dialogue;
        }
    }
};

void Run(const Cast& R,int Hz,int Plan)
{
    Take V;
    V.Reel=Plan!=1;V.Yard=Plan==3;V.Knock=Plan==3;
    V.Cut(Phase::Entry);
    Report L;
    bool Wrong=Plan==1;
    const bool Press=Plan!=2;
    for (int I=0;I<65*Hz;++I)
    {
        L.Visit(V,R,Hz);
        if (V.Ready()) break;
        int Number=0;
        bool E=false;
        if (V.Now==Phase::Desk)
        {
            if (!(V.Seen&1)) Number=1;
            else if (!(V.Seen&2)) Number=2;
            else if (V.Reel && !(V.Seen&4)) Number=3;
            else E=true;
        }
        if (V.Now==Phase::Match) {Number=Wrong ? 1:2;Wrong=false;}
        if (V.Now==Phase::Decide) Number=Plan;
        if (V.Now==Phase::Stamp && V.T+1./Hz>=Take::Beat-1.e-6) E=Press;
        V.Advance(1./Hz,Number,E);
    }
    assert(V.Ready() && V.Pick==Plan && V.Slip==(Press ? 1:2));
    std::printf("%d,%d,%d,%d,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f\n",
        Hz,Plan,L.Poses,std::popcount(L.Cuts),L.EyeFrame,L.Insert,L.Pan,L.Floor,L.Seat,L.Back,L.Table,
        std::sqrt(L.LensSq),L.Speed,L.Meet,L.Yard,L.Prop,L.Gap[0],L.Gap[1],L.Gap[2],L.Gap[3]);
    std::fflush(stdout);
    assert(L.EyeFrame<1 && L.Insert<1 && L.Pan<25);
    assert(L.Floor>-.1f && L.Seat>-1.25f && L.Back>2.35f && L.Table>-.01f && L.Prop>-.01f);
    assert(L.Speed<4 && L.Meet>.94f && L.Yard>.74f && L.LensSq>100);
    assert((L.Dialogue>0)==(Plan!=2));
    for (int K=0;K<4;++K) assert((L.Contacts[K]>0)==(K!=2 || V.Reel) && L.Gap[K]<.05f);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,eye_frame,insert_frame,cam_cm_s,floor_cm,seat_cm,back_cm,table_cm,lens_cm,wrist_m_s,eye_contact,window,depth_cm,poster_cm,ledger_cm,phone_cm,stamp_cm");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) Run(R,Hz,Plan);
}
