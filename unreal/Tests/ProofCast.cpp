// №40. Проверки на реальной поверхности тел P35H в сантиметрах UE.
#include "StarletCast.h"
#include "ProofReview.h"
#include "PosadkaProofProps.h"

namespace
{
using namespace PosadkaProof;
using StarletReview::Cast;
struct Gap
{
    double D=1.e4,X=0.,Y=0.,Z=0.,At=0.;
    int Clip=0,Who=0;
    void Add(double R,double A,double B,double C,const Take& V,bool Friend)
    {
        if (D>R) *this={R,A,B,C,V.T,V.Clip,int(Friend)};
    }
    void Report(const char* Name) const
    {
        std::fprintf(stderr,"%s %.4f at %.3f %.3f %.3f, T %.4f, index %d, utug %d\n",Name,D,X,Y,Z,At,Clip,Who);
    }
};
struct Limits
{
    Gap Desk,Pad[3],Fader,Console,Ground,All,Knob;
    double Lens=1.e5;
    int Talk[2]{},Count=0;
};

// Координаты кожи берутся после IK. Для боковин и фасок используем
// консервативные габариты, для рабочих поверхностей проверяем
// фактическую высоту пэдов, рукоятки и штриха по вершинам пульта.
void Controls()
{
    auto Mixer=Props::Mixer();
    Props::Grip(Mixer,-35.);
    const auto Pad=Props::Light();
    const double H=PiecePosition({},Console).Z;
    assert(std::abs(H-100.04)<1.e-5);
    for (int I=-1;I<=1;++I)
    {
        const auto Glow=PiecePosition({},Pad2+I);
        assert(Glow.X==-5. && Glow.Y==36.+8.*I);
        double Top=0.,Frame=0.,Ink=0.,Body=0.;
        for (const auto& K:Mixer.Vertices)
        {
            const auto [X,Y,Z]=K.Position;
            if (X<-2. && X>-8. && std::abs(Y-Glow.Y)<3.21) Top=std::max(Top,H+Z);
            if (X<-3. && X>-7. && std::abs(Y+35.-I*6.94)<.76)
            {
                if (Z>2.431) Ink=std::max(Ink,H+Z);
                else Body=std::max(Body,H+Z);
            }
        }
        for (const auto& K:Pad.Vertices) Frame=std::max(Frame,Glow.Z+K.Position[2]);
        assert(std::abs(Top-102.13)<.001 && std::abs(Frame-102.21)<.001);
        assert(std::abs(Ink-102.565)<.001 && std::abs(Body-102.47)<.001);
    }
}

// Евклидово расстояние до верхней плоскости и боковых граней.
double Sdf(double A,double B,double C)
{
    const double D=std::max({A,B,C});
    if (D<=0.) return D;
    A=std::max(A,0.);B=std::max(B,0.);C=std::max(C,0.);
    return std::sqrt(A*A+B*B+C*C);
}

void Visit(const Take& V,const Cast& R,bool Friend,Limits& L)
{
    const auto& Model=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const auto F=Face(V,Friend);
    const float Blink=Pose(V,Friend,R.Gait,Model,B.data());
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (float X:B) assert(std::isfinite(X));
    if (F.Jaw>.01f)
    {
        assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
        L.Talk[Friend]++;
    }
    if (V.Now==Phase::Review) assert(!F.Jaw && !F.Smile);
    const auto Eye=Camera(V).Eye;
    const auto M=Where(Friend);
    const bool Tap=Friend && V.Now==Phase::Play && V.T>=.316 && V.T<=.437;
    const bool Slide=!Friend && V.Now==Phase::Lock && V.T>=.527 && V.T<=1.185;
    for (const auto& K:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        const auto Sq=[](double D){return D*D;};
        L.Lens=std::min(L.Lens,Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z));
        L.Ground.Add(Z,X,Y,Z,V,Friend);
        if (Z<74. || X<-39.) continue;
        const auto Box=[&](double A,double U,double H,double DX,double DY)
        {
            return Sdf(std::abs(X-A)-DX,std::abs(Y-U)-DY,Z-H);
        };
        L.Desk.Add(Sdf(std::abs(X-13.)-36.,std::abs(Y)-82.,std::abs(Z-97.35)-2.65),X,Y,Z,V,Friend);
        if (X<-22. || Z>125. || std::abs(Y)>55.) continue;
        L.Console.Add(Box(1.,0.,103.35,13.5,23.),X,Y,Z,V,Friend);
        if (std::abs(Y)<20.) continue;
        const bool Player=Y>0.;
        double D=Box(-4.,Player ? 36.:-35.,101.47,6.5,Player ? 12.:10.);
        for (int I=-1;I<=1;++I)
        {
            const double U=Player ? 36.+I*8.: -35.+I*6.;
            const double Radius=std::hypot(X-.18,Y-U);
            const double Cap=std::min({Sdf(Radius-1.43,-4.,Z-101.65),
                Sdf(Radius-1.37,-4.,Z-102.95),Box(.5,U,102.995,.355,.065)});
            L.Knob.Add(Cap,X,Y,Z,V,Friend);
            D=std::min(D,Cap);
            if (Player)
            {
                double Pad=Box(-5.,U,102.13,2.95,3.2);
                if (Show(V,Pad1+I+1))
                    Pad=std::min(Pad,Box(-5.+(X>-5. ? 2.43:-2.43),U,102.21,.115,2.85));
                if (Tap && V.Clip==2+I) L.Pad[V.Clip-1].Add(Pad,X,Y,Z,V,Friend);
                D=std::min(D,Pad);
            }
            else
            {
                const double Handle=U+(I==0 ? Jog(V):I*.94);
                const double GapToHandle=std::min(Box(-5.,Handle,102.47,1.1,.755),
                    Box(-5.,Handle,102.565,1.,.06));
                if (Slide && I==0) L.Fader.Add(GapToHandle,X,Y,Z,V,Friend);
                D=std::min(D,GapToHandle);
            }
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
    std::puts("hz,plan,poses,counter_cm,pad1_cm,pad2_cm,pad3_cm,fader_cm,all_cm,knob_cm,mixer_cm,lens_cm,foot_cm,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        Limits L;
        auto N=ProofReview::Start(Plan);
        for (int I=0;I<32*Hz;++I)
        {
            const auto& V=N.Proof;
            for (bool Friend:{false,true}) Visit(V,R,Friend,L);
            ProofReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d\n",Hz,Plan,L.Count,
            L.Desk.D,L.Pad[0].D,L.Pad[1].D,L.Pad[2].D,L.Fader.D,L.All.D,L.Knob.D,L.Console.D,std::sqrt(L.Lens),L.Ground.D,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        if (Plan==1 && Hz==30)
        {
            L.Desk.Report("desk");L.Console.Report("mixer");
            for (auto G:L.Pad) G.Report("pad");
            L.Fader.Report("fader");L.All.Report("all");L.Knob.Report("knobs");
        }
        assert(N.Proof.Ready() && L.Count==64*Hz && L.Talk[0] && L.Talk[1]);
        assert(L.Desk.D>=0. && L.Console.D>=0. && L.All.D>=0.);
        assert(L.Knob.D>=0. && L.Ground.D>-.1 && L.Ground.D<1. && L.Lens>100.);
        for (const auto& G:L.Pad) assert(G.Who==1 && G.D>=0. && G.D<.2);
        assert(!L.Fader.Who && L.Fader.D>=0. && L.Fader.D<.2);
    }
}
