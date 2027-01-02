// №45. Зазоры рук и стола и видимость глаз обоих друзей.
#include "StarletCast.h"
#include "SpareReview.h"
#include "PosadkaSpareSet.h"

namespace
{
using namespace PosadkaSpare;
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
    Gap Bench,Ground,Keys;
    double Lens=1.e5,Frame=0.,KeyFrame=0.;int NearCut=0,Slides=0;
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

// При передаче ключа берём все вершины с учётом поворота бирки.
// В двух проходах камера смотрит строго вдоль -X с наклоном вниз.
void Slide(const Take& V,const Shot& C,Limits& L)
{
    if (V.Now!=Phase::Hand || V.Pick==2) return;
    const bool Crew=V.Pick==3;
    if (V.T+1.e-6<(Crew ? 1.81:.76) || V.T-1.e-6>.001*Foley::CueMs(V.Sound())) return;
    assert(C.Cut==(Crew ? 236:237) && C.Eye.Y==C.Target.Y && Show(V,Blue));
    const double X=C.Target.X-C.Eye.X,Z=C.Target.Z-C.Eye.Z;
    const auto K=PiecePosition(V,Blue);
    const double A=.01745329252*K.Yaw;
    static const auto SpareKey=Set::Spare();
    for (const auto& Vertex:SpareKey.Vertices)
    {
        const auto [U,W,H]=Vertex.Position;
        const double DX=K.P.X+U*std::cos(A)-W*std::sin(A)-C.Eye.X;
        const double DY=K.P.Y+U*std::sin(A)+W*std::cos(A)-C.Eye.Y;
        const double DZ=K.P.Z+H-C.Eye.Z;
        const double Span=(X*DX+Z*DZ)*std::tan(C.Fov*.00872664626);
        assert(Span>0.);
        L.KeyFrame=std::max(L.KeyFrame,std::max(std::abs(DY)*std::hypot(X,Z),2.39*std::abs(Z*DX-X*DZ))/Span);
    }
    ++L.Slides;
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
    if (Friend) Slide(V,C,L);
    const auto Eye=C.Eye;
    if (C.Cut==(Friend ? 225:226) || C.Cut==227) Focus(C,Model,B.data(),Friend,L);
    const auto M=Where(Friend);
    const auto Tag=PiecePosition(V,Blue).P;
    const bool Check=Show(V,Blue);
    for (const auto& K:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        const auto Sq=[](double D){return D*D;};
        const double Radius2=Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z);
        if (Radius2<L.Lens) {L.Lens=Radius2;L.NearCut=C.Cut;}
        L.Ground.Add(Z,X,Y,Z,V,Friend);
        if (Z<74. || X<5.) continue;
        L.Bench.Add(Sdf(std::abs(X-50.5)-24.5,std::abs(Y)-93.,Z-Top),X,Y,Z,V,Friend);
        if (Check) L.Keys.Add(Sdf(std::abs(X-Tag.X)-2.89,std::abs(Y-Tag.Y)-8.75,Z-Tag.Z-1.44),X,Y,Z,V,Friend);
    }
    ++L.Count;
}
}
int main(int argc,char** argv)
{
    if (argc<3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,desk_cm,spare_cm,lens_cm,frame,tsarev,utug,slide_frames,key_frame");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        auto N=SpareReview::Start(Plan);
        Limits L;
        for (int I=0;I<38*Hz;++I)
        {
            for (bool Friend:{false,true}) Visit(N.Change,R,Friend,L);
            SpareReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        std::fprintf(stderr,"Nearest cut %d\n",L.NearCut);L.Bench.Report("desk");L.Keys.Report("spare");
        std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%d,%d,%d,%.4f\n",
            Hz,Plan,L.Count,L.Bench.D,L.Keys.D,std::sqrt(L.Lens),L.Frame,L.Talk[0],L.Talk[1],L.Slides,L.KeyFrame);
        std::fflush(stdout);
        assert((L.Slides>0)==(Plan!=2) && L.KeyFrame<.97);
        assert(N.Change.Ready() && L.Ground.D>-.1 && L.Talk[0] && L.Talk[1]);
        assert(L.Lens>=100. && L.Frame<.98 && L.Bench.D>0. && L.Keys.D>0.);
    }
}
