// №41. Позы двух исполнителей, контакты пэдов, микрофонов и столешницы.
#include "StarletCast.h"
#include "DuetReview.h"
#include "PosadkaDuetProps.h"

namespace
{
using namespace PosadkaDuet;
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
    Gap Desk,Pad[3],Mixer,Ground,All,Microphone,Stand;
    double Lens=1.e5,Frame=0.;
    int Talk[2]{},Count=0;
};

double Sdf(double A,double B,double C)
{
    const double D=std::max({A,B,C});
    if (D<=0.) return D;
    A=std::max(A,0.);B=std::max(B,0.);C=std::max(C,0.);
    return std::sqrt(A*A+B*B+C*C);
}

// Проверка размеров по вершинам, в том числе отдельно включаемых полос.
void Controls()
{
    const auto Mixer=Props::Console();
    const auto Strip=PosadkaProof::Props::Light();
    for (bool Friend:{false,true}) for (int I=0;I<3;++I)
    {
        Take V;
        V.Partner=Friend;
        const auto P=PiecePosition(V,Strip1+I);
        assert(P.X==44. && P.Y==Where(Friend).Y+8.*(I-1));
        double Button=0.,Knob=0.,Top=0.;
        for (const auto& K:Mixer.Vertices)
        {
            const auto [X,Y,Z]=K.Position;
            if (std::abs(Y-P.Y)>3.21) continue;
            if (std::abs(X-P.X)<2.96) Button=std::max(Button,double(Z));
            if (std::abs(X-49.18)<1.44) Knob=std::max(Knob,double(Z));
        }
        for (const auto& K:Strip.Vertices) Top=std::max(Top,P.Z+K.Position[2]);
        assert(std::abs(Button-102.13)<.001 && std::abs(Knob-102.995)<.001 && std::abs(Top-102.21)<.001);
    }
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
    if (C.Cut==(Friend ? 181:182) || C.Cut==183 || C.Cut==185 || C.Cut==187 || C.Cut==190) Focus(C,Model,B.data(),Friend,L);
    const auto M=Where(Friend);
    const bool Tap=Friend==V.Partner && V.Now==Phase::Start;
    for (const auto& K:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        const auto Sq=[](double D){return D*D;};
        L.Lens=std::min(L.Lens,Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z));
        L.Ground.Add(Z,X,Y,Z,V,Friend);
        if (Z<74. || X<5.) continue;
        L.Desk.Add(Sdf(std::abs(X-50.5)-24.5,std::abs(Y)-102.,std::abs(Z-98.)-2.),X,Y,Z,V,Friend);
        if (!Backstage(V))
        {
            const auto R2=Sq(X-36.)+Sq(std::abs(Y)-43.);
            // Корпус микрофона от X=26.86 до 45, включая кабельный ввод.
            L.Microphone.Add(Sdf(std::abs(X-35.93)-9.07,-3.,std::sqrt(Sq(std::abs(Y)-43.)+Sq(Z-145.))-2.65),X,Y,Z,V,Friend);
            L.Stand.Add(std::min(Sdf(std::sqrt(R2)-1.71,-1.71,std::abs(Z-122.5)-22.5),
                Sdf(std::sqrt(R2)-6.3,-1.,std::abs(Z-101.02)-1.)),X,Y,Z,V,Friend);
        }
        if (Z>130.) continue;
        const auto Box=[&](double A,double U,double H,double DX,double DY)
        {
            return Sdf(std::abs(X-A)-DX,std::abs(Y-U)-DY,Z-H);
        };
        double D=Box(45.,M.Y,101.47,7.,14.5);
        L.Mixer.Add(D,X,Y,Z,V,Friend);
        for (int I=0;I<3;++I)
        {
            const double U=M.Y+(I-1)*8.;
            double Pad=Box(44.,U,102.13,2.95,3.2);
            if (V.Partner==Friend && Show(V,Strip1+I))
                Pad=std::min(Pad,Box(44.+(X>44. ? 2.43:-2.43),U,102.21,.115,2.85));
            const bool Beat=V.Assist ? V.Hits>I && V.GestureIndex()==I && std::abs(V.T-V.Press[I]-.34)<.04:
                std::abs(V.T-Foley::CueMs(I)*.001)<.08;
            if (Tap && Beat)
                L.Pad[I].Add(Pad,X,Y,Z,V,Friend);
            const double Radius=std::sqrt(Sq(X-49.18)+Sq(Y-U));
            D=std::min({D,Pad,Sdf(Radius-1.43,-4.,Z-102.995)});
        }
        L.All.Add(D,X,Y,Z,V,Friend);
    }
    ++L.Count;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Controls();
    const Cast R(argv[1],argv[2]);
    for (int Hz:{30,60,120}) for (bool Partner:{false,true})
    {
        auto N=DuetReview::Start(2,Partner);
        auto& V=N.Showcase;
        V.Begin(DuetReview::Book(2),{2,false,0},Partner);
        const auto Wait=[&](int Count){for (int I=0;I<Count;++I) V.Advance(1./Hz,0,false);};
        Wait(32*Hz/10);V.Advance(1./Hz,0,true);assert(V.Now==Phase::Miss);
        V.Advance(1./Hz,2,false);Wait(23*Hz/10-1);assert(V.Now==Phase::Start && V.Assist);
        const auto Ready=V;
        for (bool Fast:{false,true})
        {
            Limits L;
            V=Ready;
            int Flashes=0;
            double Prev=0.;
            for (int I=0;I<3;++I)
            {
                if (!Fast) Wait(15*Hz);
                V.Advance(1./Hz,0,true);
                if (Fast && I<2) continue;
                for (int J=0;J<(Fast ? 3:1)*Hz && V.Now==Phase::Start;++J)
                {
                    const auto Light=Pulse(V);
                    if (Light>0. && Prev==0.) ++Flashes;
                    Prev=Light;
                    Visit(V,R,Partner,L);
                    Wait(1);
                }
            }
            assert(V.Now==Phase::Play && V.Passed && Flashes==3);
            for (const auto& Pad:L.Pad) assert(Pad.D<.2);
            assert(L.All.D>=0. && L.Desk.D>=0.);
        }
    }
    std::puts("hz,plan,utug,poses,counter_cm,pad1_cm,pad2_cm,pad3_cm,all_cm,mixer_cm,mic_cm,stand_cm,lens_cm,eye_frame,foot_cm,tsarev,utug_talk");
    for (int Hz:{30,60,120}) for (int Plan:{2,1,3,4,5,6}) for (bool Partner:{false,true})
    {
        Limits L;
        auto N=DuetReview::Start(Plan,Partner);
        for (int I=0;I<28*Hz;++I)
        {
            const auto& V=N.Showcase;
            for (bool Friend:{false,true}) Visit(V,R,Friend,L);
            DuetReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.3f,%d,%d\n",Hz,Plan,int(Partner),L.Count,
            L.Desk.D,L.Pad[0].D,L.Pad[1].D,L.Pad[2].D,L.All.D,L.Mixer.D,L.Microphone.D,L.Stand.D,std::sqrt(L.Lens),L.Frame,L.Ground.D,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        if (Plan==2 && Hz==30)
        {
            L.Desk.Report("desk");L.Mixer.Report("mixer");
            for (auto G:L.Pad) G.Report("pad");
            L.Microphone.Report("mic");L.Stand.Report("stand");L.All.Report("all");
        }
        assert(N.Showcase.Ready() && L.Count==56*Hz && L.Talk[0] && L.Talk[1]);
        assert(L.Ground.D>-.1 && L.Ground.D<1. && L.Lens>100. && L.Frame<1.);
        assert(L.Desk.D>=0. && L.Mixer.D>=0. && L.All.D>=0.);
        assert(L.Microphone.D>0. && L.Stand.D>0.);
        for (const auto& G:L.Pad)
        {
            if (Plan==1) assert(G.D==1.e4);
            else assert(G.Who==int(Partner) && G.D>=0. && G.D<.2);
        }
    }
}
