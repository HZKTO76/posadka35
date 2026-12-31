// №66. Поза, хват переноски и проекции на сетках P35H с артикуляцией.
#include "StarletCast.h"
#include "ScoreReview.h"

namespace
{
using namespace PosadkaScore;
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
    double Floor=100.,Desk=100.,Near=1.e6,Frame=0.,Speed=0.,Grip[2]{},Insert=0.,Pan=0.,Clear=100.;
    Vec Last[2]{},Eye{};
    int Count=0,Talk=0,Held=0,Previous=0;
};
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,int Hz,Limits& L,Expression& E)
{
    const auto& V=N.Score;
    const auto C=PosadkaStarlet::Camera(N);
    const Lens View(C);
    if (L.Previous==C.Cut) L.Pan=std::max(L.Pan,double(std::sqrt((L.Eye+View.Eye*(-1)).Size2())*Hz));
    L.Eye=View.Eye;L.Previous=C.Cut;
    const auto Project=[&](double X,double Y,double Z)
    {
        L.Insert=std::max(L.Insert,View.Project({float(X),float(Y),float(Z)}));
    };
    const int K=C.Cut;
    const bool Weld=K==489 || K==490 || K==492;
    const bool Tag=K==485 || K==487 || K==497;
    const bool Call=K==499 || K==501 || K==503;
    if (Tag)
    {
        const double A=Yaw(V,Pass)*.0174532925199433;
        for (double X:{-3.86,3.86}) for (double Y:{-7.11,7.11})
            Project(Ticket.X+X*std::cos(A)-Y*std::sin(A),Ticket.Y+X*std::sin(A)+Y*std::cos(A),96.21);
    }
    if (Weld) for (double X:{-2.85,2.85}) for (double Y:{-.83,1.37}) Project(Joint.X+X,Joint.Y+Y,100.94);
    if (Call) for (double X:{-1.6,2.86}) for (double Y:{-2.87,2.87}) Project(Cell.X+X,Cell.Y+Y,96.86);
    const auto& Model=R.Pilot;
    StarletReview::Bones B{};
    assert(!PosadkaStarlet::ShowWriter(N));
    const auto F=PosadkaStarlet::Face(N,true);
    const float Blink=PosadkaStarlet::Pose(N,true,R.Gait,Model,B.data());
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1. && F.Tension<=1.);
    for (float X:B) assert(std::isfinite(X));
    if (F.Jaw>.01f)
    {
        assert(Acting::Speaking(V));
        ++L.Talk;
    }
    assert(F.Smile==0.f);
    const auto M=PosadkaStarlet::Partner(N);
    const Vec Position{M.X,M.Y,M.Z};
    const auto H=Get(B.data(),4);
    if (K<=482 || K==486 || K==491 || (K>=494 && K<=496) || K==498 || K==500 || K==502 || K>=504)
        for (auto Q:Model.Centers) L.Frame=std::max(L.Frame,View.Project(H.Point(Q).UE(100)+Position));
    for (int I=0;I<2;++I)
    {
        const float X=I ? -.1803f:.1803f;
        const auto Shoulder=Get(B.data(),2).Point({X,1.383f,-.005f});
        const auto Elbow=Get(B.data(),I ? 10:6).Point({X,1.093f,-.005f});
        const auto Hand=Get(B.data(),I ? 11:7).Point({X,.838f,-.005f});
        assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
        assert(std::abs((Hand+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
        auto& Prev=L.Last[I];
        if (Prev.Y>0.f)
        {
            const double Current=std::sqrt((Hand+Prev*(-1)).Size2())*Hz;
            if (Current>L.Speed && Current>4.) std::fprintf(stderr,"speed %.2f phase %d t %.4f side %d\n",Current,int(V.Now),V.T,I);
            L.Speed=std::max(L.Speed,Current);
        }
        Prev=Hand;
    }
    const auto Grip=Handle(V);
    const auto Angle=Yaw(V,Cage)*.0174532925199433;
    const double Co=std::cos(Angle),Si=std::sin(Angle);
    const bool Held=Acting::Hold(V)>=1.f;
    double Gap[]={1.e4,1.e4};
    E.Cheeks.Apply(E.Head,F.Smile,F.Tension,F.Jaw,F.Round);
    const PosadkaRig::Section* Parts[]{&Model.Parts[PosadkaRig::Body],&E.Head};
    for (const auto* Part:Parts) for (const auto& Bone:Part->Rest)
    {
        const auto P=PosadkaRig::Bone(B.data(),Bone).Point(Bone.P).UE(100)+Position;
        const double X=P.X,Y=P.Y,Z=P.Z;
        const auto Rho=P+View.Eye*(-1);
        const double Depth=Rho.Dot(View.Axis);
        if (Depth>0. && std::abs(Rho.Dot(View.Across))<=Depth*View.Scale &&
            2.39*std::abs(Rho.Dot(View.Up))<=Depth*View.Scale)
        {
            L.Near=std::min(L.Near,Depth);
            if (Weld || Tag || Call) L.Clear=std::min(L.Clear,Depth);
        }
        L.Floor=std::min(L.Floor,Z);
        if (X>34. && std::abs(Y)<125.) L.Desk=std::min(L.Desk,Z-96.);
        if (!Held || (Bone.Joint[0]!=21 && Bone.Joint[0]!=23)) continue;
        // Положение относительно цилиндрической ручки. Один замер для
        // пальцев, другой для большого пальца на противоположной стороне.
        const double A=(X-Grip.X)*Co+(Y-Grip.Y)*Si;
        const double D=-(X-Grip.X)*Si+(Y-Grip.Y)*Co;
        const int J=Bone.Joint[0]==23;
        if (A< -8.47 || A>5.38 || (J ? D>=0.:D<=0.)) continue;
        const int Rib=std::clamp(int(std::round((A+8.26)/.61)),0,22);
        const double Radius=Rib<6 ? 2.86-.018*Rib:2.28-.004*Rib;
        Gap[J]=std::min(Gap[J],std::hypot(D,Z-Grip.Z)-Radius);
    }
    if (Held)
    {
        for (int I:{0,1}) L.Grip[I]=std::max(L.Grip[I],std::abs(Gap[I]));
        ++L.Held;
    }
    ++L.Count;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    Expression Head{R.Pilot,true};
    std::puts("hz,plan,poses,floor_cm,desk_cm,visible_cm,inserts_cm,eye_frame,insert_frame,wrist_m_s,finger_cm,thumb_cm,cam_cm_s,utug,grips");
    for (int Hz:{30,60,120}) for (int Plan:{1,2})
    {
        Limits L;
        auto N=ScoreReview::Start(Plan);
        for (int I=0;I<ScoreReview::Length*Hz;++I)
        {
            Visit(N,R,Hz,L,Head);
            ScoreReview::Next(N,Plan,I*120/Hz,Hz);
        }
        assert(N.Score.Ready() && N.Score.Pick==Plan);
        std::printf("%d,%d,%d,%.3f,%.3f,%.2f,%.2f,%.4f,%.4f,%.3f,%.4f,%.4f,%.2f,%d,%d\n",Hz,Plan,L.Count,
            L.Floor,L.Desk,L.Near,L.Clear,L.Frame,L.Insert,L.Speed,L.Grip[0],L.Grip[1],L.Pan,L.Talk,L.Held);
        std::fflush(stdout);
        assert(L.Talk && L.Held>5*Hz);
        assert(L.Desk>0. && L.Floor>-.1 && L.Clear>35.);
        assert(L.Near>10. && L.Frame<1. && L.Insert<1. && L.Speed<4. && L.Grip[0]<.3 && L.Grip[1]<.3 && L.Pan<120.);
    }
}
