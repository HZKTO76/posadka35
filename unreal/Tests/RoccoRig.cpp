// №87. Запуск RoccoRig <PosadkaData> <UtugBake> [план]. CSV направляется в stdout.
// По умолчанию планы 5, 6, 7 и 29. Кисть измеряем в последнем кадре After.
// Центр ладони — середина между запястьем и костяшками. Tip и Top —
// крайние по X и Z вершины кожи, прикреплённой к костям правой кисти.
// Проверяется реальный P35H Утюга с игровым P35G. Мировые координаты приведены в см UE.
#include "../Source/Posadka35/PosadkaRoccoStage.h"
#include "../Source/Posadka35/PosadkaRoccoDog.h"
#include "RoccoReview.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaRocco;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
Point Minus(Point A,Point B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point World(const PosadkaFirst::Mark& M,Vec V)
{
    const auto P=V.UE(100);
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
double Angle(Vec A,Vec B){return std::acos(std::clamp(double(A.Unit().Dot(B.Unit())),-1.,1.))*180./Pi;}
double Length(Point A){return std::hypot(A.X,A.Y,A.Z);}
// Нижняя граница расстояния между мордой и вытянутыми пальцами вдоль X.
// Обе поверхности заданы треугольниками. Крайняя точка по X всегда вершина.
double Snout(const X::Take& V,Point Front,Span& Distance)
{
    namespace D=X::Dog;
    static const auto Head=D::Build(D::Head),Jaw=D::Build(D::Jaw);
    double Result=1.e6,Closest2=1.e6;
    for (auto I:{D::Head,D::Jaw})
    {
        const auto A=X::Motion<D::Transform>(V,X::DogBase+I);
        const double Yaw=A.Yaw*D::Motion::Degree,Pitch=A.Pitch*D::Motion::Degree;
        const double C=std::cos(Yaw),S=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        for (const auto& U:(I==D::Head ? Head:Jaw).Vertices)
        {
            const auto [X0,Y,Z]=U.Position;
            const double R=Cp*X0-Sp*Z,Along=A.At.X+C*R-S*Y;
            Result=std::min(Result,Along);
            // До ближайшей вершины морды от крайнего пальца. Это верхняя
            // граница зазора в 3D, даже если остальные пальцы лежат ближе.
            const double DX=Along-Front.X;
            if (DX*DX>=Closest2) continue;
            const double DY=A.At.Y+S*R+C*Y-Front.Y,DZ=A.At.Z+Sp*X0+Cp*Z-Front.Z;
            Closest2=std::min(Closest2,DX*DX+DY*DY+DZ*DZ);
        }
    }
    Distance.Add(10.*std::sqrt(Closest2));
    return 10.*(Result-Front.X);
}
struct Peak
{
    double Speed=0.,At=0.;
    int Which=-1;
    void Add(double S,double T,int ID)
    {
        if (S>Speed) {Speed=S;At=T;Which=ID;}
    }
};
struct Measurements
{
    Span Elbow,Wrist,Knee,Head,Sole[2],Talk,Squint,Tension,Round,Bend,NoseGap,TipGap;
    Point PalmEnd{},TipEnd{},TopEnd{},KnuckleEnd{};
    int Whistles=0,Flinches=0,Spoken=0;
    bool Rounded=false,Flinch=false;
    double Open=0.;
    Peak HandSpeed,KneeSpeed,HeadSpeed,Turn,Leg,Arm,Slip;
    Point LastHand[2]{},LastKnee[2]{},Rest[2]{};
    std::array<float,27*12> Last{};
    int Frames=0,Speech=0;
    double Travel[27]{};
    void Read(const X::Take& V,const float* B,const std::vector<PosadkaRig::Vertex>& Feet,
              const std::vector<PosadkaRig::Vertex>& Right,int Hz)
    {
        const auto M=X::Where(V,true);
        const double T=double(Frames)/Hz;
        const auto F=X::Face(V,true);
        const bool Speaking=V.Audible() && V.Say().Actor==X::Voice::Utug;
        if (Speaking)
        {
            Talk.Add(F.Jaw);Speech+=F.Jaw>.05f;
            Open=std::max(Open,double(F.Jaw));
            if (X::SlotTime(V)>X::Seconds-1.01/Hz)
            {
                assert(Open>.1);
                ++Spoken;Open=0.;
            }
        }
        else if (V.Now==X::Phase::Listen) Round.Add(F.Round);
        else assert(F.Jaw==0.f);
        if (V.Now==X::Phase::Listen)
        {
            const bool Lip=F.Round>.6f,Flash=F.Squint>.34f;
            Whistles+=Lip && !Rounded;Flinches+=Flash && !Flinch;
            Rounded=Lip;Flinch=Flash;
            if (!V.Pair()) assert(F.Jaw==0.f);
        }
        Squint.Add(F.Squint);Tension.Add(F.Tension);
        if (V.Now==X::Phase::After)
        {
            const bool End=V.T>12.-1.01/Hz;
            if (End || (!X::Leaving(V) && V.T>1.5))
            {
                Point Front{-1.e6,0.,0.},Top{0.,0.,-1.e6};
                for (const auto& U:Right)
                {
                    const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                    if (P.X>Front.X) Front=P;
                    if (P.Z>Top.Z) Top=P;
                }
                if (!X::Leaving(V)) NoseGap.Add(Snout(V,Front,TipGap));
                if (End) {TipEnd=Front;TopEnd=Top;}
            }
        }
        Head.Add(World(M,Get(B,4).Point({0,1.65f,.04f})).Z);
        // Для ортонормированных матриц квадрат нормы разности равен
        // 8 sin²(угол/2). Это даёт скорость и для небольших поворотов.
        if (Frames)
        {
            for (int J=0;J<27;++J)
            {
                double Sum=0.;
                for (int Row=0;Row<3;++Row) for (int Col=0;Col<3;++Col)
                {
                    const int I=J*12+Row*4+Col;
                    const double D=B[I]-Last[I];
                    Sum+=D*D;
                }
                const double Rad=2.*std::asin(std::clamp(std::sqrt(Sum/8.),0.,1.));
                Travel[J]+=Rad;
                Turn.Add(Rad*Hz,T,J);
                if (J==4) HeadSpeed.Add(Rad*Hz,T,J);
                if (J>=13 && J<=20) Leg.Add(Rad*Hz,T,J);
                if (J>=5 && J<=12) Arm.Add(Rad*Hz,T,J);
            }
        }
        std::copy_n(B,Last.size(),Last.begin());
        double Lowest[]={1.e6,1.e6};
        for (const auto& U:Feet)
        {
            const int I=U.P.X<0;
            const auto Z=PosadkaRig::Bone(B,U).Point(U.P).Y;
            Lowest[I]=std::min(Lowest[I],Z*1000.);
        }
        for (int I:{0,1})
        {
            Sole[I].Add(Lowest[I]);
            const float Side=I ? -1.f:1.f;
            const int A=I ? 9:5,L=I ? 17:13;
            const Vec S{.1803f*Side,1.383f,-.005f};
            const auto Q=Get(B,2).Point(S),E=Get(B,A+1).Point({S.X,1.093f,S.Z});
            const auto W=Get(B,A+2).Point({S.X,.838f,S.Z}),H=Get(B,A+2).Point({S.X,.723f,S.Z});
            const auto Upper=E+Q*(-1),Lower=W+E*(-1);
            assert(std::abs(Upper.Size2()-.29f*.29f)<.0001f && std::abs(Lower.Size2()-.255f*.255f)<.0001f);
            Elbow.Add(Angle(Upper,Lower));
            Wrist.Add(Angle(H+W*(-1),Lower));
            const auto Palm=World(M,(H+W)*.5f);
            if (I && V.Now==X::Phase::After) {PalmEnd=Palm;KnuckleEnd=World(M,H);}
            const auto Hip=Get(B,0).Point({Side*.095f,.94f,0});
            const auto Joint=Get(B,L+1).Point({Side*.095f,.5f,0});
            const auto Ankle=Get(B,L+2).Point({Side*.095f,.08f,0});
            const auto Thigh=Joint+Hip*(-1),Shin=Ankle+Joint*(-1);
            Knee.Add(Angle(Thigh,Shin));
            Bend.Add(std::sqrt(Thigh.Size2())+std::sqrt(Shin.Size2()));
            const auto Kneecap=World(M,Joint),Foot=World(M,Ankle);
            if (!Frames) Rest[I]=Foot;
            else
            {
                HandSpeed.Add(.01*Hz*Length(Minus(Palm,LastHand[I])),T,A);
                KneeSpeed.Add(.01*Hz*Length(Minus(Kneecap,LastKnee[I])),T,L);
                const auto D=Minus(Foot,Rest[I]);
                Slip.Add(10.*std::hypot(D.X,D.Y),T,L);
            }
            LastHand[I]=Palm;LastKnee[I]=Kneecap;
        }
        ++Frames;
    }
};

// Сначала только один свисток. После Tab положение губ сбрасывается,
// оба новых свистка должны снова получить отдельные пики.
int Retry(int Hz)
{
    auto V=RoccoReview::At(29,23.).Rocco;
    assert(V.Pair() && V.Now==X::Phase::Listen);
    for (int I=0;I<42*Hz/10;++I) V.Advance(1./Hz,0,I==26*Hz/10);
    assert(V.Failed() && V.Hit>=0. && V.Second<0.);
    V.Advance(1./Hz,0,false,true);
    assert(V.Retried && V.T==0. && V.Hit<0. && V.Second<0. && X::Face(V,true).Round==0.f);
    bool Active=false;
    int Count=0;
    for (int I=0;I<6*Hz;++I)
    {
        const bool Lip=X::Face(V,true).Round>.6f;
        Count+=Lip && !Active;Active=Lip;
        V.Advance(1./Hz,0,I==26*Hz/10 || I==37*Hz/10);
    }
    assert(Count==2 && V.Now==X::Phase::After && V.Matched);
    return Count;
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig,fs::path(argv[2])/"runtime/utug.rig");
    const int Only=argc==4 ? std::atoi(argv[3]):0;
    assert(argc==3 || (Only>=1 && Only<=RoccoReview::Plans));
    std::vector<PosadkaRig::Vertex> Feet,Right;
    for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
    {
        if (U.P.Y<.125f) Feet.push_back(U);
        const int J=U.Joint[0];
        if (J==11 || J==12 || J==22 || J==24) Right.push_back(U);
    }
    assert(!Feet.empty() && !Right.empty());
    std::puts("hz,plan,pick,matched,frames,elbow_min,elbow_max,wrist_max,knee_min,knee_max,"
        "left_low_mm,left_high_mm,right_low_mm,right_high_mm,ankle_drift_mm,palm_mps,knee_mps,"
        "head_rad_s,leg_rad_s,arm_rad_s,max_joint_id,max_rad_s,peak_time_s,head_min_cm,head_max_cm,"
        "utug_lines,speaking_frames,jaw_max,squint_max,tension_min,tension_max,flinches,whistles,"
        "palm_x_cm,palm_y_cm,palm_z_cm,knuckle_x_cm,knuckle_y_cm,knuckle_z_cm,"
        "tip_x_cm,tip_y_cm,tip_z_cm,top_x_cm,top_y_cm,top_z_cm,snout_x_gap_mm,snout_tip_mm,retry_whistles");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=RoccoReview::Plans;++Plan)
    {
        if (Only ? Plan!=Only:Plan!=5 && Plan!=6 && Plan!=7 && Plan!=29) continue;
        auto N=RoccoReview::Start(Plan);
        auto& V=N.Rocco;
        Measurements R;
        for (int I=0;I<RoccoReview::Ticks;I+=120/Hz)
        {
            float B[27*12]{};
            const auto Closed=X::Pose(V,true,Gait,Rig,B);
            assert(Closed>=0.f && Closed<=1.f);
            for (float F:B) assert(std::isfinite(F));
            R.Read(V,B,Feet,Right,Hz);
            RoccoReview::Next(N,Plan,I,Hz);
        }
        assert(V.Ready() && V.Matched==RoccoReview::Hit(Plan));
        std::printf("%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,"
                    "%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.3f,%.3f,%d,%d,%.3f,%.3f,%.3f,%.3f,%d,%d",
            Hz,Plan,V.Pick,V.Matched,R.Frames,R.Elbow.Lo,R.Elbow.Hi,R.Wrist.Hi,R.Knee.Lo,R.Knee.Hi,
            R.Sole[0].Lo,R.Sole[0].Hi,R.Sole[1].Lo,R.Sole[1].Hi,R.Slip.Speed,R.HandSpeed.Speed,R.KneeSpeed.Speed,
            R.HeadSpeed.Speed,R.Leg.Speed,R.Arm.Speed,R.Turn.Which,R.Turn.Speed,R.Turn.At,R.Head.Lo,R.Head.Hi,
            R.Spoken,R.Speech,R.Talk.Hi,R.Squint.Hi,R.Tension.Lo,R.Tension.Hi,R.Flinches,R.Whistles);
        for (auto P:{R.PalmEnd,R.KnuckleEnd,R.TipEnd,R.TopEnd}) std::printf(",%.4f,%.4f,%.4f",P.X,P.Y,P.Z);
        if (X::Leaving(V)) std::printf(",,");
        else std::printf(",%.4f,%.4f",R.NoseGap.Lo,R.TipGap.Lo);
        std::printf(",%d\n",V.Pair() ? Retry(Hz):0);
        std::fflush(stdout);
        assert(R.Frames==43*Hz && R.Spoken==(V.Pick==1 ? 5:6) && R.Speech>6*Hz);
        assert(R.Flinches==3 && R.Whistles==(V.Pair() && V.Matched ? 2:0));
        assert(R.Talk.Within(0.,1.) && R.Squint.Hi>.6 && (R.Round.Hi>.6)==bool(R.Whistles));
        assert(R.Tension.Hi>.8 && (R.Tension.Lo<.35)==V.Matched);
        assert(R.Bend.Within(.8599,.8601) && R.Knee.Within(5.,140.) && R.Elbow.Within(5.,142.));
        assert(R.Wrist.Within(0.,65.) && R.Head.Within(90.,180.) && R.Head.Hi-R.Head.Lo>40.);
        for (const auto S:R.Sole) assert(S.Within(-.01,1.));
        assert(R.Slip.Speed<.01 && R.HandSpeed.Speed<2. && R.KneeSpeed.Speed<1.);
        assert(R.HeadSpeed.Speed<2. && R.Turn.Speed<6.);
        for (int J=0;J<27;++J)
        {
            const bool Foot=J==15 || J==16 || J==19 || J==20;
            assert(Foot ? R.Travel[J]<.001:R.Travel[J]>.01);
        }
        if (!X::Leaving(V)) assert(R.NoseGap.Lo>.5 && R.TipGap.Lo<18. && R.TipGap.Lo>=R.NoseGap.Lo);
    }
}
