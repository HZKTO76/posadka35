// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/FoldDrive.cpp -o FoldDrive
// ./FoldDrive [variant] [--events] > folds.csv
// Для сравнения b3624c4 можно скомпилировать с этим же тестом.
// Вход 75 км/ч, без тяги и тормоза. Отметки по пройденному пути, а не по
// фазе колеса. Узкие кромки под одним передним колесом по одному подшагу.
// В объезде от 1,5 до 3,5 с один плавный переклад руля с амплитудой 12%.
// По умолчанию итог за 5 секунд, с --events каждое пересечение на 120 Гц.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>
#include <vector>

namespace
{
using namespace BeadTest;
using PosadkaTyres::RimDamage;
constexpr int Duration=5;
constexpr double Edges[]={32.,37.,42.5,48.,52.,57.5,61.,66.};
constexpr double Rise[]={.070,.080,.065,.085,.075,.060,.080,.070};
static_assert(std::size(Edges)==std::size(Rise));
struct Scenario { const char* Name; Impact Start; bool Turn,Kerbs; };
constexpr Scenario Cases[]={
    {"smooth",Impact::Sidewall,false,false},{"straight",Impact::Sidewall,false,true},
    {"swerve_smooth",Impact::Sidewall,true,false},{"swerve",Impact::Sidewall,true,true},
    {"spike",Impact::Spike,false,true}
};

struct Mark { double Depth=0.,Angle=0.,Arc=0.; };
struct Shape { int Count=0; Mark Site[4]{}; };

template<class T> constexpr bool Multiple=requires(const T& F){ F.Count(); };

template<class T> Shape Read(const T& F)
{
    Shape S;
    if constexpr (requires { F.Count(); F.Sector(0); })
    {
        static_assert(T::Limit==4);
        S.Count=F.Count();
        Check(S.Count>=0 && S.Count<=T::Limit,"invalid fold count");
        for (int K=0;K<S.Count;++K)
        {
            const auto& M=F.Sector(K);
            S.Site[K]={M.Depth,M.Angle,M.Arc};
        }
    }
    else if (F.Depth>0.)
    {
        S.Count=1;
        S.Site[0]={F.Depth,F.Angle,F.Arc};
    }
    return S;
}

// Контроль суммы пластической работы по остаточному изменению формы.
// Предел текучести в Н и модуль упрочнения в Н/м из модели закраины.
double Stored(const Shape& S,double Scale)
{
    double J=0.;
    for (auto& M:S.Site) J+=M.Depth*(6400.*Scale+.5*390000.*M.Depth);
    return J;
}

void Validate(const Shape& Old,const Shape& Now,const RimDamage& F,double Scale,double Angle,double Work)
{
    Check(Now.Count>=Old.Count && Now.Count<=Old.Count+1,"lost or duplicated sector");
    Check(std::abs(Stored(Now,Scale)-Stored(Old,Scale)-Work)<1.e-7,"plastic energy mismatch");
    double Profile=0.;
    int Changed=0;
    for (int K=0;K<Now.Count;++K)
    {
        const auto& P=Old.Site[K];
        const auto& M=Now.Site[K];
        Check(M.Depth>0. && M.Depth<=.018*Scale+1.e-12 && M.Arc>0. &&
              M.Arc<=std::numbers::pi && std::abs(M.Angle)<=std::numbers::pi,"invalid fold");
        if (P.Depth>0.) Check(P.Angle==M.Angle && M.Depth>=P.Depth,"fold moved or relaxed");
        else Check(RimDamage::Distance(M.Angle,Angle)<1.e-9,"new fold away from contact");
        if (P.Depth!=M.Depth) ++Changed;
        const double T=std::max(0.,1.-RimDamage::Distance(M.Angle,Angle)/M.Arc);
        Profile=std::max(Profile,M.Depth*T*T*(3.-2.*T));
    }
    Check(Changed==int(Work>0.),"single contact changed multiple profiles");
    Check(std::abs(F.At(Angle)-Profile)<1.e-10,"incorrect combined profile");
}

double Energy(const PosadkaDrive::State& D)
{
    return .5*D.Spec.Kg*(D.Vx*D.Vx+D.Vy*D.Vy+1.35*D.YawRate*D.YawRate);
}

// Воспроизводим подшаг до входа в Wheelhouse::Step на копии. Так потери
// от свободного качения, увода и разрыва шины отделены от импульса обода.
// Исправные арки в этом сценарии не передают тормозной момент.
double Removed(Rig Shadow,const Rig& R,const PosadkaDrive::Controls& Input,double Height)
{
    auto& D=Shadow.D;
    const int I=R.I;
    PosadkaDrive::Contact P[4];
    const double Up=std::cos(D.Pitch)*std::cos(D.Roll);
    for (int K=0;K<4;++K)
    {
        const auto Q=Shadow.Offset(K);
        P[K]={Q.X,Q.Y,(K==I ? Height : 0.)-D.Tyres.Collapse(K)*D.Spec.WheelRadius,true,Q.Z};
        Check(!R.Arch.Wheel[K].Force,"unexpected wheelhouse drag");
    }
    PosadkaDrive::Road Road(P,D.Pitch,D.Roll);
    D.Support(Road,P,Up,Shadow.Z);
    for (int K=0;K<4;++K)
    {
        const bool Down=P[K].Height-P[K].MountHeight>=std::max(Shadow.Z,Road.Height)-D.Rebound()*Up;
        Shadow.Arch.RoadHit(D,K,K==I ? Height : 0.,Down,Shadow.Spin[K],0.);
    }
    D.Advance(Input,Road,Shadow.Z);
    if constexpr (Multiple<RimDamage>)
    {
        // Точка на деформированном контуре до нового смятия должна лежать
        // на верхнем ребре ступени, включая повторный удар рядом с заломом.
        const auto& T=D.Tyres;
        const double Site=R.Arch.Wheel[I].RimAngle;
        const double Radius=.01*T.Flange(I)*T.RimScale-T.Rims[I].At(Site);
        const double Level=D.Spec.WheelRadius*(1.-T.Collapse(I))-Height;
        Check(std::abs(Radius*std::cos(Site-Shadow.Spin[I]-Wheelhouse::Down)-Level)<1.e-7,
              "contact does not meet edge");
    }
    const double Lost=Energy(D)-Energy(R.D);
    const double J=R.Arch.Wheel[I].RimImpulse;
    const double Delta=std::hypot(R.D.Vx-D.Vx,R.D.Vy-D.Vy);
    Check(std::abs(D.Spec.Kg*Delta-J)<1.e-7,"incorrect momentum change");
    Check(Lost>=R.Arch.Wheel[I].RimWork-1.e-7,"unfunded plastic work");
    return Lost;
}

using Sample=std::array<double,32>;
struct Result { int Hits=0,Repeated=0; double Impulse=0.,Lost=0.,Work=0.,PeakYaw=0.; };

void Run(int Id,const Scenario& Test,int Side,int Wet,int Hz,std::vector<Sample>& Ref,bool Events)
{
    Rig R(Id,Side,Wet,Test.Start);
    R.D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    const auto& D=R.D;
    const int I=R.I;
    const auto& F=D.Tyres.Rims[I];
    const auto& W=R.Arch.Wheel[I];
    Shape S;
    Result Total;
    int Tick=0;
    std::size_t Next=0;
    double Path=0.,Left=0.;
    const auto Print=[&](double Height,double Lost)
    {
        std::cout<<Id<<','<<D.Spec.Type<<','<<Test.Name<<','<<Side<<','<<Wet<<','<<Hz<<','<<Next
                 <<','<<Tick*StepTime<<','<<Path<<','<<Height*1000.<<','<<D.Tyres.Air[I]<<','<<D.Tyres.Bead[I].Shift
                 <<','<<W.RimImpulse<<','<<W.RimAngle<<','<<Lost<<','<<W.RimWork<<','<<Total.Hits<<','<<Total.Repeated
                 <<','<<Total.Impulse<<','<<Total.Lost<<','<<Total.Work<<','<<Total.PeakYaw
                 <<','<<std::hypot(D.Vx,D.Vy)*3.6<<','<<R.X<<','<<R.Y<<','<<D.Yaw<<','<<D.YawRate<<','<<S.Count;
        for (auto& M:S.Site) std::cout<<','<<M.Depth*1000.<<','<<M.Angle<<','<<M.Arc;
        std::cout<<'\n';
    };
    for (int Frame=0;Frame<Duration*Hz;++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime)
        {
            Left-=StepTime;
            const bool Crossing=Next<std::size(Edges) && Path>=Edges[Next];
            const double Height=Crossing && Test.Kerbs ? Rise[Next] : 0.;
            PosadkaDrive::Controls Input;
            if (Test.Turn && Tick>=180 && Tick<420)
                Input.Steering=-Side*.12*std::sin(std::numbers::pi*(Tick*StepTime-1.5));
            double Lost=0.;
            if (Height>0.)
            {
                const Rig Before=R;
                R.OnRoad(Input,Height);
                if (W.RimImpulse>0.)
                {
                    Check(Before.D.Tyres.Air[I]<.4 && R.Supported,"unexposed contact");
                    Lost=Removed(Before,R,Input,Height);
                    ++Total.Hits;
                }
            }
            else R.OnRoad(Input,0.);
            const auto Current=Read(F);
            if (!Height) Check(!W.RimImpulse && !W.RimWork,"phantom residual contact");
            if (W.RimWork>0. && Current.Count==S.Count) ++Total.Repeated;
            Validate(S,Current,F,D.Tyres.RimScale,W.RimAngle,W.RimWork);
            S=Current;
            Total.Impulse+=W.RimImpulse;
            Total.Lost+=Lost;
            Total.Work+=W.RimWork;
            Total.PeakYaw=std::max(Total.PeakYaw,std::abs(D.YawRate));
            const double Speed=std::hypot(D.Vx,D.Vy);
            Path+=Speed*StepTime;
            Sample A={R.X,R.Y*Side,R.Z,Speed,D.Yaw*Side,D.YawRate*Side,D.Pitch,D.Roll*Side,
                      D.Tyres.Air[I],D.Tyres.Bead[I].Shift*Side,R.Spin[I],R.Load,R.Travel[I],Height,
                      W.RimImpulse,W.RimAngle,W.RimWork,Lost,double(S.Count),D.Steer*Side};
            int J=20;
            for (auto& M:S.Site) { A[J++]=M.Depth; A[J++]=M.Angle; A[J++]=M.Arc; }
            auto& Prior=Ref.at(Tick);
            if (Hz==120)
            {
                for (std::size_t K=0;K<A.size();++K)
                    Check(std::isfinite(A[K]) && (Side<0 || std::abs(A[K]-Prior[K])<1.e-8),"mirror divergence");
                Prior=A;
            }
            else Check(A==Prior,"frame divergence");
            ++Tick;
            if (Crossing)
            {
                ++Next;
                if (Events && Hz==120) Print(Height,Lost);
            }
        }
    }
    Check(Tick==Duration*120,"clock mismatch");
    Check(Next==std::size(Edges),"incomplete run");
    if (!Test.Kerbs) Check(!Total.Hits && !S.Count,"smooth control damaged rim");
    else Check(Total.Hits==int(Next) && S.Count>=(Multiple<RimDamage> ? 2 : 1),"missing sector contacts");
    for (int K=0;K<4;++K) if (K!=I) Check(!D.Tyres.Rims[K].Depth,"wrong rim damaged");
    if (!Events) Print(0.,0.);
}

}

int main(int argc,char** argv)
try
{
    const bool Events=argc>=2 && std::string(argv[argc-1])=="--events";
    const int Args=argc-int(Events);
    if (Args>2) return 2;
    const int First=Args==2 ? std::stoi(argv[1]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(12)<<"variant,car,test,side,wet,hz,crossings,time_s,path_m,rise_mm,air,bead,"
        "edge_ns,edge_angle,edge_lost_j,edge_work_j,hits,deepened,impulse_ns,lost_j,work_j,peak_yaw_rate,kmh,x,y,yaw,yaw_rate,count";
    for (int K=1;K<=4;++K) std::cout<<",depth"<<K<<"_mm,angle"<<K<<",arc"<<K;
    std::cout<<'\n';
    std::vector<Sample> Ref(Duration*120);
    for (int Id=First;Id<(Args==2 ? First+1 : PosadkaLineup::Count);++Id)
        for (auto& Test:Cases) for (int Wet:{0,1}) for (int Side:{-1,1}) for (int Hz:{120,60,30})
            Run(Id,Test,Side,Wet,Hz,Ref,Events);
    return std::cout.flush() ? 0 : 2;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
