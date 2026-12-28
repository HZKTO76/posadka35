// Из unreal: g++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/StrutClock.cpp -o StrutClock
// ./StrutClock Content/PosadkaData/runtime [variant] > StrutClock.csv
// Стенд с неподвижным кузовом. Шаг Soft и Rack 120 Гц, DeltaSeconds как float в UE.
// Штатные точки стоек неизменны. Повторяем момент удара внутри каждого прогона.
// Эталон в каждом такте — полная сетка 120 Гц после шага. Старый порядок
// оставлял опоры предыдущего кадра вплоть до завершения всех подшагов.
#include "DebrisFixture.h"
#include <iomanip>

namespace
{
using namespace PosadkaDamage;
using PosadkaSoft::Vec;
constexpr int Steps=60;
using Mounts=std::array<WheelDamage,4>;
using Recording=std::array<Mounts,Steps+1>;

struct Impact
{
    const char* Name;
    int Start;
    Vec P,N;
    double Speed,Width,Slip;
};

void Require(bool Pass,const char* Message)
{
    if (!Pass) throw std::runtime_error(Message);
}

struct Error
{
    double Shift=0.,Toe=0.;
    int Rows=0;
    void Compare(const Mounts& A,const Mounts& B)
    {
        for (int I=0;I<4;++I)
        {
            const double S=(A[I].Shift-B[I].Shift).Length(),T=std::abs(A[I].Toe-B[I].Toe);
            Require(std::isfinite(S+T),"nonfinite strut");
            Shift=std::max(Shift,S);
            Toe=std::max(Toe,T);
            if (S>0. || T>0.) ++Rows;
        }
    }
};

// На ровной опоре просадка стойки компенсируется ходом подвески.
// Проверяем итоговую высоту центра при смене смещения, как в AlignMounts.
void Ground(const Mounts& Before,const Mounts& After)
{
    const PosadkaDrive::State Drive;
    double Travel[4];
    for (int I=0;I<4;++I) Travel[I]=Drive.RestStroke(0.,Before[I].Shift.Z,true);
    Require(Drive.ResolveStrokes(Travel)==0.,"unexpected lift");
    for (int I=0;I<4;++I)
    {
        const double Z=After[I].Shift.Z;
        const auto Stroke=std::clamp(Travel[I]+Before[I].Shift.Z-Z,-100.*Drive.Rebound(),100.*Drive.Compression());
        Require(std::abs(Stroke+Z)<1.e-9,"hub left the ground");
    }
}

void Run(Bodies& Car,int Id,int Model,const Impact& Hit,int Hz,Recording& Reference)
{
    constexpr double Dt=PosadkaDrive::StepTime;
    const double FrameTime=float(1./Hz);
    Point Sites[4],Delta[4];
    for (int I=0;I<4;++I) Sites[I]=StrutSite(I,StockHub(Id,I));
    auto& Shell=Car.Shell();
    auto& Panels=Car.Panels();
    const auto Full=[&]()
    {
        Mounts A{};
        for (int I=0;I<4;++I) A[I]=Car.AtStrut(I,Sites[I]);
        return A;
    };
    const auto Sparse=[&]()
    {
        Car.Grid.CopyScratches(Panels.Wear);
        Require(Car.Grid.SampleStruts(Shell.Positions(),Sites,Delta),"sparse field");
        Mounts A{};
        for (int I=0;I<4;++I) A[I]=FromStrut(I,Delta[I]);
        return A;
    };
    Mounts Current=Full(),Held=Current;
    Error Previous,Now,Input,Repaired;
    double Left=0.;
    int Tick=0,Samples=0,Refreshes=0;
    for (int Frame=0;Frame<Hz/2;++Frame)
    {
        Left+=FrameTime;
        bool Dirty=false;
        while (Left>=Dt)
        {
            Require(Tick<Steps,"clock overflow");
            // Позиция и схождение, доступные лучам следующего шага.
            Input.Compare(Current,Reference[Tick]);
            const auto Before=Current;
            if (Tick==Hit.Start)
            {
                Shell.Hit(Hit.P,Hit.N,Hit.Speed,Hit.Width,Hit.Slip);
                Require(Shell.Active(),"missed impact");
                Panels.Hit(Model,Hit.P,Hit.N,Hit.Speed,Hit.Width,Hit.Slip);
            }
            const bool Active=Shell.Active();
            if (Active) Shell.Step(Dt);
            if (Panels.Active() || Panels.HasDebris()) Panels.Step(Dt,Shell,{});
            Dirty|=Active;
            Left-=Dt;
            ++Tick;
            if (Left>=Dt)
            {
                if (Active)
                {
                    Current=Sparse();
                    ++Samples;
                }
            }
            else if (Dirty)
            {
                Require(Car.Refresh(),"full field");
                ++Refreshes;
                Held=Current=Full();
            }
            Ground(Before,Current);
            if (Hz==120) Reference[Tick]=Current;
            Previous.Compare(Held,Reference[Tick]);
            Now.Compare(Current,Reference[Tick]);
        }
    }
    Require(Tick==Steps && !Shell.Active() && Refreshes>0,"unfinished impact");
    Require((Hz==120 && !Samples && !Previous.Rows) || (Hz<120 && Samples>0),"clock sampling");
    Car.Repair();
    Ground(Current,Full());
    Repaired.Compare(Full(),Mounts{});
    Repaired.Compare(Sparse(),Mounts{});
    Require(!Car.Damaged() && !Shell.Active() && !Panels.Active() && !Panels.HasDebris(),"repair state");
    std::cout<<Id<<','<<PosadkaLineup::Cars[Id].Spec.Type<<','<<Hit.Name<<','<<Hz<<','<<Tick<<','<<Samples
             <<','<<Refreshes<<','<<Previous.Rows<<','<<Previous.Shift<<','<<Previous.Toe<<','<<Now.Rows
             <<','<<Now.Shift<<','<<Now.Toe<<','<<Input.Rows<<','<<Repaired.Rows<<'\n';
    Require(!Now.Rows && !Input.Rows && !Repaired.Rows,"stale mount");
}

void Test(int Id,const std::filesystem::path& Root)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    const auto File=Root/(std::string(Bodies::File(Model.Base))+".soft");
    Bodies Car;
    Require(Car.Load(Model.Base,DebrisFixture::Read(File)) && Car.Select(Model.Base,Id),"body load");
    const int Profile=PosadkaPanels::Profile(Id,Model.Base);
    const auto& S=PosadkaPanels::Shapes[Profile];
    const Impact Cases[]={
        {"wall",0,{0.,.52,S.FrontBumper},{0.,0.,-1.},19.4,2.,0.},
        {"pole",1,{-.64,.52,S.FrontBumper},{0.,0.,-1.},19.4,.19,0.},
        {"rear_slide",2,{.55,.47,-S.RearBumper},{0.,0.,1.},16.,.25,8.}
    };
    for (const auto& Hit:Cases)
    {
        Recording Reference{};
        for (int Hz:{120,60,30}) Run(Car,Id,Profile,Hit,Hz,Reference);
    }
    std::cout.flush();
}
}

int main(int argc,char** argv)
try
{
    if (argc!=2 && argc!=3) return 2;
    const int First=argc==3 ? std::stoi(argv[2]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(10)<<"variant,car,impact,hz,steps,sparse,refresh,old_stale_corners,old_shift_cm,"
               "old_toe_rad,new_stale_corners,new_shift_cm,new_toe_rad,stale_next_step,stale_after_repair\n";
    for (int Id=First;Id<(argc==3 ? First+1 : PosadkaLineup::Count);++Id) Test(Id,argv[1]);
    return std::cout.flush() ? 0 : 2;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
