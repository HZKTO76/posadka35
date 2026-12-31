// №65. Поза, хват телефона и проекции на сетках P35H с артикуляцией.
#include "StarletCast.h"
#include "HeirReview.h"

namespace
{
using namespace PosadkaHeir;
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
};

struct Limits
{
    double Floor=100.,Rail=100.,LensSq=1.e6,Near=1.e6,Frame=0.,Speed=0.,Gap[2]{},Insert=0.,Meet=1.,Pan=0.;
    Vec Last[2][2]{},Eye{};
    int Count=0,Talk[2]{},Look=0,Previous=0;
};
double Sq(double V){return V*V;}
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,int Hz,Limits& L,Expression* Heads)
{
    const auto& V=N.Heir;
    const auto C=PosadkaStarlet::Camera(N);
    const Lens View(C);
    if (L.Previous==C.Cut) L.Pan=std::max(L.Pan,double(std::sqrt((L.Eye+View.Eye*(-1)).Size2())*Hz));
    L.Eye=View.Eye;L.Previous=C.Cut;
    const auto PhonePose=Acting::Receiver(V);
    if (Display(V))
    {
        for (double Y:{-1.6,1.6}) for (double Z:{4.0,8.86})
        {
            const auto A=Device(V,{-.98,Y,Z});
            L.Insert=std::max(L.Insert,View.Project({float(A.X),float(A.Y),float(A.Z)}));
        }
    }
    if (C.Cut==477)
    {
        for (float Y:{-4.4f,4.4f}) for (float Z:{-2.59f,2.66f})
        {
            const auto P=PhonePose.Point(-.42f,Y,Z).UE(100)+Vec{float(Mate.X),float(Mate.Y),0};
            L.Insert=std::max(L.Insert,View.Project(P));
        }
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
        assert(F.Smile==0.f);
        const auto M=Friend ? PosadkaStarlet::Partner(N):PosadkaStarlet::Writer(N);
        const Vec Position{M.X,M.Y,M.Z};
        const auto H=Get(B.data(),4);
        Eyes[Friend]=H.Point((Model.Centers[0]+Model.Centers[1])*.5f).UE(100)+Position;
        Gaze[Friend]=H.Rotate((Get(B.data(),25).Rotate({0,0,1})+Get(B.data(),26).Rotate({0,0,1})).Unit()).UE();
        const int K=C.Cut;
        const bool Two=K==463 || K==468 || K==469 || K==473 || K==478 || K==479;
        if (Two || (K==476 && Friend) || ((K==465 || K==470 || K==472 || K==474) && Acting::Speaking(V,Friend)))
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
        double Held[]={1.e4,1.e4};
        auto& E=Heads[Friend];
        E.Cheeks.Apply(E.Head,F.Smile,F.Tension,F.Jaw,F.Round);
        const PosadkaRig::Section* Parts[]{&Model.Parts[PosadkaRig::Body],&E.Head};
        for (const auto* Part:Parts) for (const auto& Joint:Part->Rest)
        {
            const auto P=PosadkaRig::Bone(B.data(),Joint).Point(Joint.P).UE(100)+Position;
            const double X=P.X,Y=P.Y,Z=P.Z;
            L.LensSq=std::min(L.LensSq,Sq(X-C.Eye.X)+Sq(Y-C.Eye.Y)+Sq(Z-C.Eye.Z));
            // На вставке с телефоном объектив между экраном и лицом.
            // Подбородок за спиной камеры не попадает в ближнюю плоскость.
            const auto Rho=P+View.Eye*(-1);
            const double Depth=Rho.Dot(View.Axis);
            if (Depth>0. && std::abs(Rho.Dot(View.Across))<=Depth*View.Scale &&
                2.39*std::abs(Rho.Dot(View.Up))<=Depth*View.Scale) L.Near=std::min(L.Near,Depth);
            L.Floor=std::min(L.Floor,Z);
            L.Rail=std::min(L.Rail,Y+64.);
            if (!Friend || X<Mate.X+13. || Z<99. || Z>146.) continue;
            const auto W=P+Position*(-1)+PhonePose.Centre.UE(-100);
            const double U=W.Dot(PhonePose.Right.UE());
            const double D=W.Dot(PhonePose.Forward.UE()),Height=W.Dot(PhonePose.Up.UE());
            const double Distance=Sq(std::max(0.,std::abs(U)-7.5))+Sq(std::max(0.,std::abs(Height)-3.65))+
                Sq(std::max(0.,std::abs(D)-.425));
            Held[U>0]=std::min(Held[U>0],Distance);
            if (C.Cut==477 && D<-.443)
            {
                const Vec Axis=PhonePose.Forward.UE();
                const auto Screen=PhonePose.Point(-.42,0.,0.).UE(100)+Position;
                const auto Ray=P+View.Eye*(-1);
                if (Ray.Dot(Axis)>9.f)
                {
                    const Vec On=View.Eye+Ray*((Screen+View.Eye*(-1)).Dot(Axis)/Ray.Dot(Axis))+Screen*(-1);
                    const double Along=On.Dot(PhonePose.Right.UE()),Rise=On.Dot(PhonePose.Up.UE());
                    assert(std::abs(Along)>2.13 || Rise< -1.12 || Rise>1.39);
                }
            }
        }
        if (Friend) for (int I:{0,1}) L.Gap[I]=std::max(L.Gap[I],std::sqrt(Held[I]));
        ++L.Count;
    }
    if (V.Now==Phase::Found && Acting::MeetEyes(V,false,.185f)>.999f && Acting::MeetEyes(V,true,0.f)>.999f)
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
    std::puts("hz,plan,poses,floor_cm,rail_cm,lens_cm,visible_cm,eye_frame,insert_frame,wrist_m_s,left_cm,right_cm,eye_contact,cam_cm_s,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan:{3,1,2})
    {
        Limits L;
        auto N=HeirReview::Start(Plan);
        for (int I=0;I<HeirReview::Length*Hz;++I)
        {
            Visit(N,R,Hz,L,Head);
            HeirReview::Next(N,Plan,I*120/Hz,Hz);
        }
        assert(N.Heir.Ready() && N.Heir.Heard);
        std::printf("%d,%d,%d,%.3f,%.3f,%.2f,%.2f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%.2f,%d,%d\n",Hz,Plan,L.Count,
            L.Floor,L.Rail,std::sqrt(L.LensSq),L.Near,L.Frame,L.Insert,L.Speed,L.Gap[0],L.Gap[1],L.Meet,L.Pan,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        assert(L.Talk[0] && L.Talk[1] && L.Look);
        assert(L.Rail>5. && L.Floor>-.1);
        assert(L.LensSq>25. && L.Near>10. && L.Frame<1. && L.Insert<1. && L.Speed<4. && L.Gap[0]<.3 && L.Gap[1]<.3 && L.Meet>.94 && L.Pan<120.);
    }
}
