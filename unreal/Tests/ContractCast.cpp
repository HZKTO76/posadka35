// №49. Настоящие P35H обоих героев, проекция строк и кромка стола.
#include "StarletCast.h"
#include "PosadkaContractStage.h"
#include "PosadkaContractProps.h"
#include <bit>

namespace
{
using namespace PosadkaContract;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Limits
{
    unsigned Cuts=0;
    int Count=0,Talk[2]{};
    double Frame=0.,Paper=0.,Floor=100.,Desk=100.,Props=100.,Lens=1.e6,Wrist=0.;
    Vec Last[2][2]{};
};

struct View
{
    Vec Eye,Axis,Right,Up;
    double Scale;
    explicit View(const Shot& C)
    {
        Eye={float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
        const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
        Axis=(Aim+Eye*(-1)).Unit();
        Right=Vec{-Axis.Y,Axis.X,0}.Unit();
        Up=PosadkaReunion::Gesture::Cross(Right,Axis);
        Scale=std::tan(C.Fov*.00872664626);
    }
    double Project(Vec P) const
    {
        const auto R=P+Eye*(-1);
        const double Depth=R.Dot(Axis);
        assert(Depth>10.);
        return std::max(std::abs(double(R.Dot(Right))),2.39*std::abs(R.Dot(Up)))/(Depth*Scale);
    }
    double Area(double X,double Y,double Z,double H,double W) const
    {
        double Worst=0.;
        for (double A:{-H,H}) for (double B:{-W,W})
            Worst=std::max(Worst,Project({float(X+A),float(Y+B),float(Z)}));
        return Worst;
    }
    void Paper(const Take& V,int Cut,Limits& L) const
    {
        assert(Cut>=256 && Cut<=271);
        L.Cuts|=1u<<(Cut-256);
        // На актёрской стороне листов +Y направлен вправо, +X вверх.
        double Edge=0.;
        switch (Cut)
        {
        case 258:Edge=Area(54.,-8.,96.,14.9,51.);break;
        case 259:
            // От «ЗВУК» до «ИСПОЛНИТЕЛЬ». Оставляем место под нижнюю панель.
            Edge=Area(57.2,8.,96.1,8.2,9.);
            assert(Project({49.f,8.f,96.1f})<.61);break;
        case 260:Edge=Area(58.5,-19.,96.1,3.8,10.);break;
        case 261:Edge=Area(53.,-51.,97.1,6.25,7.1);break;
        case 262:Edge=Area(53.,-35.,96.85,7.5,3.7);break;
        case 263:
        {
            assert(V.Now==Phase::Stamp);
            const auto Leaf=Place(V,Slip),Seal=Place(V,Press);
            Edge=std::max(Area(Leaf.X,Leaf.Y,96.,14.85,10.5),Area(Seal.X,Seal.Y,Seal.Z+8.,2.15,2.15));
            if (Show(V,Ink)) Edge=std::max(Edge,Area(Place(V,Ink).X,-15.,96.1,2.15,2.15));
            break;
        }
        case 265:
            assert(V.Stamped && Show(V,Ink));
            Edge=Area(47.,-15.,96.1,2.15,2.15);break;
        case 269:
            assert(Show(V,FirstSign) && !Show(V,SecondSign));
            Edge=Area(46.,12.5,96.1,1.15,3.4);break;
        case 270:
            assert(V.Pair() && Show(V,FirstSign) && Show(V,SecondSign));
            Edge=Area(46.,8.,96.1,1.15,7.9);break;
        default:break;
        }
        if (Edge>L.Paper && Edge>=1.) std::fprintf(stderr,"clip cut %d ratio %.4f at %.4f\n",Cut,Edge,V.T);
        L.Paper=std::max(L.Paper,Edge);
    }
};

double Sq(double A){return A*A;}
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,bool Friend,int Hz,Limits& L)
{
    const auto& V=N.Contract;
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const auto F=PosadkaStarlet::Face(N,Friend);
    const float Blink=PosadkaStarlet::Pose(N,Friend,R.Gait,Rig,B.data());
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (float K:B) assert(std::isfinite(K));
    if (F.Jaw>.01f)
    {
        assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
        ++L.Talk[Friend];
    }
    if (V.Now==Phase::Desk || V.Now==Phase::Choose || V.Ready() || V.Retry()) assert(F==PosadkaFace::Cue{});
    const auto Head=Get(B.data(),4);
    const auto Gaze=Head.Rotate({0,0,1}).UE();
    if (V.Now==Phase::Answer && V.Pair() && std::abs(V.T-3.)<.0001)
        assert((Friend ? -Gaze.Y:Gaze.Y)>.6f);
    if ((V.Now==Phase::Read || V.Now==Phase::Stamp) && std::abs(V.T-1.)<.0001)
        assert(Gaze.Z<-.48f && Gaze.Y<-.25f);
    const auto C=PosadkaStarlet::Camera(N);
    if (V.Now==Phase::Stamp) assert(C.Cut==263);
    const View Lens(C);
    const auto M=Friend ? PosadkaStarlet::Partner(N):PosadkaStarlet::Writer(N);
    assert(M.Y==(Friend ? 46.f:-56.f) && !M.X && !M.Z && !M.Yaw);
    if (Friend) Lens.Paper(V,C.Cut,L);
    if ((C.Cut==256 || C.Cut==257 || C.Cut==264 || C.Cut==266) ? Friend:
         C.Cut==268 ? !Friend:C.Cut==267 || C.Cut==271)
    {
        if (C.Cut==257 && V.Now==Phase::Answer && !V.Part())
        {
            // Крупный план. Оставляем место ниже рта вдоль оси головы
            // и проверяем обе стороны лица при наклоне к строке.
            for (auto P:Rig.Centers)
            {
                const auto Q=P+Vec{0.f,-.106f,-.012f};
                const double Chin=Lens.Project(Head.Point(Q).UE(100)+Vec{M.X,M.Y,M.Z});
                if (Chin>=.95) std::fprintf(stderr,"chin %.4f at %.4f\n",Chin,V.T);
                assert(Chin<.95);
            }
        }
        for (auto P:Rig.Centers)
        {
            const double Edge=Lens.Project(Head.Point(P).UE(100)+Vec{M.X,M.Y,M.Z});
            if (Edge>L.Frame && Edge>=1.) std::fprintf(stderr,"eyes cut %d ratio %.4f at %.4f\n",C.Cut,Edge,V.T);
            L.Frame=std::max(L.Frame,Edge);
        }
    }
    for (int I=0;I<2;++I)
    {
        const float X=I ? -.1803f:.1803f;
        const Vec Shoulder=Get(B.data(),2).Point({X,1.383f,-.005f});
        const Vec Elbow=Get(B.data(),I ? 10:6).Point({X,1.093f,-.005f});
        const Vec Hand=Get(B.data(),I ? 11:7).Point({X,.838f,-.005f});
        assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
        assert(std::abs((Hand+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
        auto& Prev=L.Last[Friend][I];
        if (V.T+1.e-6>=1./Hz && Prev.Y>0)
            L.Wrist=std::max(L.Wrist,double(std::sqrt((Hand+Prev*(-1)).Size2())*Hz));
        Prev=Hand;
    }
    const bool Macro=(C.Cut>=259 && C.Cut<=263) || C.Cut==265 || C.Cut==269 || C.Cut==270;
    for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
    {
        const auto Q=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Q.X,Y=M.Y+Q.Y,Z=M.Z+Q.Z;
        L.Floor=std::min(L.Floor,Z);
        L.Lens=std::min(L.Lens,Sq(X-C.Eye.X)+Sq(Y-C.Eye.Y)+Sq(Z-C.Eye.Z));
        if (V.Pair()) assert(Friend ? Y>0.:Y<0.);
        if (Macro && Z>96.1)
        {
            // Локоть и рука не должны заслонять лист перед объективом.
            const auto P=Q+Vec{M.X,M.Y,M.Z};
            if ((P+Lens.Eye*(-1)).Dot(Lens.Axis)>10.)
                assert(Lens.Project(P)>1.);
        }
        if (Z<68. || X<15.) continue;
        const auto Box=[&](double A,double D,double H,double W,double Top)
        {
            return std::max({std::abs(X-A)-H,std::abs(Y-D)-W,Z-Top});
        };
        L.Desk=std::min(L.Desk,Box(77.,0.,43.,125.,96.));
        if (X<26.) continue;
        // Консервативные объёмы включают оба положения листа и штампа.
        L.Props=std::min({L.Props,Box(53.,39.,3.,3.,105.),Box(75.,-15.,3.,3.,120.),
            Box(54.,8.,15.,10.5,96.2),Box(68.,-19.,29.,10.5,96.2),Box(55.,23.,7.5,1.,97.5),
            Box(53.,-51.,6.5,7.5,98.),Box(53.,-35.,7.6,3.8,97.2)});
    }
    ++L.Count;
}

unsigned Run(int Hz,int Pick,bool Public,bool Seal,const StarletReview::Cast& R)
{
    Limits L;
    PosadkaStarlet::Night N;
    N.Number=49;N.Now=PosadkaStarlet::Step::Bed;
    auto& V=N.Contract;
    V.Public=Public;V.Cut(Phase::Entry);
    bool Missed=false;
    for (int I=0;I<55*Hz;++I)
    {
        Visit(N,R,true,Hz,L);
        assert(V.Pair()==PosadkaStarlet::ShowWriter(N));
        if (V.Pair()) Visit(N,R,false,Hz,L);
        if (V.Ready()) break;
        int Key=0;
        bool Act=false;
        if (V.Now==Phase::Desk)
        {
            Key=!(V.Seen&1) ? 1:!(V.Seen&2) ? 2:Public && !V.Heard() ? 3:0;
            Act=!Key;
        }
        if (V.Now==Phase::Stamp && Missed && V.Window())
            Act=Pick==1 || V.T+1./Hz+1.e-6>=Take::End;
        if (V.Retry())
        {
            Missed=true;
            if (Seal) Act=true;
            else Key=1;
        }
        if (V.Now==Phase::Choose) Key=Pick;
        V.Advance(1./Hz,Key,Act);
        N.Clock=V.Clock;N.T=V.T;
    }
    assert(V.Ready() && Missed && V.Pick==Pick && V.Stamped==Seal && V.Pair()==(Pick!=2));
    std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.2f,%d,%d\n",
        Hz,Pick,int(Public),int(Seal),L.Count,std::popcount(L.Cuts),L.Floor,L.Desk,L.Props,
        std::sqrt(L.Lens),V.Clock,L.Frame,L.Paper,L.Wrist,L.Talk[0],L.Talk[1]);
    std::fflush(stdout);
    assert(L.Talk[1] && bool(L.Talk[0])==(Pick!=2));
    assert(L.Desk>0. && L.Props>0. && L.Floor>-.1 && L.Lens>100.);
    assert(L.Paper<1. && L.Frame<1. && L.Wrist<4.);
    return L.Cuts;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,pick,public,stamp,poses,cuts,floor_cm,desk_cm,props_cm,lens_cm,seconds,eye_frame,paper_frame,wrist_m_s,tsarev,utug");
    for (int Hz:{30,60,120})
    {
        unsigned All=0;
        for (int Pick:{1,2,3}) for (bool Seal:{false,true}) All|=Run(Hz,Pick,Pick!=1,Seal,R);
        assert(All==0xffff);
    }
}
