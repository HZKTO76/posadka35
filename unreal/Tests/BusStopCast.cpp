// №54. P35H обоих героев, касание подушечкой пальца и кадр 2,39:1.
#include "../Source/Posadka35/PosadkaBusStopStage.h"
#include "BusStopReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaBusStop;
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
    int Poses=0,Talk[2]{},Touch[2]{},ShotFrames=0,Times=0;
    float Floor=100,Table=100,Speed=0,LensSq=1.e6f,Contact=1,Edge=1.e6f;
    float Gap[2]{},Depth[2]{100,100};
    double Frame=0.,Insert=0.,Sign=0.;
    Vec Last[2][2]{};
    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=318 && Cut<=328);
        Cuts|=1u<<(Cut-318);
        const Lens L(C);
        if (Cut==323) Insert=std::max(Insert,L.Box(56,20,103,6.3f,3.3f));
        if (Cut==324) Insert=std::max(Insert,L.Box(58,-20,102.1f,12.8f,10.3f));
        if (Cut==325 || Cut==318)
            for (float Y:{-28.5f,20.5f}) for (float Z:{148.f,182.f})
                Sign=std::max(Sign,L.Project({275.3f,Y,Z}));
        assert(Desk::Show(V,Desk::Focus)==V.Focus());
        assert(int(Desk::Show(V,Desk::Unlocked))+Desk::Show(V,Desk::Search)+Desk::Show(V,Desk::Focus)+
            Desk::Show(V,Desk::Snapshot)==1);
        assert(int(Desk::Show(V,Desk::Timetable))+Desk::Show(V,Desk::Stamp)+Desk::Show(V,Desk::Plain)==1);
        if (Desk::Show(V,Desk::Snapshot)) {assert(V.Pick>1);++ShotFrames;}
        if (V.Call && Cut==323) ++Times;
        Vec Eyes[2],Look[2];
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(Friend);
            const Vec Origin{M.X,M.Y,M.Z};
            const Vec Pad=Target(Friend).UE(100)+Origin;
            const bool Down=Press(V,Friend)>.99999f;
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
            if (V.Ready()) assert(!F.Smile && !F.Tension && !F.Jaw);
            const auto Head=Get(B,4);
            Eyes[Friend]=Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f).UE(100)+Origin;
            Look[Friend]=Head.Rotate((Get(B,25).Rotate({0,0,1})+Get(B,26).Rotate({0,0,1})).Unit()).UE();
            const bool Both=Cut==319 || Cut==320 || Cut==328;
            if (Both || Cut==(Friend ? 321:322))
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
                if (Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+H*(-1)).Size2())*Hz);
                Prev=H;
            }
            float Nearest=100.f;
            for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
            {
                const auto Q=PosadkaRig::Bone(B,K).Point(K.P).UE(100)+Origin;
                Floor=std::min(Floor,Q.Z);
                LensSq=std::min(LensSq,(Q+L.Eye*(-1)).Size2());
                if (Down && Q.Z>121.f)
                {
                    const auto Ray=Q+L.Eye*(-1);
                    if (Ray.Dot(Sight)>0.f) Edge=std::min(Edge,(Ray+Sight*(-Ray.Dot(Sight))).Size2());
                }
                if (Q.X<24.f) continue;
                Nearest=std::min(Nearest,(Q+Pad*(-1)).Size2());
                Table=std::min(Table,std::max(44.f-Q.X,Q.Z-102.f));
                const float Sheet=std::max({45.18f-Q.X,std::abs(Q.Y+20.f)-10.35f,Q.Z-float(Desk::SheetZ)});
                const float Glass=std::max({48.5f-Q.X,std::abs(Q.Y-20.f)-3.65f,Q.Z-float(Desk::GlassZ)});
                Depth[0]=std::min(Depth[0],Sheet);
                Depth[1]=std::min(Depth[1],Glass);
            }
            if (Down)
            {
                assert(Cut==(Friend ? 323:324));
                Gap[Friend]=std::max(Gap[Friend],std::sqrt(Nearest));
                ++Touch[Friend];
            }
            ++Poses;
        }
        if (V.Now==Phase::Entry && V.T>4.13 && V.T<5.14)
        {
            const auto Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
            Contact=std::min({Contact,Line.Dot(Look[0]),-Line.Dot(Look[1])});
        }
    }
};

void DeskMeshes()
{
    for (int J=0;J<Desk::Count;++J)
    {
        const auto M=Desk::Piece(J);
        assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
        for (const auto& Vertex:M.Vertices)
        {
            const auto [X,Y,Z]=Vertex.Position;
            const auto [A,B,C]=Vertex.Normal;
            assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.f)<.0001f);
            for (float F:Vertex.UV) assert(F>=-13.f && F<=-12.f);
        }
        const auto At=[&](std::size_t K)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[K]).Position;
            return Vec{X,Y,Z};
        };
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto A=At(I);
            const auto FaceN=PosadkaReunion::Gesture::Cross(At(I+1)+A*(-1),At(I+2)+A*(-1));
            float Winding=0.f;
            for (unsigned K=0;K<3;++K)
            {
                const auto [X,Y,Z]=M.Vertices[M.Indices[I+K]].Normal;
                Winding+=FaceN.Dot({X,Y,Z});
            }
            if (!(Winding<0.f && FaceN.Size2()>1.e-15f)) std::fprintf(stderr,"Desk %d tri %zu: %.9g, %.9g\n",J,I/3,Winding,FaceN.Size2());
            assert(Winding<0.f && FaceN.Size2()>1.e-15f);
        }
    }
}

unsigned Run(const Cast& R,int Hz,int Plan)
{
    Report L;
    auto N=BusStopReview::Start(Plan);
    const auto& V=N.BusStop;
    const int Pick=BusStopReview::Choice(Plan);
    for (int I=0;I<BusStopReview::Length*120;I+=120/Hz)
    {
        L.Visit(V,R,Hz);
        BusStopReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==Pick);
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%.3f,%.4f,%.3f,%d,%d",Hz,Plan,L.Poses,
        std::popcount(L.Cuts),L.Floor,L.Table,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Sign,L.Speed,
        L.Contact,std::sqrt(L.Edge),L.Talk[0],L.Talk[1]);
    for (int I=0;I<2;++I) std::printf(",%d,%.5f,%.5f",L.Touch[I],L.Gap[I],L.Depth[I]);
    std::printf(",%d,%d\n",L.ShotFrames,L.Times);
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && (L.Touch[0]>0)==(Plan==4) && L.Touch[1]);
    assert(L.Floor>-.1f && L.Table>0.f && L.LensSq>100.f && L.Edge>25.f && L.Edge<1.e6f);
    assert(L.Insert<1. && L.Frame<1. && L.Sign<1. && L.Speed<4.f && L.Contact>.94f);
    for (int I=0;I<2;++I) assert(L.Gap[I]<.01f && L.Depth[I]>-.01f);
    assert((L.ShotFrames>0)==(Pick>1) && (L.Times>0)==V.Call);
    return L.Cuts;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    DeskMeshes();
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,bench_cm,lens_cm,eye_frame,insert_frame,sign_frame,wrist_m_s,eye_contact,sight_cm,tsarev,utug,sheet_frames,sheet_gap_cm,sheet_depth_cm,phone_frames,phone_gap_cm,phone_depth_cm,snapshot_frames,timetable_frames");
    for (int Hz:{30,60,120})
    {
        unsigned Cuts=0;
        for (int I:{1,2,3,4,5}) Cuts|=Run(R,Hz,I);
        assert(Cuts==0x7ff);
    }
}
