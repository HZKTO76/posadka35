// №50. Проверяем кадр, кости и линию взгляда на настоящих сетках P35H.
#include "StarletCast.h"
#include "PosadkaWindowStage.h"
#include "PosadkaWindowProps.h"
#include <bit>

namespace
{
using namespace PosadkaWindow;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Limits
{
    unsigned Cuts=0;
    int Count=0,Talk[2]{};
    double Frame=0.,Paper=0.,Floor=100.,Desk=100.,Props=100.,Lens=1.e6,Wrist=0.;
    Vec Last[2][2]{};
    double Bank=1.,Partner=1.,Knee=0.;
    Vec PilotEyes,PilotLook;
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
        assert(Cut>=272 && Cut<=287);
        L.Cuts|=1u<<(Cut-272);
        double Edge=0.;
        if (Cut==273) Edge=Area(60.,28.,101.,7.2,3.6);
        if (Cut==276)
        {
            Edge=Area(61.,-28.,100.09,6.5,7.8);
            assert(Axis.X>0 && Right.Y>.99f);
        }
        if (Cut==277)
        {
            // «РУБЕЖ», все четыре строки и рамка на протяжении всего хода.
            const auto Bar=Place(V,Slider);
            assert(Bar.X>=55. && Bar.X<=67.);
            Edge=std::max(Area(63.,0.,100.15,10.9,16.5),Area(Bar.X,Bar.Y,Bar.Z,1.9,17.));
            assert(Axis.X>0 && Right.Y>.99f);
        }
        if (Cut==279)
        {
            const auto Bar=Place(V,Slider);
            assert(V.Row==V.Target() && Bar.X==67.-4.*V.Row);
            Edge=Area(Bar.X,Bar.Y,Bar.Z,1.9,17.);
        }
        if (Cut==287)
        {
            // Все буквы банка в просвете стекла. Уровень над подоконником.
            for (float Y:{-89.f,89.f}) for (float Z:{207.f,243.f})
            {
                const Vec P{-390.f,Y,Z};
                const Vec Pane=Eye+(P+Eye*(-1))*((-182.f-Eye.X)/(P.X-Eye.X));
                assert(std::abs(Pane.Y)<130.f && Pane.Z>104.f && Pane.Z<269.f);
                Edge=std::max(Edge,Project(P));
            }
        }
        if (Edge>L.Paper && Edge>=1.) std::fprintf(stderr,"clip cut %d ratio %.4f at %.4f\n",Cut,Edge,V.T);
        L.Paper=std::max(L.Paper,Edge);
    }
};

double Sq(double A){return A*A;}
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,bool Friend,int Hz,Limits& L)
{
    const auto& V=N.Window;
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
    if (V.Now==Phase::Choose || V.Ready()) assert(F==PosadkaFace::Cue{});
    assert(F.Smile==0.f && F.Tension>=0.f && F.Tension<=1.f);
    const auto Head=Get(B.data(),4);
    const auto Gaze=Head.Rotate(Get(B.data(),25).Rotate({0,0,1})).UE();
    if (V.Now==Phase::Scan) assert(Gaze.Z<-.52f);
    const auto C=PosadkaStarlet::Camera(N);
    if (V.Now==Phase::Scan) assert(C.Cut==277);
    const View Lens(C);
    const auto M=Friend ? PosadkaStarlet::Partner(N):PosadkaStarlet::Writer(N);
    assert(M.Y==(Friend ? 50.f:-50.f) && !M.X && !M.Z && !M.Yaw);
    if (Friend) Lens.Paper(V,C.Cut,L);
    const auto Eyes=Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f).UE(100)+Vec{M.X,M.Y,M.Z};
    const Vec Look=Head.Rotate((Get(B.data(),25).Rotate({0,0,1})+Get(B.data(),26).Rotate({0,0,1})).Unit()).UE();
    if (V.Now==Phase::Answer && V.T>.71 && V.T<3.47)
    {
        // Учитываем смещение головы от поворота и разницу в росте.
        // Сначала снимаем позу напарника, потом сравниваем обе оси.
        if (Friend) {L.PilotEyes=Eyes;L.PilotLook=Look;}
        else
        {
            const auto Between=(L.PilotEyes+Eyes*(-1)).Unit();
            L.Partner=std::min({L.Partner,double(Between.Dot(Look)),double(-Between.Dot(L.PilotLook))});
        }
    }
    if (C.Cut==287)
    {
        const auto Aim=(Vec{-390.f,0,225.f}+Eyes*(-1)).Unit();
        L.Bank=std::min(L.Bank,double(Look.Dot(Aim)));
    }
    const bool Both=C.Cut==272 || C.Cut==282 || C.Cut==285 || C.Cut==286;
    if (Both || (Friend ? C.Cut==275 || C.Cut==280 || C.Cut==284:
                        C.Cut==274 || C.Cut==278 || C.Cut==281 || C.Cut==283))
    {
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
        if (V.Now==Phase::Review)
        {
            const int Leg=I ? 17:13;
            const float X0=I ? -.095f:.095f;
            const Vec Hip=Get(B.data(),0).Point({X0,.94f,0});
            const Vec Knee=Get(B.data(),Leg+1).Point({X0,.50f,0});
            const Vec Foot=Get(B.data(),Leg+2).Point({X0,.08f,0});
            const double Error=std::abs(std::sqrt((Knee+Hip*(-1)).Size2())-.44)+
                std::abs(std::sqrt((Foot+Knee*(-1)).Size2())-.42);
            L.Knee=std::max(L.Knee,Error);
        }
    }
    const bool Macro=C.Cut==273 || C.Cut==276 || C.Cut==277 || C.Cut==279;
    for (const auto& K:Rig.Parts[PosadkaRig::Body].Rest)
    {
        const auto Q=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Q.X,Y=M.Y+Q.Y,Z=M.Z+Q.Z;
        L.Floor=std::min(L.Floor,Z);
        L.Lens=std::min(L.Lens,Sq(X-C.Eye.X)+Sq(Y-C.Eye.Y)+Sq(Z-C.Eye.Z));
        assert(Friend ? Y>0.:Y<0.);
        if (Macro && Z>100.1)
        {
            const auto P=Q+Vec{M.X,M.Y,M.Z};
            if ((P+Lens.Eye*(-1)).Dot(Lens.Axis)>10.) assert(Lens.Project(P)>1.);
        }
        if (C.Cut==287 && Z>135.)
        {
            // Даже при повороте лоб, воротник и плечо не закрывают вывеску.
            const double U=(C.Eye.X-X)/(C.Eye.X+390.);
            assert(std::abs(Y)>U*89. || Z<C.Eye.Z+U*(207.-C.Eye.Z));
        }
        if (Z<68. || X<15.) continue;
        const auto Box=[&](double A,double D,double H,double W,double Top)
        {
            return std::max({std::abs(X-A)-H,std::abs(Y-D)-W,Z-Top});
        };
        L.Desk=std::min(L.Desk,Box(73.,0.,39.,90.,100.));
        if (X<25.) continue;
        L.Props=std::min({L.Props,Box(61.,0.,14.,17.,100.8),Box(60.,-28.,9.,8.,100.2),
            Box(60.,28.,8.,4.,101.4),Box(74.,48.,7.,7.,111.)});
    }
    ++L.Count;
}

unsigned Run(int Hz,int Deal,int Pick,bool Seal,const StarletReview::Cast& R)
{
    Limits L;
    PosadkaStarlet::Night N;
    N.Number=50;N.Now=PosadkaStarlet::Step::Bed;
    auto& V=N.Window;
    V.Deal=Deal;V.Stamped=Seal;V.Cut(Phase::Entry);
    bool Missed=false;
    for (int I=0;I<48*Hz;++I)
    {
        assert(PosadkaStarlet::ShowWriter(N));
        Visit(N,R,true,Hz,L);Visit(N,R,false,Hz,L);
        if (V.Ready() && V.T>=4.25) break;
        int Key=0;
        bool Act=false;
        if (V.Now==Phase::Scan && !V.Moving())
        {
            if (!Missed) {Act=true;Missed=true;}
            else if (Seal && !V.Assisted) Key=3;
            else if (V.Row==V.Target()) Act=true;
            else Key=V.Target()<V.Row ? 1:2;
        }
        if (V.Now==Phase::Choose) Key=Pick;
        V.Advance(1./Hz,Key,Act);
        N.Clock=V.Clock;N.T=V.T;
    }
    assert(V.Ready() && Missed && V.Pick==Pick && V.Stamped==Seal && V.Assisted==Seal);
    std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.2f,%d,%d,%.4f,%.4f,%.7f\n",
        Hz,Deal,Pick,int(Seal),L.Count,std::popcount(L.Cuts),L.Floor,L.Desk,L.Props,
        std::sqrt(L.Lens),V.Clock,L.Frame,L.Paper,L.Wrist,L.Talk[0],L.Talk[1],L.Partner,L.Bank,L.Knee);
    std::fflush(stdout);
    assert(L.Talk[1] && L.Talk[0] && L.Knee<.00001);
    assert(L.Desk>0. && L.Props>0. && L.Floor>-.1 && L.Lens>100.);
    assert(L.Paper<1. && L.Frame<1. && L.Wrist<4.);
    assert(L.Partner>.94 && L.Bank>.95);
    return L.Cuts;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,deal,pick,stamp_assist,poses,cuts,floor_cm,desk_cm,props_cm,lens_cm,seconds,eye_frame,paper_frame,wrist_m_s,tsarev,utug,eye_contact,bank,knee_error_m");
    for (int Hz:{30,60,120})
    {
        unsigned All=0;
        for (int Deal:{1,2,3}) for (bool Seal:{false,true})
            All|=Run(Hz,Deal,Seal ? Deal:1+Deal%3,Seal,R);
        assert(All==0xffff);
    }
}
