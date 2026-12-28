// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/RimDrive.cpp -o RimDrive
// ./RimDrive [variant] [--trace] > rim.csv
// Старый расчёт 2a438df можно собрать с той же парой RimDrive.cpp и BeadRig.h.
// Ровная опора, вход 75 км/ч. С первого шага боковой удар, шип либо исправная
// шина. Вариант turn дополнительно нагружает повреждённую сторону выворотом
// с 0,50 до 0,90 с. Сход борта и потеря давления зависят от динамики.
// Под передним колесом на 1,8 и 2,5 с задаём две узкие кромки по одному
// шагу каждая. Нулевая высота — контроль без препятствия на той же траектории.
// В --trace выводятся только шаги 120 Гц. Сравнение работает на всех частотах.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>
#include <vector>

namespace
{
using namespace BeadTest;
constexpr int FirstEdge=216,SecondEdge=300,Duration=360;
enum class Test { Stock, Sidewall, Spike, Partial, Turn };
constexpr const char* Labels[]={"stock","sidewall","spike","partial","turn"};

template<class Tyres> void Scale(Tyres& T,int Id)
{
    if constexpr (requires { T.RimScale; }) T.RimScale=PosadkaLineup::WheelScale(Id);
}

template<class Car> constexpr bool HasRims=requires (const Car& R)
{
    R.D.Tyres.Rims[0].Depth;
    R.Arch.Wheel[0].RimImpulse;
    R.Arch.Wheel[0].RimWork;
};

struct Response
{
    double Depth=0.,Angle=0.,Arc=0.,Impulse=0.,Work=0.;
};

template<class Car> Response Observe(const Car& R,int K)
{
    // Одна и та же постановка с деформируемым ободом и до его подключения.
    if constexpr (HasRims<Car>)
    {
        const auto& Seat=R.D.Tyres.Rims[K];
        const auto& W=R.Arch.Wheel[K];
        return {Seat.Depth,Seat.Angle,Seat.Arc,W.RimImpulse,W.RimWork};
    }
    else return {};
}

// Отдельные проверки измерителя, без траектории и без вывода в CSV.
// Старт и посадка после потери опоры не образуют фронт кромки.
// На постоянном уклоне 15% высота меняется на 26 мм за один шаг.
template<class Car> void Sensor(int Id)
{
    if constexpr (HasRims<Car>)
    {
        const auto Pass=[&](double Speed,double Rise,double Grade,bool Before,bool Now,double Air,double Prior=0.)
        {
            Car R(Id,1,0,Impact::Stock);
            auto& D=R.D;
            Scale(D.Tyres,Id);
            D.Vx=Speed;
            D.Tyres.Pierce(1);
            D.Tyres.Air[1]=Air;
            R.Arch.RoadHit(D,1,0.,Before,0.,Prior);
            R.Arch.RoadHit(D,1,Rise,Now,0.,Grade);
            PosadkaDrive::Contact P[4]{};
            const bool Down[4]={true,Now,true,true};
            for (int K=0;K<4;++K) P[K]={R.H[K].X,R.H[K].Y,0.,Down[K]};
            R.Arch.Step(D,P,Down,R.Travel,R.Spin,false);
            return Observe(R,1);
        };
        constexpr double U=EntrySpeed;
        const auto& Rim=Car(Id,1,0,Impact::Stock).D.Tyres.Rims;
        const double Grade=Rim[1].SurfaceRate(-.15,0.,1.,U,0.,0.,0.,0.);
        Check(std::abs(Grade-.15*U)<1.e-9,"incorrect slope projection");
        for (auto A:{Pass(U,Grade*StepTime,Grade,true,true,0.,Grade),
                     Pass(U,Grade*StepTime,0.,true,true,0.,Grade),
                     Pass(U,.08,0.,false,true,0.),
                     Pass(U,.08,0.,true,false,0.),Pass(0.,.08,0.,true,true,0.),
                     Pass(U,.08,0.,true,true,.50)})
            Check(A.Impulse==0. && A.Work==0. && A.Depth==0.,"false rim contact");
        for (double V:{U,-U})
        {
            const auto A=Pass(V,.08,0.,true,true,0.);
            Check(A.Impulse>0. && A.Depth>0.,"missing exposed rim contact");
            Check(A.Depth<=.018*PosadkaLineup::WheelScale(Id)+1.e-10,"rim collapse limit");
            Check((A.Angle-Wheelhouse::Down)*V>0.,"wrong rolling direction");
        }
    }
}

struct Event
{
    double Air,Shift,Kmh,Load,Stroke,Impulse,Work,Depth,Angle,Arc;
    bool Touch;
    void Print() const
    {
        std::cout<<','<<Air<<','<<Shift<<','<<Kmh<<','<<Load<<','<<Stroke<<','<<Touch
                 <<','<<Impulse<<','<<Work<<','<<Depth*1000.<<','<<Angle<<','<<Arc;
    }
};
using Record=std::array<double,22>;
using Reflection=std::array<double,12>;
struct Track
{
    Record Sample{};
    Reflection Mirror{};
};

void Run(int Id,Test Trial,int Side,int Wet,double Height,int Hz,std::vector<Track>& Ref,bool Trace)
{
    const Impact Hit=Trial==Test::Stock || Trial==Test::Partial ? Impact::Stock :
        Trial==Test::Spike ? Impact::Spike : Impact::Sidewall;
    Rig R(Id,Side,Wet,Hit);
    Scale(R.D.Tyres,Id);
    const auto& D=R.D;
    const auto& Tyre=D.Tyres;
    const int I=R.I;
    const auto Prefix=[&](){
        std::cout<<Id<<','<<D.Spec.Type<<','<<Labels[int(Trial)]<<','<<Side<<','<<Wet<<','<<Height*1000.<<','
                 <<Hz<<','<<Tyre.Flange(I)<<','<<PosadkaLineup::WheelScale(Id)<<','<<int(HasRims<Rig>);
    };
    double Left=0.,Impulse=0.,Work=0.,Peak=0.;
    Event Edges[2]{};
    int Tick=0;
    for (int Frame=0;Frame<3*Hz;++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime)
        {
            const bool Crossing=Tick==FirstEdge || Tick==SecondEdge;
            if (Tick==144 && Trial==Test::Partial) R.D.Tyres.Pierce(I);
            const double Road=Crossing ? Height : 0.;
            const double Pressure=Tyre.Air[I],Bead=Tyre.Bead[I].Shift;
            const double Kmh=std::hypot(D.Vx,D.Vy)*3.6;
            const double Stroke=R.Travel[I];
            const auto Previous=Observe(R,I);
            PosadkaDrive::Controls Input;
            if (Trial==Test::Turn && Tick>=60 && Tick<108) Input.Steering=-Side;
            R.OnRoad(Input,Road);
            Left-=StepTime;
            const auto A=Observe(R,I);
            const auto Speed=std::hypot(D.Vx,D.Vy)*3.6;
            const Record S={R.X,R.Y,R.Z,Speed,D.Yaw,D.YawRate,D.Pitch,D.Roll,Tyre.Air[I],Tyre.Bead[I].Shift,
                R.Load,R.Travel[I],R.Spin[I],double(R.Supported),A.Impulse,A.Work,A.Depth*1000.,A.Angle,A.Arc,
                double(Tyre.Mask),double(Tyre.Overturned),Tyre.Collapse(I)};
            for (double V:S) Check(std::isfinite(V),"nonfinite result");
            auto& T=Ref.at(Tick);
            if (Hz==120)
            {
                T.Sample=S;
                const Reflection M={R.X,R.Y*Side,Speed,D.Yaw*Side,Tyre.Air[I],Tyre.Bead[I].Shift*Side,
                                    R.Load,A.Impulse,A.Work,A.Depth,A.Angle,A.Arc};
                if (Side<0) T.Mirror=M;
                else for (std::size_t J=0;J<M.size();++J)
                    Check(std::abs(T.Mirror[J]-M[J])<1.e-8,"asymmetric rim response");
            }
            Check(T.Sample==S,"frame-dependent rim response");
            Check(A.Depth>=0. && A.Arc>=0. && A.Impulse>=0. && A.Work>=0.,"negative rim response");
            if (Height<=.015) Check(A.Impulse==0. && A.Work==0. && A.Depth==0.,"rim hit on smooth road");
            if (A.Impulse>0.) Check(Pressure<.4 && R.Supported,"rim hit without exposed contact");
            if (Previous.Depth>0.) Check(A.Angle==Previous.Angle && A.Depth>=Previous.Depth,"dent moved");
            if (HasRims<Rig> && Crossing && Height==.08 && Pressure==0. && Kmh>60. && R.Supported)
                Check(A.Impulse>0.,"missing kerb impact");
            Check(std::abs(A.Angle)<=std::numbers::pi && A.Arc<=std::numbers::pi,"nonlocal rim angle");
            if (!Crossing) Check(A.Impulse==0. && A.Work==0.,"repeated impulse off edge");
            if (Trial==Test::Stock && Tick<=FirstEdge)
                Check(A.Impulse==0. && A.Work==0. && A.Depth==0.,"rim hit through inflated tyre");
            for (int K=0;K<4;++K)
                if (K!=I) Check(Observe(R,K).Depth==0.,"wrong rim damaged");
            if (Crossing) Edges[Tick==SecondEdge]={Pressure,Bead,Kmh,R.Load,Stroke,A.Impulse,A.Work,A.Depth,A.Angle,A.Arc,R.Supported};
            Impulse+=A.Impulse;
            Work+=A.Work;
            Peak=std::max(Peak,A.Depth);
            if (Trace && Hz==120)
            {
                Prefix();
                std::cout<<','<<(Tick+1)*StepTime<<','<<Road*1000.<<','<<Pressure<<','<<Bead<<','<<Stroke;
                for (double V:S) std::cout<<','<<V;
                std::cout<<'\n';
            }
            ++Tick;
        }
    }
    Check(Tick==Duration,"clock mismatch");
    if (!Trace)
    {
        Prefix();
        for (const auto& E:Edges) E.Print();
        std::cout<<','<<Impulse<<','<<Work<<','<<1000.*Peak<<','<<Tyre.Air[I]<<','<<Tyre.Bead[I].Shift
                 <<','<<Tyre.Overturned<<','<<std::hypot(D.Vx,D.Vy)*3.6<<','<<D.Yaw<<','<<R.X<<','<<R.Y<<'\n';
    }
}
}

int main(int argc,char** argv)
try
{
    const bool Trace=argc>=2 && std::string(argv[argc-1])=="--trace";
    const int Args=argc-int(Trace);
    if (Args>2) return 2;
    const int First=Args==2 ? std::stoi(argv[1]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(10)<<"variant,car,test,side,wet,height_mm,hz,flange_cm,scale,rim_model";
    if (Trace) std::cout<<",time_s,road_mm,air_before,bead_before,stroke_before_cm,x,y,z,kmh,yaw,yaw_rate,pitch,roll,"
        "air,shift,load_n,travel_cm,spin,touch,impulse_ns,work_j,depth_mm,angle,arc,mask,overturned,collapse\n";
    else
    {
        for (const char* K:{"first","second"})
            for (const char* M:{"air","bead","kmh","load_n","stroke_cm","touch","impulse_ns","work_j","depth_mm","angle","arc"})
                std::cout<<','<<K<<'_'<<M;
        std::cout<<",impulse_ns,work_j,peak_mm,air,shift,overturned,kmh,yaw,x,y\n";
    }
    std::vector<Track> Ref(Duration);
    for (int Id=First;Id<(Args==2 ? First+1 : PosadkaLineup::Count);++Id)
    {
        Sensor<Rig>(Id);
        for (Test Trial:{Test::Stock,Test::Sidewall,Test::Spike,Test::Partial,Test::Turn})
            for (double Height:{0.,.015,.025,.04,.08}) for (int Wet:{0,1})
                for (int Side:{-1,1}) for (int Hz:{120,60,30})
                    Run(Id,Trial,Side,Wet,Height,Hz,Ref,Trace);
    }
    return std::cout.flush() ? 0 : 2;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
