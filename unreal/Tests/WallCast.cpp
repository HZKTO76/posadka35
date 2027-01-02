// №43. Положение кисти у трёх клавиш и видимость глаз обоих друзей.
#include "StarletCast.h"
#include "WallReview.h"
#include "PosadkaWallProps.h"

namespace
{
using namespace PosadkaWall;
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
    Gap Desk,Pad[3],Mixer,Ground,All,Phones;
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
    const auto Mixer=Props::Desk();
    const auto Strip=PosadkaProof::Props::Light();
    for (int I=0;I<3;++I)
    {
        Take V;
        const auto P=PiecePosition(V,Pad1+I);
        assert(P.X==44. && P.Y==Where(false).Y+8.*(I-1));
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
    if (V.Now==Phase::Review || V.Now==Phase::Choose || V.Now==Phase::Preview) assert(!F.Jaw && !F.Smile);
    const auto C=Camera(V);
    const auto Eye=C.Eye;
    if (C.Cut==(Friend ? 204:205) || C.Cut==206 || C.Cut==212 || C.Cut==213) Focus(C,Model,B.data(),Friend,L);
    const auto M=Where(Friend);
    const bool Tap=!Friend && V.Listening() && V.Hit;
    for (const auto& K:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        const auto Sq=[](double D){return D*D;};
        L.Lens=std::min(L.Lens,Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z));
        L.Ground.Add(Z,X,Y,Z,V,Friend);
        if (Z<74. || X<5.) continue;
        L.Desk.Add(Sdf(std::abs(X-50.5)-24.5,std::abs(Y+47.)-60.5,std::abs(Z-98.)-2.),X,Y,Z,V,Friend);
        if (Z>130.) continue;
        for (double Center:{-28.,6.}) L.Phones.Add(Sdf(std::abs(X-44.)-4.1,std::abs(Y-Center)-7.8,Z-101.17),X,Y,Z,V,Friend);
        if (Friend) continue;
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
            if (Show(V,Pad1+I))
                Pad=std::min(Pad,Box(44.+(X>44. ? 2.43:-2.43),U,102.21,.115,2.85));
            const bool Beat=V.Channel==I+1 && std::abs(V.T-V.Pressed-.34)<.04;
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
    if (argc<3) return 2;
    Controls();
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,desk_cm,pad1_cm,pad2_cm,pad3_cm,controls_cm,phone_cm,lens_cm,frame,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan:{1,2})
    {
        auto N=WallReview::Start(Plan);
        Limits L;
        for (int I=0;I<46*Hz;++I)
        {
            const bool Preview=I>=41*Hz && I<45*Hz;
            assert((N.Dub.Now==Phase::Preview)==Preview);
            if (Preview)
            {
                const auto Cut=Camera(N.Dub).Cut;
                assert(Cut==(I<43*Hz ? 214:204));
                assert(N.Dub.Pick==Plan);
            }
            for (bool Friend:{false,true}) Visit(N.Dub,R,Friend,L);
            WallReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        L.Desk.Report("desk");L.Phones.Report("phone");L.All.Report("controls");
        for (const auto& P:L.Pad) P.Report("pad");
        std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%d,%d\n",
            Hz,Plan,L.Count,L.Desk.D,L.Pad[0].D,L.Pad[1].D,L.Pad[2].D,L.All.D,L.Phones.D,
            std::sqrt(L.Lens),L.Frame,L.Talk[0],L.Talk[1]);
        std::fflush(stdout);
        assert(N.Dub.Ready() && L.Ground.D>-.1 && L.Talk[0] && L.Talk[1]);
        assert(L.Lens>=100. && L.Frame<.98 && L.Phones.D>0. && L.Desk.D>0. && L.All.D>=0.);
        for (const auto& P:L.Pad) assert(P.D<.25);
        if (argc>3) break;
    }
}
