// Из unreal/ — c++ -std=c++20 -O3 Tests/TyreCurb.cpp -o Saved/TyreCurb
// Saved/TyreCurb Content/PosadkaData > Saved/curb.csv
// Saved/TyreCurb Content/PosadkaData --angles > Saved/angles.csv
// Saved/TyreCurb --rim > Saved/rim.csv
// Стенд датчика колеса. Реальные треугольники city_19, без запуска UE,
// расчёта остального шасси и столкновений кузова.
#include "BeadRig.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace BeadTest;
using PosadkaTyres::RimDamage;

// Координаты UE, метры. Центр почти отвесной грани шириной 5 мм
// у тротуара из Tests/DebrisCity.cpp. Направление вдоль неё dX/dY.
constexpr double X=70.62154984,Y=-959.50,Slope=-.05944716;
struct Street
{
    struct Face { Point A,U,V; };
    std::vector<Face> Faces;
    explicit Street(const std::filesystem::path& Root)
    {
        std::ifstream In(Root/"meshes"/"city_19.p35",std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
        std::vector<PosadkaBake::FSection> Parts;
        if (const char* Error=PosadkaBake::Parse(Data,Parts)) throw std::runtime_error(Error);
        for (const auto& S:Parts)
        {
            const auto Get=[&](unsigned I)
            {
                const auto V=S.Vertex(S.IndexAt(I));
                return Point{130.+.01*V.Position[0],-910.+.01*V.Position[1],.01*V.Position[2]};
            };
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                const Point A=Get(I),B=Get(I+1),C=Get(I+2);
                if (std::max({A.X,B.X,C.X})<X-1. || std::min({A.X,B.X,C.X})>X+1. ||
                    std::max({A.Y,B.Y,C.Y})<Y-1. || std::min({A.Y,B.Y,C.Y})>Y+1.) continue;
                Faces.push_back({A,B-A,C-A});
            }
        }
    }

    bool Trace(Point A,Point B,Point& Hit,Point& Normal) const
    {
        const Point Ray=B-A;
        double Best=2.;
        for (const auto& F:Faces)
        {
            const auto H=Ray.Cross(F.V);
            const double Det=F.U.Dot(H);
            if (std::abs(Det)<1.e-12) continue;
            const Point From=A-F.A;
            const double U=From.Dot(H)/Det;
            if (U<0. || U>1.) continue;
            const Point K=From.Cross(F.U);
            const double V=Ray.Dot(K)/Det,T=F.V.Dot(K)/Det;
            if (V<0. || U+V>1. || T<0. || T>1. || T>=Best) continue;
            Best=T;
            Hit=A+Ray*T;
            const Point N=F.U.Cross(F.V);
            Normal=N*((N.Dot(Ray)>0. ? -1. : 1.)/N.Length());
        }
        return Best<=1.;
    }
};

enum class Path { Grazing,Direct,Slow };
constexpr const char* Names[]={"grazing","direct","slow"};

// В обоих быстрых опытах 43,35 км/ч. На касательной только 1 м/с
// поперёк поребрика. В контроле тот же медленный въезд без бокового хода.
bool Run(const Street& Map,int Id,int Sense,Path Case,double Phase,int Degrees=0,double Pressure=1.)
{
    const double A0=Degrees*(std::numbers::pi/180.),Entry=std::hypot(12.,1.);
    const double Along=Degrees ? -Entry*std::cos(A0) : Case==Path::Grazing ? -12. : 0.;
    const double Across=Degrees ? Entry*std::sin(A0) : Case==Path::Direct ? Entry : 1.;
    const double Den=std::hypot(1.,Slope);
    const double Vx=(Slope*Along+Across)/Den,Vy=(Along-Slope*Across)/Den;
    const int I=Sense>0 ? 1 : 2; // FR вперёд, RL при движении задним ходом
    Rig R(Id,Sense,0,Impact::Stock);
    R.Arch.Wheel[I].WasDown=false;
    auto& D=R.D;
    D.Tyres.Air[I]=Pressure;
    D.Vx=Vx;
    D.Vy=Vy;
    D.Yaw=std::atan2(Sense*Vy,Sense*Vx);
    // Эквивалентная мгновенная скорость пятна при рыскании. К центру
    // машины приложена поправка, обратная скорости плеча выбранного колеса.
    Rig Previous=R,Turning=R;
    const double A=D.Yaw,DX=R.H[I].X*std::cos(A)-R.H[I].Y*std::sin(A);
    const double DY=R.H[I].X*std::sin(A)+R.H[I].Y*std::cos(A);
    Turning.D.YawRate=Sense*1.5;
    Turning.D.Vx+=Turning.D.YawRate*DY;
    Turning.D.Vy-=Turning.D.YawRate*DX;
    int Rays=0,TurnRays=0,SteepCount=0;
    double Speed=0.,Low=0.,High=0.;
    const auto Trace=[&](double X0,double Y0,double X1,double Y1,double Z,double& Nx,double& Ny)
    {
        Point Hit,N;
        if (!Map.Trace({X0,Y0,Z},{X1,Y1,Z},Hit,N)) return false;
        Nx=N.X;
        Ny=N.Y;
        Speed=-(Nx*Vx+Ny*Vy)/std::hypot(Nx,Ny);
        Check(std::abs(Speed-Across)<.01,"unexpected edge normal");
        return true;
    };
    const auto Straight=[&](auto&&... P){++Rays; return Trace(P...);};
    const auto Turn=[&](auto&&... P){++TurnRays; return Trace(P...);};
    // При фазе 0 средний луч попадает в стенку. При 0,5 два
    // последовательных луча попадают на асфальт и верх поребрика.
    for (int Tick=-1;Tick<=1;++Tick)
    {
        const double T=(Tick+Phase)*StepTime;
        const double U=X+T*Vx,V=Y+T*Vy;
        Point Hit,N;
        Check(Map.Trace({U,V,-3.56},{U,V,-4.36},Hit,N),"missing city face");
        const bool Steep=N.Z<=.60;
        SteepCount+=Steep;
        const Point Wall=Steep ? N : Point{};
        if (Steep) Speed=std::abs(N.X*Vx+N.Y*Vy)/std::hypot(N.X,N.Y);
        const double Road=Steep ? 0. : Hit.Z;
        const double Grade=RimDamage::SurfaceRate(N.X,N.Y,N.Z,Vx,Vy,0.,0.,0.);
        if (Tick==-1) Low=Hit.Z;
        if (Tick==1) High=Hit.Z;
        Previous.Arch.RoadHit(Previous.D,I,Road,!Steep,0.,Grade);
        R.Arch.RoadSample(D,I,Road,!Steep,0.,Grade,U,V,Wall,Straight);
        Turning.Arch.RoadSample(Turning.D,I,Road,!Steep,0.,Grade,U,V,Wall,Turn,DX,DY);
        if (!Steep) Previous.D.Vz=Turning.D.Vz=D.Vz=Grade;
    }
    Check(SteepCount==(Phase==0. ? 1 : 0) && High-Low>.17 && High-Low<.19,"invalid curb probes");
    const auto& C=D.Tyres.Carcass[I];
    Check(Rays==1-SteepCount && TurnRays==Rays && std::abs(Speed-Across)<.01,"curb trace or normal");
    const auto& WithYaw=Turning.D.Tyres.Carcass[I];
    Check(Turning.D.Tyres.Mask==D.Tyres.Mask && std::abs(WithYaw.Tear-C.Tear)<1.e-10 &&
          std::abs(WithYaw.Fatigue-C.Fatigue)<1.e-10 && std::abs(WithYaw.Angle-C.Angle)<1.e-10,
          "yaw changed damage at identical contact velocity");
    if (Degrees)
    {
        std::printf("%d,%d,%d,%.1f,%.1f,%d,%.9f,%.9f,%.9f,%.9f,%u\n",
                    Id,I,Sense,Phase,Pressure,Degrees,Speed,High-Low,C.Fatigue,C.Tear,D.Tyres.Mask);
        return C.Tear>0.;
    }
    const unsigned Expected=Case==Path::Direct ? 1u<<I : 0u;
    const unsigned Before=Previous.D.Tyres.Mask;
    std::printf("%d,%d,%d,%s,%.1f,%.9f,%.9f,%.9f,%.9f,%d,%d,%u,%u,%.9f,%.9f,%.9f\n",
                Id,I,Sense,Names[int(Case)],Phase,D.Forward(),Across,Speed,High-Low,SteepCount,
                Rays,Before,D.Tyres.Mask,C.Fatigue,C.Tear,C.Angle);
    Check(Before==(Phase!=0. && Case!=Path::Slow ? 1u<<I : 0u),"reference road changed");
    Check(D.Tyres.Mask==Expected,"wrong tyre at edge");
    if (Expected)
    {
        Check(C.Cause==PosadkaTyres::Failure::BottomOut && C.Tear>0.,"missing direct hit");
        Check((C.Angle-Wheelhouse::Down)*Sense>0.,"incorrect leading shoulder");
    }
    else Check(C.Fatigue==0. && !D.Tyres.Damaged(),"spurious wear at grazing speed");
    return C.Tear>0.;
}

void Sweep(const Street& Map)
{
    std::puts("variant,corner,sense,phase,pressure,angle_deg,normal_mps,rise_m,fatigue,tear,mask");
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int Sense:{1,-1}) for (double Phase:{.5,0.})
    {
        int Previous=91;
        // Герметичная шина, каждый угол на новом экземпляре. При 4 градусах
        // и выше крайние пробы обоих шагов уже лежат вне 5-мм фаски.
        for (double Pressure:{1.,.7})
        {
            int First=0;
            for (int Angle=4;Angle<=90;++Angle)
            {
                const bool Torn=Run(Map,Id,Sense,Path::Direct,Phase,Angle,Pressure);
                Check(!First || Torn,"discontinuous threshold");
                if (!First && Torn) First=Angle;
            }
            Check(First>4 && First<=Previous,"inconsistent onset at reduced pressure");
            Previous=First;
        }
    }
}

// Передаём показания от RoadSample до Step, включая шаг без опоры на фаске.
// На ролике нет Drive.Advance, тяги и сопротивления качению: измеряется
// только вклад удара обода в скорость центра масс и рыскание.
struct Impacts
{
    int Runs=0,Grazes=0,OldDents=0,NewDents=0,Dents=0,Rays=0;
    double OldDrag=0.,Drag=0.,Tangent=0.,EnergyError=0.;
};

void Rim(Impacts& Log,int Id,int I,int Sense,int Wet,bool Open,double Across,bool Report)
{
    const double Speed=Sense>0 ? 75./3.6 : 12.;
    const double Along=(I%2 ? 1. : -1.)*std::sqrt(Speed*Speed-Across*Across);
    const double Angle=.71+.32*I+Sense*.82;
    const Point N{std::cos(Angle),std::sin(Angle)},Side{-N.Y,N.X};
    const Point V=N*Across+Side*Along;
    constexpr double Rise=.05,Inertia=1.35;
    Rig R(Id,I%2 ? 1 : -1,Wet,Impact::Stock);
    auto& D=R.D;
    auto& T=D.Tyres;
    auto& W=R.Arch.Wheel[I];
    D.Yaw=std::atan2(Sense*V.Y,Sense*V.X);
    D.Vx=V.X;
    D.Vy=V.Y;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    T.Pierce(I);
    T.Air[I]=0.;
    T.Carcass[I].Tear=1.;
    if (Open) { T.Bead[I].Shift=I%2 ? 1. : -1.; T.Bead[I].Arc=std::numbers::pi; }
    PosadkaDrive::Contact Hub[4]{};
    bool Touch[4]{};
    for (int K=0;K<4;++K) Hub[K]={R.H[K].X,R.H[K].Y};
    const auto Step=[&](Rig& Car,bool On)
    {
        Touch[I]=Hub[I].Hit=On;
        Car.Arch.Step(Car.D,Hub,Touch,Car.Travel,Car.Spin,false);
    };
    const auto Trace=[&](double X0,double Y0,double X1,double Y1,double Z,double& Nx,double& Ny)
    {
        ++Log.Rays;
        Check(X0*N.X+Y0*N.Y<0. && X1*N.X+Y1*N.Y>0. && Z>0. && Z<Rise,"missed vertical wall");
        Nx=-N.X;
        Ny=-N.Y;
        return true;
    };
    const Point P=V*(StepTime*(I<2 ? .5 : 1.));
    R.Arch.RoadSample(D,I,0.,true,0.,0.,-P.X,-P.Y,{},Trace);
    Step(R,true);
    Rig Previous=R;
    Previous.Arch.RoadHit(Previous.D,I,Rise,true,0.,0.);
    Step(Previous,true);
    // Условие прохождения через середину фаски не зависит от погоды.
    if (I>=2)
    {
        R.Arch.RoadSample(D,I,0.,false,0.,0.,0.,0.,N,Trace);
        Step(R,false);
        Check(W.RimImpulse==0. && T.DentCM(I)==0.,"unsupported rim");
    }
    R.Arch.RoadSample(D,I,Rise,true,0.,0.,P.X,P.Y,{},Trace);
    Step(R,true);
    ++Log.Runs;
    const double J=W.RimImpulse,M=D.Spec.Kg;
    const Point After{D.Vx,D.Vy};
    const double C=std::cos(D.Yaw),S=std::sin(D.Yaw);
    const double Arm=(Hub[I].X*C-Hub[I].Y*S)*N.Y-(Hub[I].X*S+Hub[I].Y*C)*N.X;
    const double Loss=.5*M*(V.Dot(V)-After.Dot(After)-Inertia*D.YawRate*D.YawRate);
    const double Expected=J*(Across-.5*J*(1.+Arm*Arm/Inertia)/M);
    Log.EnergyError=std::max(Log.EnergyError,std::abs(Loss-Expected));
    Log.Tangent=std::max(Log.Tangent,std::abs((V-After).Dot(Side)));
    Check(J>0. && Loss>0. && W.RimWork<=Loss && Log.EnergyError<1.e-7,"edge energy");
    Check(Log.Tangent<1.e-10 && std::abs((V-After).Dot(N)-J/M)<1.e-10,"edge tangential drag");
    Check(std::abs(D.YawRate+Arm*J/(M*Inertia))<1.e-10,"edge yaw torque");
    // Проекция пересечения окружности закраины со стенкой на XZ колеса.
    const double Radius=T.Flange(I)*.01*T.RimScale;
    const double Level=D.Spec.WheelRadius*(1.-T.Collapse(I))-Rise;
    const double Offset=Sense*Across/Speed*std::sqrt(Radius*Radius-Level*Level);
    Check(std::abs(W.RimAngle-std::atan2(-Level,Offset))<1.e-9,"incorrect rim contact angle");
    if (Across<1.)
    {
        ++Log.Grazes;
        Log.OldDents+=Previous.D.Tyres.DentCM(I)>0.;
        Log.NewDents+=T.DentCM(I)>0.;
        Log.OldDrag=std::max(Log.OldDrag,Speed-std::hypot(Previous.D.Vx,Previous.D.Vy));
        Log.Drag=std::max(Log.Drag,Speed-After.Length());
        Check(!W.RimWork && !T.DentCM(I) && Log.Drag<.0001,"grazing dent or brake");
    }
    else
    {
        Log.Dents+=T.DentCM(I)>0.;
        if (Open) Check(W.RimWork>0. && T.DentCM(I)>0.,"exposed rim missed edge");
    }
    if (Report)
        std::printf("%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
                    Id,I,Sense,Wet,int(Open),Speed,Across,Previous.D.Tyres.DentCM(I)*10.,T.DentCM(I)*10.,
                    Speed-std::hypot(Previous.D.Vx,Previous.D.Vy),Speed-After.Length(),J,Loss,W.RimWork,
                    W.RimAngle,(V-After).Dot(Side));
    Step(R,true);
    Check(!W.RimImpulse && !W.RimWork,"repeated impulse on one edge");
}

void ProbeBudget()
{
    Rig R(3,1,0,Impact::Stock);
    int Rays=0,Calls=0;
    const auto Trace=[&](auto&&...){++Rays; return false;};
    const auto Sample=[&](double Road,bool Down,bool Steep)
    {
        const double U=R.D.Vx*StepTime*Calls++;
        for (int I=0;I<4;++I) R.Arch.RoadSample(R.D,I,Road,Down,0.,0.,U,0.,Steep ? Point{1.,0.,0.} : Point{},Trace);
    };
    for (int I=0;I<1200;++I) Sample(0.,true,false);
    // Спуск на 5 см, разрыв пути с потерей опоры и новый контакт.
    Sample(-.05,true,false);
    Sample(0.,false,false);
    Sample(0.,true,false);
    // Две пропущенные пробы нельзя соединить в единую стенку.
    Sample(0.,false,true);
    Sample(0.,false,true);
    Sample(.05,true,false);
    Check(!Rays && !R.D.Tyres.Damaged(),"extra ray or impact across gap");
    std::fprintf(stderr,"TyreCurb clear and gap: probes=%d traces=%d\n",Calls*4,Rays);
}

void Edges(bool Report)
{
    if (Report)
        std::puts("variant,corner,sense,wet,bead_open,speed_mps,across_mps,old_dent_mm,dent_mm,"
                  "old_loss_mps,loss_mps,impulse_ns,loss_j,work_j,angle_rad,tangent_loss_mps");
    Impacts Log;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
        for (int I=0;I<4;++I)
            for (int Sense:{1,-1})
                for (int Wet:{0,1})
                    for (bool Open:{false,true})
                        for (double Across:{.10,10.,Sense>0 ? 75./3.6 : 12.})
                            Rim(Log,Id,I,Sense,Wet,Open,Across,Report);
    Check(2*Log.Rays==Log.Runs && Log.OldDents>0,"rim sensor coverage");
    std::fprintf(stderr,"TyreCurb 50mm: cases=%d traces=%d grazing=%d prior_dents=%d new_dents=%d "
                        "max_prior_loss=%.9f max_loss=%.9f m/s other_dents=%d max_tangent=%.3g m/s max_error=%.3g J\n",
                 Log.Runs,Log.Rays,Log.Grazes,Log.OldDents,Log.NewDents,Log.OldDrag,Log.Drag,Log.Dents,Log.Tangent,Log.EnergyError);
    ProbeBudget();
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc==3 && std::string_view(Argv[2])=="--angles")
    {
        Sweep(Street(Argv[1]));
        return std::fflush(stdout)==0 ? 0 : 2;
    }
    if (Argc!=2) return 2;
    if (std::string_view(Argv[1])=="--rim")
    {
        Edges(true);
        return std::fflush(stdout)==0 ? 0 : 2;
    }
    const Street Map(Argv[1]);
    std::puts("variant,corner,sense,test,phase,forward_mps,across_mps,ray_normal_mps,rise_m,"
              "steep_samples,traces,previous_mask,mask,fatigue,tear,angle_rad");
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
        for (int Sense:{1,-1})
            for (const auto Case:{Path::Grazing,Path::Direct,Path::Slow})
                for (double Phase:{.5,0.}) Run(Map,Id,Sense,Case,Phase);
    Edges(false);
    return std::fflush(stdout)==0 ? 0 : 2;
}
catch (const std::exception& Error)
{
    std::fprintf(stderr,"TyreCurb: %s\n",Error.what());
    return 1;
}
