// №64. Поза, контакт рук и проекции на сетках P35H с артикуляцией.
#include "StarletCast.h"
#include "CinemaReview.h"

namespace
{
using namespace PosadkaCinema;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Expression
{
    PosadkaFace::Patch Cheeks;
    PosadkaRig::Section Head;
    Expression(const PosadkaRig::Model& Model,bool Friend):Head(Model.Parts[PosadkaRig::Face])
    {
        Cheeks.Prepare(Head,Friend);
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

struct Limits
{
    double Floor=100.,Back=100.,Seat=100.,Tray=100.,Lever=100.,LensSq=1.e5,Frame=0.,Speed=0.;
    double Gap[2]{},Insert=0.,Meet=1.,Pan=0.;
    Vec Last[2][2]{},Eye{};
    int Count=0,Talk[2]{},Contacts[2]{},Look=0,Previous=0;
};
double Sq(double V){return V*V;}
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,int Hz,Limits& L,Expression* Heads)
{
    const auto& V=N.Cinema;
    const auto C=PosadkaStarlet::Camera(N);
    const Lens View(C);
    if (L.Previous==C.Cut) L.Pan=std::max(L.Pan,double(std::sqrt((L.Eye+View.Eye*(-1)).Size2())*Hz));
    L.Eye=View.Eye;L.Previous=C.Cut;
    if (C.Cut==443) L.Insert=std::max(L.Insert,View.Box(56,-66,77.5f,5,3.5f));
    if (C.Cut==456) L.Insert=std::max(L.Insert,View.Box(55,65,75,7.82f,7.82f));
    if (C.Cut==451)
    {
        const auto P=Emblem(V);
        for (float A:{-6.f,6.f}) for (float B:{-5.f,5.f})
            L.Insert=std::max(L.Insert,View.Project({float(P.X),float(P.Y)+A,float(P.Z)+B}));
    }
    Vec Eyes[2],Gaze[2];
    for (bool Friend:{false,true})
    {
        const auto& Model=Friend ? R.Pilot:R.Writer;
        StarletReview::Bones B{};
        const auto F=PosadkaStarlet::Face(N,Friend);
        const float Blink=PosadkaStarlet::Pose(N,Friend,R.Gait,Model,B.data());
        assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1. && F.Tension<=1.);
        for (float K:B) assert(std::isfinite(K));
        if (F.Jaw>.01f)
        {
            assert(Acting::Speaking(V,Friend));
            ++L.Talk[Friend];
        }
        if (F.Smile>0.f) assert(V.Now==Phase::Entry && V.Shared && V.Part()==0);
        const auto M=Friend ? PosadkaStarlet::Partner(N):PosadkaStarlet::Writer(N);
        const Vec Position{M.X,M.Y,M.Z};
        const auto H=Get(B.data(),4);
        Eyes[Friend]=H.Point((Model.Centers[0]+Model.Centers[1])*.5f).UE(100)+Position;
        Gaze[Friend]=H.Rotate((Get(B.data(),25).Rotate({0,0,1})+Get(B.data(),26).Rotate({0,0,1})).Unit()).UE();
        const int K=C.Cut;
        const bool Two=K==442 || K==459 || K==460 || K==462;
        if (Two || ((K==452 || K==453 || K==454 || K==455 || K==457 || K==461) && Acting::Speaking(V,Friend)))
            for (auto Q:Model.Centers)
                L.Frame=std::max(L.Frame,View.Project(H.Point(Q).UE(100)+Position));
        for (int I=0;I<2;++I)
        {
            const float X=I ? -.1803f:.1803f;
            const auto Shoulder=Get(B.data(),2).Point({X,1.383f,-.005f});
            const auto Elbow=Get(B.data(),I ? 10:6).Point({X,1.093f,-.005f});
            const auto Hand=Get(B.data(),I ? 11:7).Point({X,.838f,-.005f});
            assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
            assert(std::abs((Hand+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
            auto& Prev=L.Last[Friend][I];
            if (Prev.Y>0.f)
            {
                const double Current=std::sqrt((Hand+Prev*(-1)).Size2())*Hz;
                if (Current>L.Speed && Current>4.) std::fprintf(stderr,"speed %.2f phase %d t %.4f friend %d side %d\n",Current,int(V.Now),V.T,int(Friend),I);
                L.Speed=std::max(L.Speed,Current);
            }
            Prev=Hand;
        }
        double Contact=10000.;
        const auto Handle=Lever(V,Friend);
        auto& E=Heads[Friend];
        E.Cheeks.Apply(E.Head,F.Smile,F.Tension,F.Jaw,F.Round);
        const PosadkaRig::Section* Parts[]{&Model.Parts[PosadkaRig::Body],&E.Head};
        for (const auto* Part:Parts) for (const auto& Joint:Part->Rest)
        {
            const auto P=PosadkaRig::Bone(B.data(),Joint).Point(Joint.P).UE(100)+Position;
            const double X=P.X,Y=P.Y,Z=P.Z;
            L.LensSq=std::min(L.LensSq,Sq(X-C.Eye.X)+Sq(Y-C.Eye.Y)+Sq(Z-C.Eye.Z));
            L.Floor=std::min(L.Floor,Z);
            if (Z>=44 && Z<=110) L.Back=std::min(L.Back,X+15.);
            if (X<=29 && Z>30) L.Seat=std::min(L.Seat,Z-44.);
            if (X<30. || Z<65.) continue;
            L.Tray=std::min(L.Tray,std::max({38.-X,Z-74.,70.-Z}));
            if (std::abs(Y)<46.) L.Tray=std::min(L.Tray,std::max({40.-X,Z-77.,74.-Z}));
            const double Height=Handle.Z+2.8;
            L.Lever=std::min(L.Lever,std::max({std::abs(X-Handle.X)-1.8,std::abs(Y-Handle.Y)-2.5,Z-Height,77.-Z}));
            Contact=std::min(Contact,Sq(X-Handle.X)+Sq(Y-Handle.Y)+Sq(Z-Height));
        }
        if (Acting::Press(V,Friend)>.9999f)
        {
            L.Gap[Friend]=std::max(L.Gap[Friend],std::sqrt(Contact));
            ++L.Contacts[Friend];
        }
        ++L.Count;
    }
    if (V.Now==Phase::Entry && Acting::Meet(V,false,.185f)>.999f && Acting::Meet(V,true,0.f)>.999f)
    {
        const Vec Line=(Eyes[1]+Eyes[0]*(-1)).Unit();
        L.Meet=std::min({L.Meet,double(Line.Dot(Gaze[0])),double(-Line.Dot(Gaze[1]))});
        ++L.Look;
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    Expression Head[2]{{R.Writer,false},{R.Pilot,true}};
    std::puts("hz,plan,poses,floor_cm,back_cm,seat_cm,tray_cm,handle_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,music_cm,mirror_cm,eye_contact,cam_cm_s,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan:{3,1,2})
    {
        Limits L;
        auto N=CinemaReview::Start(Plan);
        for (int I=0;I<CinemaReview::Length*Hz;++I)
        {
            Visit(N,R,Hz,L,Head);
            CinemaReview::Next(N,Plan,I*120/Hz,Hz);
        }
        assert(N.Cinema.Ready() && N.Cinema.Seen==3);
        std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.2f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%.2f,%d,%d\n",Hz,Plan,L.Count,
            L.Floor,L.Back,L.Seat,L.Tray,L.Lever,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Speed,L.Gap[0],L.Gap[1],L.Meet,L.Pan,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        assert(L.Talk[0] && L.Talk[1] && L.Look && L.Contacts[0] && L.Contacts[1]);
        assert(L.Back>2. && L.Seat>-1.25 && L.Tray>-.01 && L.Lever>-.01 && L.Floor>-.1);
        assert(L.LensSq>100 && L.Frame<1. && L.Insert<1. && L.Speed<4. && L.Gap[0]<.05 && L.Gap[1]<.05 && L.Meet>.94 && L.Pan<120.);
    }
}
