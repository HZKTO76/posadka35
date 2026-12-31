// №48. Риги P35H и анимации P35G. Сравнение обеих расстановок микрофонов.
#include "StarletCast.h"
#include "PosadkaOpenAirStage.h"

namespace
{
using namespace PosadkaOpenAir;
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
struct Limits
{
    double Floor=100.,Mic=100.,Rack=100.,Tray=100.,Tripod=100.,Lens=1.e5,Frame=0.,Speed=0.;
    double Clap=100.,Open=0.,Lift[2]{};
    Vec Last[2][2]{};
    int Count=0,Talk[2]{},Contacts=0;
};
void View(const Shot& C,const PosadkaRig::Model& Rig,const float* Bones,bool Friend,Limits& L)
{
    assert(C.Cut>=240 && C.Cut<=255);
    if (C.Cut==241 && !Friend) return;
    if ((C.Cut==242 || C.Cut==248) && Friend) return;
    const Vec Eye{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
    const Vec Axis=(Aim+Eye*(-1)).Unit(),Right=Vec{-Axis.Y,Axis.X,0}.Unit();
    const Vec Up=PosadkaReunion::Gesture::Cross(Right,Axis);
    const auto M=Where(Friend);
    const auto Head=Get(Bones,4);
    for (auto P:Rig.Centers)
    {
        const auto R=Head.Point(P).UE(100)+Vec{M.X,M.Y,M.Z}+Eye*(-1);
        const double D=R.Dot(Axis)*std::tan(C.Fov*.00872664626);
        assert(D>0.);
        L.Frame=std::max(L.Frame,std::max(double(std::abs(R.Dot(Right))),2.39*std::abs(R.Dot(Up)))/D);
    }
}

double Sq(double V){return V*V;}
void Visit(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,bool Friend,int Hz,Limits& L,Expression& E)
{
    const auto& V=N.Concert;
    const auto& Model=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const auto F=PosadkaStarlet::Face(N,Friend);
    const float Blink=PosadkaStarlet::Pose(N,Friend,R.Gait,Model,B.data());
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (float K:B) assert(std::isfinite(K));
    if (F.Jaw>.01f)
    {
        assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
        ++L.Talk[Friend];
    }
    if ((V.Now==Phase::Review && V.T>=2.) || V.Now==Phase::Choose || V.Decision()) assert(F==PosadkaFace::Cue{});
    if (V.Now==Phase::Drop && std::abs(V.T-1.)<.0001)
    {
        const float Sign=Friend ? -1.f:1.f;
        const auto Gaze=Get(B.data(),4).Rotate({0,0,1}).UE();
        assert(Sign*F.Glance>.7f && Sign*Gaze.Y>.6f);
    }
    const auto C=PosadkaStarlet::Camera(N);
    View(C,Model,B.data(),Friend,L);
    for (int I=0;I<2;++I)
    {
        const auto Hand=Get(B.data(),I ? 11:7).Point({I ? -.1803f:.1803f,.838f,-.005f});
        auto& Prev=L.Last[Friend][I];
        if (V.T+1.e-6>=1./Hz && Prev.Y>0)
        {
            const double Speed=std::sqrt((Hand+Prev*(-1)).Size2())*Hz;
            if (Speed>4. && Speed>L.Speed) std::fprintf(stderr,"speed %.2f phase %d t %.4f friend %d side %d\n",Speed,int(V.Now),V.T,int(Friend),I);
            L.Speed=std::max(L.Speed,Speed);
        }
        Prev=Hand;
        if (Friend && V.Single && V.Now==Phase::Play && V.Part()%2)
            L.Lift[I]=std::max(L.Lift[I],double(Hand.Y));
    }
    const auto M=Friend ? PosadkaStarlet::Partner(N):PosadkaStarlet::Writer(N);
    assert(M.Y==Where(Friend).Y && !M.X && !M.Z && !M.Yaw);
    const auto Eye=C.Eye;
    const bool Clap=Friend && V.Single && V.Now==Phase::Answer && V.Pick==1;
    double A=-1.e5,D=1.e5;
    E.Cheeks.Apply(E.Head,F.Smile,F.Tension,F.Jaw,F.Round);
    const PosadkaRig::Section* Parts[]{&Model.Parts[PosadkaRig::Body],&E.Head};
    for (const auto* Part:Parts)
    for (const auto& K:Part->Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        L.Lens=std::min(L.Lens,Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z));
        L.Floor=std::min(L.Floor,Z);
        if (Clap && K.P.Y<.84f && K.P.Y>.58f && X>23.)
        {
            if (K.P.X>0.f) A=std::max(A,Y);
            else D=std::min(D,Y);
        }
        if ((V.Single && Friend) || X<0.) continue;
        // Капсюль и рукоять внутри капсулы, основание и телескоп внутри цилиндров.
        const double U=Friend ? Y:-Y;
        const double T=std::clamp(((X-31.)*15.+(U-73.)*15.-(Z-154.)*5.)/475.,0.,1.);
        const double Gap=std::sqrt(Sq(X-31.-15.*T)+Sq(U-73.-15.*T)+Sq(Z-154.+5.*T))-2.86;
        if (Gap<L.Mic && Gap<.7) std::fprintf(stderr,"gap %.3f at %.4f phase %d, utug %d\n",Gap,V.T,int(V.Now),int(Friend));
        L.Mic=std::min(L.Mic,Gap);
        const double Rad=std::sqrt(Sq(X-46.)+Sq(U-88.));
        L.Rack=std::min(L.Rack,std::max(Rad-2.2,Z-149.));
        L.Tripod=std::min(L.Tripod,std::max(Rad-22.,Z-14.));
        if (!Friend) L.Tray=std::min(L.Tray,std::max({std::abs(X-47.)-6.,std::abs(U-97.)-6.5,std::abs(Z-108.)-3.}));
    }
    if (Clap)
    {
        L.Clap=std::min(L.Clap,D-A);
        if (std::abs(Bar(V)-1.f)<.0001f)
        {
            assert(D-A>=0. && D-A<.2);
            ++L.Contacts;
        }
        if (std::abs(Bar(V)-.7f)<.0001f) {assert(D-A<50.);L.Open=std::max(L.Open,D-A);}
    }
    ++L.Count;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    Expression Head[2]{{R.Writer,false},{R.Pilot,true}};
    std::puts("hz,single,pick,poses,floor_cm,mic_cm,stand_cm,tray_cm,tripod_cm,lens_cm,eye_frame,wrist_m_s,clap_cm,tsarev,utug");
    for (int Hz:{30,60,120}) for (bool Single:{false,true}) for (int Pick:{1,2})
    {
        Limits L;
        // Первую попытку намеренно пропускаем, вторую играет Утюг.
        PosadkaStarlet::Night N;
        N.Number=48;N.Now=PosadkaStarlet::Step::Bed;
        auto& V=N.Concert;
        V.Now=Phase::Entrance;V.Single=Single;V.Coin=Pick==2;
        bool Missed=false;
        for (int I=0;I<42*Hz;++I)
        {
            for (bool Friend:{false,true}) Visit(N,R,Friend,Hz,L,Head[Friend]);
            if (V.Ready() && V.T>=2.) break;
            const bool Again=V.Now==Phase::Miss && V.T+1.e-6>=2.;
            if (Again) Missed=true;
            const int Key=V.Now==Phase::Choose || V.Decision() ? Pick:Again ? 1:0;
            V.Advance(1./Hz,Key,false);
            N.Clock=V.Clock;N.T=V.T;
        }
        assert(V.Ready() && Missed && V.Passed && V.Hits==3);
        std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.4f,%.2f,%.3f,%d,%d\n",Hz,int(Single),Pick,L.Count,
            L.Floor,L.Mic,L.Rack,L.Tray,L.Tripod,std::sqrt(L.Lens),L.Frame,L.Speed,L.Contacts ? L.Clap:-1.,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        assert(L.Talk[0] && L.Talk[1]);
        assert(!Single || (L.Lift[0]>1.61 && L.Lift[1]>1.61));
        assert(L.Mic>0 && L.Rack>0 && L.Tray>0 && L.Tripod>0 && L.Floor>-.1);
        assert(L.Lens>100 && L.Frame<1. && L.Speed<4.);
        if (Single && Pick==1) assert(L.Contacts==4 && L.Clap>0. && L.Open>20.);
        else assert(L.Contacts==0);
    }
}
