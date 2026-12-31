// №44. Контакт со стальной площадкой и видимость глаз обоих друзей.
#include "StarletCast.h"
#include "LatchReview.h"
#include "PosadkaLatchSet.h"

namespace
{
using namespace PosadkaLatch;
using StarletReview::Cast;
struct Gap
{
    double D=1.e4,X=0.,Y=0.,Z=0.,At=0.;
    int State=0,Who=0;
    void Add(double R,double A,double B,double C,const Take& V,bool Friend)
    {
        if (D>R) *this={R,A,B,C,V.T,int(V.Now),int(Friend)};
    }
    void Report(const char* Name) const
    {
        std::fprintf(stderr,"%s %.4f at %.3f %.3f %.3f, T %.4f, phase %d, utug %d\n",Name,D,X,Y,Z,At,State,Who);
    }
};
struct Limits
{
    Gap Desk,Pad[2],Ground,All,TrayGap;
    double Lens=1.e5,Frame=0.;int NearCut=0;
    int Talk[2]{},Count=0;
};

double Sdf(double A,double B,double C)
{
    const double D=std::max({A,B,C});
    if (D<=0.) return D;
    A=std::max(A,0.);B=std::max(B,0.);C=std::max(C,0.);
    return std::sqrt(A*A+B*B+C*C);
}

void Focus(const Shot& C,const PosadkaRig::Model& Rig,const float* Bones,bool Friend,Limits& L)
{
    using PosadkaRig::Vec;
    const Vec Eye{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
    const Vec Axis=(Aim+Eye*(-1)).Unit(),Right=Vec{-Axis.Y,Axis.X,0}.Unit();
    const Vec Up{-Right.Y*Axis.Z,Right.X*Axis.Z,Right.Y*Axis.X-Right.X*Axis.Y};
    const auto M=Where(Friend);
    const auto Head=PosadkaReunion::Gesture::Get(Bones,4);
    for (auto P:Rig.Centers)
    {
        const auto R=Head.Point(P).UE(100)+Vec{M.X,M.Y,M.Z}+Eye*(-1);
        const double D=R.Dot(Axis)*std::tan(C.Fov*.00872664626);
        assert(D>0.);
        L.Frame=std::max(L.Frame,std::max(double(std::abs(R.Dot(Right))),2.39*std::abs(R.Dot(Up)))/D);
    }
}

void Visit(const Take& V,const Cast& R,bool Friend,Limits& L)
{
    const auto& Model=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const auto F=Face(V,Friend);
    const float Blink=Pose(V,Friend,R.Gait,Model,B.data());
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (float K:B) assert(std::isfinite(K));
    if (F.Jaw>.01f)
    {
        assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
        L.Talk[Friend]++;
    }
    if (V.Now==Phase::Review || V.Now==Phase::Choose) assert(!F.Jaw && !F.Smile);
    const auto C=Camera(V);
    const auto Eye=C.Eye;
    if (C.Cut==(Friend ? 214:215) || C.Cut==217) Focus(C,Model,B.data(),Friend,L);
    const auto M=Where(Friend);
    const bool Tap=Friend && (V.Now==Phase::First || V.Now==Phase::Second);
    for (const auto& K:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        const auto Sq=[](double D){return D*D;};
        const double Radius2=Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z);
        if (Radius2<L.Lens) {L.Lens=Radius2;L.NearCut=C.Cut;}
        L.Ground.Add(Z,X,Y,Z,V,Friend);
        if (Z<74. || X<5.) continue;
        if (!Friend) continue;
        L.Desk.Add(Sdf(std::abs(X-45.6)-15.4,std::abs(Y-58.5)-40.3,Z-100.916),X,Y,Z,V,Friend);
        const auto Item=PiecePosition(V,Tray);
        L.TrayGap.Add(Sdf(std::abs(X-Item.X)-11.,std::abs(Y-80.)-11.,Z-105.),X,Y,Z,V,Friend);
        const double D=Sdf(std::hypot(X-44.,Y-55.)-5.4,-1.,Z-102.18);
        if (Tap && std::abs(V.T-.15)<.021) L.Pad[V.Now==Phase::Second].Add(D,X,Y,Z,V,Friend);
        L.All.Add(D,X,Y,Z,V,Friend);
    }
    ++L.Count;
}
}
int main(int argc,char** argv)
{
    if (argc<3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,desk_cm,tap1_cm,tap2_cm,plate_cm,tray_cm,lens_cm,frame,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        auto N=LatchReview::Start(Plan);
        Limits L;
        for (int I=0;I<28*Hz;++I)
        {
            for (bool Friend:{false,true}) Visit(N.Knock,R,Friend,L);
            LatchReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        std::fprintf(stderr,"Nearest cut %d\n",L.NearCut);L.Desk.Report("desk");L.TrayGap.Report("tray");L.All.Report("plate");
        if (Plan==1) for (const auto& P:L.Pad) P.Report("contact");
        std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%d,%d\n",
            Hz,Plan,L.Count,L.Desk.D,Plan==1 ? L.Pad[0].D:-1.,Plan==1 ? L.Pad[1].D:-1.,L.All.D,L.TrayGap.D,
            std::sqrt(L.Lens),L.Frame,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        assert(N.Knock.Ready() && L.Ground.D>-.1 && L.Talk[0] && L.Talk[1]);
        assert(L.Lens>=100. && L.Frame<.98 && L.TrayGap.D>0. && L.Desk.D>0. && L.All.D>=0.);
        if (Plan==1) for (const auto& P:L.Pad) assert(P.D<.25);
    }
}
