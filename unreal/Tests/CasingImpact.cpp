// Из unreal — c++ -std=c++20 -O3 Tests/CasingImpact.cpp -o Saved/CasingImpact
// Saved/CasingImpact [--report] > Saved/impact.csv
// Боковой удар на нулевом шаге, повтор после восьмого. Между ударами на
// дороге работает полное шасси, на стоянке только обновление шины из Tick.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace BeadTest;
using PosadkaTyres::Damage;
constexpr int Repeat=8, Last=120;
struct Sample
{
    double Air,Radius,Drop;
    bool operator==(const Sample&) const =default;
};
using Curve=std::array<Sample,Last+1>;

enum class Sequence { Strong, Light, Mixed };
constexpr const char* Trials[]={"tear","bead","bead_then_tear"};

bool Active(const auto& T)
{
    if constexpr (requires { T.NeedsStep(); }) return T.NeedsStep();
    else return T.Leaking();
}

void Clean(const Damage& T,int I)
{
    Check(T.Air[I]==1. && !T.Carcass[I].Fatigue && !T.Bead[I].Loss() && !T.Bead[I].FlexJ &&
          !T.Belt[I].Wear && !T.Rims[I].Depth && !T.Collapse(I),"unexpected damage");
}

void Repaired(Damage T,int I)
{
    const double Scale=T.RimScale,Flange=T.Flange(I);
    T.Restore();
    T.Leak(StepTime,EntrySpeed);
    Check(!T.Mask && !T.Damaged() && !Active(T) && T.Flange(I)==Flange && T.RimScale==Scale,"repair");
    for (int K=0;K<4;++K) Clean(T,K);
    const auto NewTyre=[](const auto& Fresh,int K)
    {
        if constexpr (requires { Fresh.Radial[K]; })
            Check(Fresh.Radial[K].Stroke<0. && Fresh.Radial[K].Rate==0.,"stale response");
    };
    NewTyre(T,I);
}

// Номинальный радиус и опорная высота материала задаются в разных масштабах.
bool Trial(int Id,int I,double Air,int Mode,Sequence Case,int Fps,Curve& Reference)
{
    const int Side=I%2 ? 1:-1;
    Rig R(Id,Side,0,Impact::Stock);
    R.I=I;
    auto& D=R.D;
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    D.Vx=Mode>0 ? EntrySpeed : Mode<0 ? -9. : 0.;
    D.Gear=Mode>0 ? 3 : Mode<0 ? -1 : 0;
    if (Air<1.) { Check(T.Pierce(I),"initial puncture"); T.Air[I]=Air; }
    const double Nominal=D.Spec.WheelRadius;
    const auto Read=[&](){
        return Sample{T.Air[I],1000.*T.RollingRadius(I,Nominal),10.*T.RimScale*PosadkaTyres::MaterialDrop(T,I)};
    };
    // На пустой шине 190 Дж поперёк боковины выводят борт за выступ,
    // но не рвут корд. Для сильного удара скорость одинакова у всех машин.
    const double Light=std::sqrt(380./std::clamp(.115*Wheelhouse::MassAt(D,I),22.,54.));
    const auto Strike=[&](double Angle,bool Hard){
        const auto Before=Read();
        const double X=D.Vx,Y=D.Vy,Yaw=D.YawRate;
        const auto Hit=R.H[I]+Point{.86*Nominal*std::cos(Angle),Side*.01*R.Arch.Wheel[I].Width,
                                   .86*Nominal*std::sin(Angle)};
        for (int K=0;K<4;++K)
            Wheelhouse::StrikeAt(D,K,R.H[K],Hit,{0.,-double(Side),0.},.01*R.Arch.Wheel[K].Width,
                                 Hard ? 9. : Light,.10,R.Spin[K],0.);
        Check(T.Mask==(1u<<I) && T.Air[I]==Before.Air,"late puncture or pressure step");
        Check((T.Carcass[I].Tear>0.)==Hard && (Hard || T.Bead[I].Shift*Side>0.),"incorrect failure");
        Check(D.Vx==X && D.Vy==Y && D.YawRate==Yaw,"impulse in tyre damage");
        return Before;
    };
    Curve Path{};
    const double At=Mode>0 ? 0. : Mode<0 ? 2.85 : -.55;
    const auto Before=Strike(At,Case==Sequence::Strong);
    Path[0]=Read();
    const double Tear=T.Carcass[I].Tear,Loss=T.Bead[I].Loss(),Site=T.Carcass[I].Angle;
    const double Jump=Before.Radius-Path[0].Radius,Visual=Path[0].Drop-Before.Drop;
    Repaired(T,I);
    double Peak=0.,Again=0.,AgainDrop=0.;
    int Tick=0,Empty=Air>0. ? -1 : 0;
    for (int Frame=0;Frame<Fps;++Frame) for (int Sub=0;Sub<120/Fps;++Sub)
    {
        if (Mode) R.OnRoad({},0.);
        else if (Active(T)) T.Leak(StepTime,0.);
        ++Tick;
        const auto Now=Read();
        const auto Prev=Path[Tick-1];
        Check(Now.Air>=0. && Now.Air<=Prev.Air && (Prev.Air==0. || Now.Air<Prev.Air),"pressure");
        Check(Now.Radius>0. && Now.Radius<=Prev.Radius+1.e-9 && Now.Drop>=Prev.Drop &&
              !T.Overturned && !T.Bare(I),"support");
        Peak=std::max(Peak,Prev.Radius-Now.Radius);
        if (Now.Air==0. && Empty<0) Empty=Tick;
        if (Tick==Repeat)
        {
            Strike(At+.10,Case!=Sequence::Light);
            Again=Now.Radius-Read().Radius;
            AgainDrop=Read().Drop-Now.Drop;
            if (Tear) Check(T.Carcass[I].Angle==Site && T.Carcass[I].Tear==Tear,"tear moved");
            Repaired(T,I);
        }
        Path[Tick]=Read();
        Check(T.Mask==(1u<<I),"neighbour puncture");
        for (int K=0;K<4;++K) if (K!=I) Clean(T,K);
    }
    if (Fps==30) Reference=Path;
    else Check(Path==Reference,"different physics at different frame rates");
    // Сравниваем с прежней конечной опорой пустой шины, включая упор в обод.
    const double Flat=std::min(.215+.16*std::max(T.Carcass[I].Tear,T.Bead[I].Loss()),1.-(T.Flange(I)+.35)/28.08);
    const double Radius=1000.*Nominal*(1.-Flat);
    const double Drop=280.8*T.RimScale*Flat;
    int Settled=Last+1;
    while (Settled>0 && std::abs(Path[Settled-1].Radius-Radius)<.01) --Settled;
    // Нельзя просто перенести весь скачок на первый вызов Leak.
    const bool Gradual=Before.Radius-Radius<.01 || Peak<Before.Radius-Radius-.0001;
    const bool Pass=Gradual && Jump==0. && Visual==0. && Again==0. && AgainDrop==0. && Empty>=0 &&
        Settled<=Last && !Active(T) && std::abs(Path.back().Drop-Drop)<.01;
    std::cout<<Id<<','<<I<<','<<Mode<<','<<Fps<<','<<Air<<','<<Trials[int(Case)]
             <<','<<Tear<<','<<T.Carcass[I].Tear<<','<<Loss<<','<<T.Bead[I].Loss()
             <<','<<Before.Radius<<','<<Jump<<','<<Visual<<','<<Again<<','<<AgainDrop<<','<<Peak
             <<','<<Path[1].Air<<','<<Path[1].Radius<<','<<Path[Repeat].Air<<','<<Path[Repeat].Radius
             <<','<<Empty<<','<<Settled<<','<<Path.back().Radius<<','<<Path.back().Drop<<','<<Radius
             <<','<<int(Pass)<<'\n';
    Repaired(T,I);
    return Pass;
}
}

int main(int argc,char** argv)
try
{
    const bool Report=argc==2 && std::string_view(argv[1])=="--report";
    if (argc!=1 && !Report) return 2;
    std::cout<<std::setprecision(12)<<"id,corner,direction,fps,initial_air,sequence,tear,final_tear,loss,final_loss,initial_radius_mm,"
        "jump_mm,jump_drop_mm,repeat_mm,repeat_drop_mm,peak_step_mm,air_1,radius_1_mm,air_8,radius_8_mm,"
        "empty_tick,settled_tick,final_radius_mm,final_drop_mm,target_radius_mm,pass\n";
    int Failed=0,Total=0;
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int I=0;I<4;++I)
    for (double Air:{0.,.1,.32,.45,.8,1.}) for (int Mode:{-1,0,1})
    for (auto Case:{Sequence::Strong,Sequence::Light,Sequence::Mixed})
    {
        if (Case!=Sequence::Strong && Air>0.) continue;
        Curve Reference{};
        for (int Fps:{30,60,120})
        {
            Failed+=!Trial(Id,I,Air,Mode,Case,Fps,Reference);
            ++Total;
        }
    }
    std::cerr<<(Report ? "baseline outside new limits " : "failed ")<<Failed<<'/'<<Total<<'\n';
    return (!Report && Failed) || !std::cout;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
