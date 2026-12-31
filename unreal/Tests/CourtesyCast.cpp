// №55. P35H обоих героев, захват запястья и кадр 2,39:1.
#include "../Source/Posadka35/PosadkaCourtesyStage.h"
#include "CourtesyReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaCourtesy;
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
    int Poses=0,Talk[2]{},Touches=0;
    float Floor=100,Speed=0,LensSq=1.e6f,Gap=0.f,Error=0.f;
    double Frame=0.,Insert=0.,Crown=0.;
    Vec Last[2][2]{};
    void Visit(const Take& V,const Cast& R,int Hz,const Hand::Mesh& Glove)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=329 && Cut<=339);
        Cuts|=1u<<(Cut-329);
        const Lens L(C);
        const auto P=Hand::Place(V);
        const Vec Origin{float(P.X),float(P.Y),float(P.Z)};
        const bool Touch=V.Now==Phase::Help && V.T>=.271 && V.T<=2.61;
        const float K=Hand::Reach(V);
        if (Cut==336 && K>.99f)
            for (float X:{2.f,23.f}) for (float Y:{-2.f,6.f})
                Insert=std::max(Insert,L.Project(Origin+Vec{X,Y,5.f}));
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
            const bool Both=Cut==329 || Cut==339;
            if (Both || Cut==(Friend ? 331:330) || (Friend && (Cut==334 || Cut==337 || Cut==338)))
                for (auto Q:Rig.Centers) Frame=std::max(Frame,L.Project(Head.Point(Q).UE(100)+Actor));
            // A low POV can frame the pupils and still crop the crown.
            if (Cut!=336 && Cut!=(Friend ? 330:331))
                for (const auto& H:Rig.Parts[PosadkaRig::Hair].Rest)
                {
                    const auto Rho=Head.Point(H.P).UE(100)+Actor+L.Eye*(-1);
                    Crown=std::max(Crown,-2.39*Rho.Dot(L.Up)/(Rho.Dot(L.Axis)*L.Scale));
                }
            for (int I:{0,1})
            {
                const float X=I ? -.1803f:.1803f;
                const auto A=Get(B,2).Point({X,1.383f,-.005f});
                const auto E=Get(B,I ? 10:6).Point({X,1.093f,-.005f});
                const auto H=Get(B,I ? 11:7).Point({X,.838f,-.005f});
                assert(std::abs((E+A*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((H+E*(-1)).Size2()-.255f*.255f)<.0001f);
                if (Friend && !I && Touch)
                    Error=std::max(Error,std::sqrt((H.UE(100)+Actor+Origin*(-1)).Size2()));
                auto& Prev=Last[Friend][I];
                if (Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+H*(-1)).Size2())*Hz);
                Prev=H;
            }
            ++Poses;
            float Nearest=100.f;
            const auto& Vertices=Rig.Parts[PosadkaRig::Body].Rest;
            for (const auto& Vertex:Vertices)
            {
                const auto Q=PosadkaRig::Bone(B,Vertex).Point(Vertex.P).UE(100)+Actor;
                Floor=std::min(Floor,Q.Z);
                LensSq=std::min(LensSq,(Q+L.Eye*(-1)).Size2());
                if (!Friend || !Touch) continue;
                const auto D=Q+Origin*(-1);
                if (D.X<11 || D.X>21 || D.Z<2.5f || std::abs(D.Y)>4) continue;
                for (const auto& W:Glove.Vertices)
                {
                    const auto [X,Y,Z]=W.Position;
                    if (X>22 || std::abs(X-D.X)>1.6f) continue;
                    Nearest=std::min(Nearest,(D+Vec{-X,-Y,-Z}).Size2());
                }
            }
            if (Friend && Touch) {++Touches; Gap=std::max(Gap,std::sqrt(Nearest));}
        }
    }
};

void CheckMesh(const Hand::Mesh& M)
{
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
        if (!(Winding<0.f && FaceN.Size2()>1.e-15f)) std::fprintf(stderr,"Glove tri %zu: %.9g, %.9g\n",I/3,Winding,FaceN.Size2());
        assert(Winding<0.f && FaceN.Size2()>1.e-15f);
    }
}

unsigned Run(const Cast& R,int Hz,int Plan,const Hand::Mesh& Glove)
{
    Report L;
    auto N=CourtesyReview::Start(Plan);
    const auto& V=N.Courtesy;
    for (int I=0;I<CourtesyReview::Length*120;I+=120/Hz)
    {
        L.Visit(V,R,Hz,Glove);
        CourtesyReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==CourtesyReview::Choice(Plan));
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.4f,%.4f,%.3f,%d,%d,%d,%.4f,%.4f,%.4f\n",Hz,Plan,L.Poses,
        std::popcount(L.Cuts),L.Floor,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Speed,L.Talk[0],L.Talk[1],
        L.Touches,L.Error,L.Gap,L.Crown);
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && (L.Touches>0)==(V.Pick==1));
    assert(L.Crown<.90 && L.Floor>-.1f && L.LensSq>100.f && L.Frame<1. && L.Insert<1.);
    assert(L.Speed<1.1f && L.Error<.001f && L.Gap<.01f);
    return L.Cuts;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const auto Glove=Hand::Piece();
    CheckMesh(Glove);
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,tsarev,utug,touch_frames,wrist_gap_cm,skin_gap_cm,crown_frame");
    for (int Hz:{30,60,120})
    {
        // Отмена в любой точке вылета и немедленный повтор не переносят
        // руку на цель, даже если через две ошибки доступна помощь.
        for (int Misses:{0,2}) for (int Tick=1;Tick<Hz;++Tick)
        {
            Take V;
            V.Now=Phase::Grip;V.Misses=Misses;V.T=double(Tick)/Hz;
            const float Before=Hand::Reach(V);
            V.Advance(1./Hz,0,false,true);
            assert(V.Now==Phase::Choose && std::abs(Before-Hand::Reach(V))<.0001f);
            for (int Option:{1,2})
            {
                auto Again=V;
                Again.Advance(1./Hz,Option,false);
                const float AtChoice=Hand::Reach(Again);
                assert(std::abs(AtChoice-Before)*Hz<3.6f);
                if (Option==1)
                {
                    Again.Advance(1./Hz,0,true);
                    assert(std::abs(AtChoice-Hand::Reach(Again))<4.7f/(Hz*Hz));
                }
            }
        }
        unsigned Cuts=0;
        for (int I:{1,2,3,4}) Cuts|=Run(R,Hz,I,Glove);
        assert(Cuts==0x7ff);
    }
}
