// №63. Поза, контакт рук и проекции на сетках P35H с артикуляцией.
#include "StarletCast.h"
#include "SoloReview.h"

namespace
{
using namespace PosadkaSolo;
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
    double Floor=100.,Mic=100.,Rack=100.,Tray=100.,Tripod=100.,LensSq=1.e5,Frame=0.,Speed=0.;
    double Gap=0.,Insert=0.,Meet=1.,Pan=0.;
    Vec Last[2][2]{},Eye{};
    int Count=0,Talk[2]{},Contacts=0,Look=0,Previous=0;
};
double Sq(double V){return V*V;}
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,int Hz,Limits& L,Expression* Heads)
{
    const auto& V=N.Solo;
    const auto C=PosadkaStarlet::Camera(N);
    const Lens View(C);
    if (L.Previous==C.Cut) L.Pan=std::max(L.Pan,double(std::sqrt((L.Eye+View.Eye*(-1)).Size2())*Hz));
    L.Eye=View.Eye;L.Previous=C.Cut;
    if (C.Cut==425 || C.Cut==439)
        L.Insert=std::max(L.Insert,View.Box(44.35f,-101,112,6.13f,8.44f));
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
        if (F.Smile>0.f) assert(V.Now==Phase::Verse && V.Shared && V.Part()==3);
        const auto M=Friend ? PosadkaStarlet::Partner(N):PosadkaStarlet::Writer(N);
        const Vec Position{M.X,M.Y,M.Z};
        const auto H=Get(B.data(),4);
        Eyes[Friend]=H.Point((Model.Centers[0]+Model.Centers[1])*.5f).UE(100)+Position;
        Gaze[Friend]=H.Rotate((Get(B.data(),25).Rotate({0,0,1})+Get(B.data(),26).Rotate({0,0,1})).Unit()).UE();
        const int K=C.Cut;
        const bool Two=K==421 || K==424 || K==427 || K==430 || K==432 || K==435 || K==437 || K>=440;
        if (Two || (K!=425 && K!=439 && Acting::Speaking(V,Friend)))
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
        auto& E=Heads[Friend];
        E.Cheeks.Apply(E.Head,F.Smile,F.Tension,F.Jaw,F.Round);
        const PosadkaRig::Section* Parts[]{&Model.Parts[PosadkaRig::Body],&E.Head};
        for (const auto* Part:Parts) for (const auto& Joint:Part->Rest)
        {
            const auto P=PosadkaRig::Bone(B.data(),Joint).Point(Joint.P).UE(100)+Position;
            const double X=P.X,Y=P.Y,Z=P.Z;
            L.LensSq=std::min(L.LensSq,Sq(X-C.Eye.X)+Sq(Y-C.Eye.Y)+Sq(Z-C.Eye.Z));
            L.Floor=std::min(L.Floor,Z);
            if (X<0.) continue;
            const double U=Friend ? Y:-Y;
            const double T=std::clamp(((X-31.)*15.+(U-73.)*15.-(Z-154.)*5.)/475.,0.,1.);
            L.Mic=std::min(L.Mic,std::sqrt(Sq(X-31.-15.*T)+Sq(U-73.-15.*T)+Sq(Z-154.+5.*T))-2.86);
            const double Rad=std::sqrt(Sq(X-46.)+Sq(U-88.));
            L.Rack=std::min(L.Rack,std::max(Rad-2.2,Z-149.));
            L.Tripod=std::min(L.Tripod,std::max(Rad-22.,Z-14.));
            if (Friend) continue;
            L.Tray=std::min(L.Tray,std::max({std::abs(X-44.8)-6.85,std::abs(U-101.)-11.,Z-Key.Z,107.-Z}));
            Contact=std::min(Contact,Sq(X-Key.X)+Sq(Y-Key.Y)+Sq(Z-Key.Z));
        }
        if (!Friend && V.Now==Phase::Till && V.T>=.84 && V.T<=.96)
        {
            L.Gap=std::max(L.Gap,std::sqrt(Contact));
            ++L.Contacts;
        }
        ++L.Count;
    }
    if (V.Now==Phase::Count && Acting::Meet(V,false,.185f)>.999f && Acting::Meet(V,true,0.f)>.999f)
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
    std::puts("hz,plan,poses,floor_cm,mic_cm,stand_cm,tray_cm,tripod_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,key_cm,eye_contact,cam_cm_s,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan:{3,1,2})
    {
        Limits L;
        auto N=SoloReview::Start(Plan);
        for (int I=0;I<SoloReview::Length*Hz;++I)
        {
            Visit(N,R,Hz,L,Head);
            SoloReview::Next(N,Plan,I*120/Hz,Hz);
        }
        assert(N.Solo.Ready() && N.Solo.Shared==(Plan!=1));
        std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.3f,%.2f,%.4f,%.4f,%.3f,%.4f,%.4f,%.2f,%d,%d\n",Hz,Plan,L.Count,
            L.Floor,L.Mic,L.Rack,L.Tray,L.Tripod,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Speed,L.Gap,L.Meet,L.Pan,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        assert(L.Talk[0] && L.Talk[1] && L.Look && L.Contacts);
        assert(L.Mic>0 && L.Rack>0 && L.Tray>-.01 && L.Tripod>0 && L.Floor>-.1);
        assert(L.LensSq>100 && L.Frame<1. && L.Insert<1. && L.Speed<4. && L.Gap<.05 && L.Meet>.94 && L.Pan<75.);
    }
}
