// №42. Вершины тела и объёмы движущейся фурнитуры в см UE.
#include "StarletCast.h"
#include "LetterReview.h"
#include "PosadkaLetterProps.h"
namespace
{
using namespace PosadkaMothersYard;
struct Gap
{
    double D=999.,T=0.,X=0.,Y=0.,Z=0.;
    void Add(double V,double At,double A,double B,double C)
    {
        if (V<D) *this={V,At,A,B,C};
    }
    void Print(const char* Name) const
    {
        std::fprintf(stderr,"%s %.4f at %.4f : %.4f %.4f %.4f\n",Name,D,T,X,Y,Z);
    }
};
double Sdf(double A,double B,double C)
{
    const double D=std::max({A,B,C});
    if (D<=0.) return D;
    A=std::max(A,0.);B=std::max(B,0.);C=std::max(C,0.);
    return std::sqrt(A*A+B*B+C*C);
}
struct Limits
{
    Gap Gate,Post,Grip,Pin,Top,Floor,Lens;
    int Words[2]={};
};
void Check(const Take& V,const StarletReview::Cast& R,bool Friend,Limits& L)
{
    const auto& Model=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const auto F=Face(V,Friend);
    const float Blink=Pose(V,Friend,R.Gait,Model,B.data());
    for (float A:B) assert(std::isfinite(A));
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    if (F.Jaw>.01f)
    {
        assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
        ++L.Words[Friend];
    }
    if (V.Now!=Phase::Open) assert(F.Smile==0.f);
    const auto M=Where(Friend);
    const auto E=Camera(V).Eye;
    const double A=Swing(V)*3.141592653589793/180.,C=std::cos(A),S=std::sin(A);
    const double H=Height(V),K=PiecePosition(V,Axle).Z;
    const auto Sq=[](double X){return X*X;};
    for (const auto& P:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Hub=PosadkaRig::Bone(B.data(),P).Point(P.P).UE(100);
        const double X=M.X+Hub.X,Y=M.Y+Hub.Y,Z=Hub.Z;
        L.Lens.Add(Sq(X-E.X)+Sq(Y-E.Y)+Sq(Z-E.Z),V.Clock,X,Y,Z);
        L.Floor.Add(Z,V.Clock,X,Y,Z);
        if (Z<67. || X<5.) continue;
        L.Top.Add(Sdf(std::abs(X-50.5)-24.5,std::abs(Y+47.)-57.,std::abs(Z-98.45)-1.55),V.Clock,X,Y,Z);
        if (!Friend) continue;
        const double U=C*(X-36.)+S*(Y-34.),W=-S*(X-36.)+C*(Y-34.);
        L.Gate.Add(Sdf(std::abs(U-3.)-1.,std::abs(W-47.48)-46.76,std::abs(Z-H-74.)-66.),V.Clock,X,Y,Z);
        L.Post.Add(Sdf(std::abs(X-44.)-4.5,std::abs(Y-28.)-4.5,std::abs(Z-72.)-72.),V.Clock,X,Y,Z);
        L.Grip.Add(std::sqrt(Sq(U+9.)+Sq(W-std::clamp(W,23.,39.))+Sq(Z-94.-H))-.85,V.Clock,X,Y,Z);
        const double R2=std::sqrt(Sq(X-36.)+Sq(Y-34.));
        L.Pin.Add(Sdf(R2-1.83,-1.83,std::abs(Z-K-6.41)-.45),V.Clock,X,Y,Z);
    }
}
}
int main(int argc,char** argv)
{
    if (argc<3) return 2;
    // Втулки без шляпки в местных координатах. На всём пути есть
    // осевой зазор до петель стойки и торца штифта.
    const auto Door=Props::Gate(),Rail=Props::Bench(),Bolt=Props::Pin();
    double Bottom=999.,Top=-999.,Below=-999.,Above=999.,Limit=-999.,Head=999.;
    for (const auto& V:Door.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(Z>4.2f && Z<140.f);
        if (Z<100. || std::hypot(X,Y)>1.61) continue;
        Bottom=std::min(Bottom,double(Z));Top=std::max(Top,double(Z));
    }
    for (const auto& V:Rail.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        if (Z<100. || std::hypot(X-36.,Y-34.)>1.6) continue;
        if (Z<111.) Below=std::max(Below,double(Z));
        else {Above=std::min(Above,double(Z));Limit=std::max(Limit,double(Z));}
    }
    for (const auto& V:Bolt.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        if (std::hypot(X,Y)>1.5f) Head=std::min(Head,double(Z));
    }
    assert(Bottom<109. && Top>112. && Below>103. && Above<113. && Limit>114. && Head<6.1);
    std::fprintf(stderr,"axial cm %.4f %.4f %.4f / %.4f %.4f %.4f\n",Bottom,Top,Head,Below,Above,Limit);
    assert(Bottom-4.2>Below && Top<Above && Limit<108.4+Head);
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,gate_cm,post_cm,grip_cm,pin_cm,table_cm,foot_cm,lens_cm,tsarev,utug");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=4;++Plan)
    {
        Limits L;
        auto N=LetterReview::Start(Plan);
        for (int I=0;I<34*Hz;++I)
        {
            for (bool Friend:{false,true}) Check(N.Visit,R,Friend,L);
            LetterReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        if (Plan==1)
        {
            L.Gate.Print("gate");L.Post.Print("post");L.Grip.Print("grip");L.Pin.Print("pin");
            L.Top.Print("table");L.Floor.Print("floor");L.Lens.Print("lens squared");
        }
        std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d\n",Hz,Plan,68*Hz,
            L.Gate.D,L.Post.D,L.Grip.D,L.Pin.D,L.Top.D,L.Floor.D,std::sqrt(L.Lens.D),L.Words[0],L.Words[1]);
        if (argc>3) return 0;
        assert(N.Visit.Ready() && L.Words[0] && L.Words[1] && L.Floor.D>-.1 && L.Lens.D>100.);
        assert(L.Gate.D>0. && L.Top.D>0. && L.Post.D>0. && L.Grip.D>=0. && L.Pin.D>=0.);
        assert(L.Grip.D<.3 && L.Pin.D<.3 && L.Grip.T>=5.5 && L.Grip.T<=6.3 && L.Pin.T>=8.7 && L.Pin.T<=9.5);
    }
}
