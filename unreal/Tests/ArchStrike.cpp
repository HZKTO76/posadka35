// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic Tests/ArchStrike.cpp -o ArchStrike
// ./ArchStrike Content/PosadkaData/runtime [variant] [--trace] > arch.csv
// --trace выводит все шаги нагруженного колеса при 120 Гц, проверки идут на всех частотах.
// Удар BumperTrials задаёт только смятие. После него машина катится по ровной
// опоре с одинаковой начальной скоростью, без педалей и прямого удара в шину.
// Частота кадров меняет расписание выборки, шаг шасси остаётся 1/120 с.
#include "BumperTrials.h"
#include "../Source/Posadka35/PosadkaWheelhouse.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include <iomanip>

namespace
{
using namespace PosadkaDamage;
using PosadkaDrive::StepTime;
constexpr int Steps=60;
constexpr double Light=2.5,Hard=25.,Coast=12.;

void Require(bool Pass,const char* What)
{
    if (!Pass) throw std::runtime_error(What);
}

// Поворот опорной плоскости из RoadRotation без рыскания.
// X и Y центров в см, результат в метрах шасси.
Point Offset(const PosadkaDrive::State& D,Point P)
{
    const double S=std::sin(D.Pitch),C=std::cos(D.Pitch),Y=P.Y*std::sin(D.Roll);
    return Point{P.X*C+Y*S,P.Y*std::cos(D.Roll),P.X*S-Y*C}*.01;
}

struct Run
{
    PosadkaDrive::State D;
    Wheelhouse Arches;
    Point Hub[4]{},Shift[4]{};
    double Spin[4]{},Travel[4]{},Z=0.;
    double PeakShift=0.,PeakPinch=0.,Impulse=0.,MinRoll=1.;
    int FirstPinch=0,FirstTear=0,Supported=0;

    Run(int Id,int Wet)
    {
        D.Spec=PosadkaLineup::Cars[Id].Spec;
        D.AllWheelDrive=PosadkaLineup::Offroad(Id);
        D.MassHeight=D.AllWheelDrive ? .72 : Id==19 ? .47 : .53;
        D.Gear=3;
        D.Vx=Coast;
        D.SetRoadWetness(Wet,true);
        if (PosadkaLineup::SplitRims(Id))
            for (int I=0;I<2;++I) D.Tyres.SetRim(I,PosadkaFactory::Diameter(true));
        else if (!Id)
        {
            // В SyncWheels у «Сарая» обе оси комплектуются из каталога.
            for (int I=0;I<2;++I) D.Tyres.SetRim(I,0);
        }
        else
        {
            // Маркировка P35StockTyre14 и P35StockTyre17 из запекания
            // цельного заводского колеса.
            const bool Steel=PosadkaLineup::Cars[Id].Source==1;
            D.Tyres.StockFlange.fill(Steel ? 19.1 : 22.1);
        }
        if (PosadkaLineup::Rim14(Id)) D.Tyres.StockFlange.fill(20.37);
        for (int I=0;I<4;++I)
        {
            Hub[I]=StockHub(Id,I);
            auto& W=Arches.Wheel[I];
            W.Side=.01*Hub[I].Y;
            W.Width=Id ? 8.925*PosadkaLineup::WheelWidthScale(Id) : 10.2;
        }
        D.HalfTrack=.005*(Hub[1].Y-Hub[0].Y);
        D.RearHalfTrack=.005*(Hub[3].Y-Hub[2].Y);
    }

    // Штатная посадка без тюнинга. Как в AlignMounts, сохраняем высоту
    // ступицы при смене поля между опросами дороги.
    void Align(const Wheelhouse::Probes& P)
    {
        for (int I=0;I<4;++I)
        {
            const auto A=FromStrut(I,P.Move[I]);
            Travel[I]=std::clamp(Travel[I]+Shift[I].Z-A.Shift.Z,-100.*D.Rebound(),100.*D.Compression());
            Shift[I]=A.Shift;
            auto& W=Arches.Wheel[I];
            W.Gap.Measure(P,I,A.Shift);
            W.ShiftZ=A.Shift.Z;
            W.Toe=A.Toe;
        }
        D.FrontToe=.5*(Arches.Wheel[0].Toe+Arches.Wheel[1].Toe);
        D.RearToe=.5*(Arches.Wheel[2].Toe+Arches.Wheel[3].Toe);
    }

    void Step(int Tick,int Corner)
    {
        PosadkaDrive::Contact P[4];
        bool Touch[4]{};
        const double Up=std::cos(D.Pitch)*std::cos(D.Roll);
        for (int I=0;I<4;++I)
        {
            const auto Q=Offset(D,Hub[I]+Shift[I]);
            P[I]={Q.X,Q.Y,-D.Tyres.Collapse(I)*D.Spec.WheelRadius,true,Q.Z+.01*Shift[I].Z*Up};
        }
        PosadkaDrive::Road Road(P,D.Pitch,D.Roll);
        D.Support(Road,P,Up,Z);
        for (int I=0;I<4;++I)
        {
            Touch[I]=P[I].Height-P[I].MountHeight>=std::max(Z,Road.Height)-D.Rebound()*Up;
            Arches.RoadHit(D,I,0.,Touch[I],Spin[I]);
        }
        D.Advance({},Road,Z);
        Arches.Step(D,P,Touch,Travel,Spin,false);
        const double Vertical=std::cos(D.Pitch)*std::cos(D.Roll);
        for (int I=0;I<4;++I)
        {
            const auto& W=Arches.Wheel[I];
            Require(W.Roll>=0. && W.Roll<=1. && W.Force>=0. && (Touch[I] || W.Force==0.),"wheel reaction");
            const double Speed=D.HubSpeed(P[I],W.Side,W.Toe)/(1.-D.Tyres.Collapse(I));
            Spin[I]=std::remainder(Spin[I]+W.Roll*Speed*StepTime,2.*std::numbers::pi);
            const double Base=Z+Offset(D,Hub[I]+Shift[I]).Z;
            Travel[I]=D.RestStroke((P[I].Height-Base)*100./Vertical,Shift[I].Z,true);
        }
        Z+=D.ResolveStrokes(Travel)*Vertical*.01;
        const auto& W=Arches.Wheel[Corner];
        PeakShift=std::max(PeakShift,Shift[Corner].Length());
        PeakPinch=std::max(PeakPinch,W.Pinch);
        Impulse+=W.Force*StepTime;
        MinRoll=std::min(MinRoll,W.Roll);
        Supported+=Touch[Corner];
        if (!FirstPinch && W.Pinch>0.) FirstPinch=Tick;
        if (!FirstTear && D.Tyres.Carcass[Corner].Tear>0.) FirstTear=Tick;
    }
};

struct Sample
{
    std::array<double,8> Body{};
    std::array<std::array<double,9>,4> Wheels{};
    bool operator==(const Sample&) const =default;
    void Read(const Run& A)
    {
        const auto& D=A.D;
        Body={D.Vx,D.Vy,D.Yaw,D.YawRate,A.Z,D.Pitch,D.Roll,double(D.Tyres.Mask)};
        for (int I=0;I<4;++I)
        {
            const auto& W=A.Arches.Wheel[I];
            const auto& Cord=D.Tyres.Carcass[I];
            Wheels[I]={W.Pinch,W.Force,W.Roll,A.Spin[I],A.Travel[I],D.Tyres.Air[I],Cord.Tear,Cord.Fatigue,Cord.Angle};
        }
    }
};
struct Frame
{
    std::array<Point,16> Moves{};
    Sample Track[2]{};
};

void Trial(Bodies& Car,int Id,int Side,double Speed,int Hz,std::array<Frame,Steps>& Reference,bool Trace)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    auto& Shell=Car.Shell();
    auto& Panels=Car.Panels();
    Run Drives[]={Run(Id,0),Run(Id,1)};
    const int Corner=Side<0 ? 0 : 1;
    Wheelhouse::Probes Probe;
    for (int I=0;I<4;++I) Probe.Set(I,Drives[0].Hub[I],100.*Model.Spec.WheelRadius);
    BumperTrials::Hit(Car,PosadkaPanels::Profile(Id,Model.Base),Side,Speed,false);
    double Left=0.,Error=0.;
    int Tick=0,Sparse=0,Full=0;
    for (int FrameNo=0;FrameNo<Hz/2;++FrameNo)
    {
        Left+=float(1./Hz);
        bool Dirty=false;
        while (Left>=StepTime)
        {
            Require(Tick<Steps,"clock overflow");
            auto& Ref=Reference[Tick];
            for (int Wet=0;Wet<2;++Wet)
            {
                auto& A=Drives[Wet];
                const auto& W=A.Arches.Wheel[Corner];
                const double Last=W.Pinch;
                A.Step(Tick+1,Corner);
                if (Trace && Hz==120)
                {
                    const auto& T=A.D.Tyres;
                    std::cout<<Id<<','<<Model.Spec.Type<<','<<Side<<','<<Speed<<','<<Wet<<','<<Tick+1
                        <<','<<A.Shift[Corner].X<<','<<A.Shift[Corner].Y<<','<<W.ShiftZ<<','<<W.Toe
                        <<','<<W.Gap.Nose<<','<<W.Gap.Tail<<','<<W.Gap.Top<<','<<W.Pinch*100.
                        <<','<<(W.Pinch-Last)/StepTime<<','<<W.Roll<<','<<W.Force<<','<<A.Spin[Corner]
                        <<','<<T.Air[Corner]<<','<<T.Carcass[Corner].Fatigue<<','<<T.Carcass[Corner].Tear
                        <<','<<T.Mask<<','<<std::hypot(A.D.Vx,A.D.Vy)<<','<<A.D.YawRate<<'\n';
                }
                Sample S;
                S.Read(A);
                if (Hz==120) Ref.Track[Wet]=S;
                Require(S==Ref.Track[Wet],"frame-dependent wheel response");
            }
            const bool Active=Shell.Active();
            if (Active) Shell.Step(StepTime);
            if (Panels.Active() || Panels.HasDebris()) Panels.Step(StepTime,Shell,{});
            Left-=StepTime;
            Dirty|=Active;
            if (Left>=StepTime && Active)
            {
                Car.Grid.CopyScratches(Panels.Wear);
                Require(Car.Grid.SampleStruts(Shell.Positions(),Probe.Site,Probe.Move),"probe sampling");
                ++Sparse;
            }
            else if (Left<StepTime && Dirty)
            {
                Require(Car.Refresh(),"field refresh");
                Probe.Read(Car.Grid);
                ++Full;
            }
            for (int I=0;I<16;++I)
            {
                if (Hz==120) Ref.Moves[I]=Probe.Move[I];
                const double E=(Probe.Move[I]-Ref.Moves[I]).Length();
                Require(std::isfinite(E),"nonfinite probe");
                Error=std::max(Error,E);
            }
            for (auto& D:Drives) D.Align(Probe);
            ++Tick;
        }
    }
    Require(Tick==Steps && !Shell.Active() && Full>0 && (Hz==120 ? !Sparse : Sparse>0),"incomplete trial");
    Require(Error==0.,"stale probe");
    if (Speed==Hard) Require(Drives[0].Impulse>Drives[1].Impulse,"wet road traction");
    Car.Repair();
    Probe.Read(Car.Grid);
    for (const auto& V:Probe.Move) Require(V.Length()<1.e-8,"residual arch displacement");
    for (int Wet=0;Wet<2;++Wet)
    {
        const auto& A=Drives[Wet];
        const auto& D=A.D;
        const auto& Cord=D.Tyres.Carcass[Corner];
        if (!Trace) std::cout<<Id<<','<<Model.Spec.Type<<','<<Side<<','<<Speed<<','<<Wet<<','<<Hz<<','<<Tick<<','<<Sparse
            <<','<<Full<<','<<Error<<','<<A.PeakShift<<','<<A.PeakPinch*100.<<','<<A.FirstPinch<<','<<A.FirstTear
            <<','<<A.Supported<<','<<A.MinRoll<<','<<A.Impulse<<','<<D.Tyres.Mask<<','<<int(Cord.Cause)
            <<','<<D.Tyres.Air[Corner]<<','<<std::hypot(D.Vx,D.Vy)<<','<<D.YawRate<<'\n';
        Require(!D.Tyres.Overturned && A.Supported>0,"lost road");
        if (Speed==Light) Require(!D.Tyres.Damaged() && !A.FirstPinch && A.Impulse==0.,"weak impact");
        if (Speed==Hard) Require(A.PeakShift>0. && A.FirstPinch && A.Impulse>0.,"missing arch load");
        Require(!(D.Tyres.Mask&~(1u<<Corner)),"unrelated tyre damage");
        if (Speed==Hard && Id==19) Require(A.FirstTear && D.Tyres.Air[Corner]==0.,"missing 21106 rupture");
        if (A.FirstTear) Require(Cord.Cause==PosadkaTyres::Failure::Pinch && A.FirstPinch<=A.FirstTear &&
            (D.Tyres.Mask&(1u<<Corner)) && D.Tyres.Air[Corner]<1.,"tear sequence");
    }
}
}

int main(int argc,char** argv)
try
{
    const bool Trace=argc>=3 && std::string(argv[argc-1])=="--trace";
    const int Args=argc-int(Trace);
    if (Args<2 || Args>3) return 2;
    const int First=Args==3 ? std::stoi(argv[2]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(10);
    if (Trace) std::cout<<"variant,car,side,impact_mps,wet,tick,dx_cm,dy_cm,dz_cm,toe_rad,nose_cm,tail_cm,top_cm,"
        "pinch_cm,closure_mps,roll,force_n,spin_rad,air,fatigue,tear,mask,speed_mps,yaw_rad_s\n";
    else std::cout<<"variant,car,side,impact_mps,wet,hz,steps,sparse,refresh,probe_error_cm,"
        "shift_cm,pinch_cm,pinch_tick,tear_tick,supported,min_roll,impulse_ns,mask,cause,air,speed_mps,yaw_rad_s\n";
    for (int Id=First;Id<(Args==3 ? First+1 : PosadkaLineup::Count);++Id)
    {
        const auto& Model=PosadkaLineup::Cars[Id];
        const auto File=std::filesystem::path(argv[1])/(std::string(Bodies::File(Model.Base))+".soft");
        Bodies Car;
        Require(Car.Load(Model.Base,DebrisFixture::Read(File)) && Car.Select(Model.Base,Id),"car");
        for (int Side:{-1,1}) for (double Speed:{Light,Hard})
        {
            std::array<Frame,Steps> Reference{};
            for (int Hz:{120,60,30}) Trial(Car,Id,Side,Speed,Hz,Reference,Trace);
        }
        std::cout.flush();
    }
    return std::cout.flush() ? 0 : 2;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
