// Из unreal/ — c++ -O3 -std=c++20 -Wall -Wextra -Werror -pedantic Tests/PanelClock.cpp -o PanelClock
// ./PanelClock Content/PosadkaData/runtime Saved/Contact/final/3 > clock.csv
// ВАЗ-2114, импульс wall70. Ровная дорога без стены со скоростью 12 м/с
// и плоский пол гаража в замедлении ×0,14. Подаём float DeltaSeconds UE.
// Сверяем все пары частот на общих кадрах 30 Гц. Для прежнего порядка
// вызовов пишем замеры. Для нового сверяем режим и ориентацию, а также
// средние координаты всех вершин каждой панели с допуском 0,1 мм.
// Индексы Rack в CSV — 0 капот, 1 бампер, 3/4 фары, 5 решётка.
#include "DebrisFixture.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include <array>
#include <cmath>
#include <iomanip>
#include <vector>

namespace
{
using namespace DebrisFixture;
void CheckPose()
{
    Frame A{},B{};
    A.Yaw=3.12;
    B.Yaw=-3.12;
    B.Bank.Spin({0,0,1},.4);
    B.Bank.Origin={.01,.02,-.04};
    B.X=1.26;
    B.Vx=7.;
    const Frame F=Between(A,B,.5);
    if (std::abs(std::cos(F.Yaw)+1.)>1.e-12 || std::abs(F.X-.63)>1.e-12 || F.Vx!=7. ||
        Norm(F.Bank.Origin-B.Bank.Origin*.5)>1.e-12 ||
        std::abs(F.Bank.Up.Y-std::cos(.2))>1.e-12 ||
        Norm(Cross(F.Bank.Forward,F.Bank.Right)-F.Bank.Up)>1.e-12)
        throw std::runtime_error("wrap or bank interpolation");
    B.X=1570.;
    if (Between(A,B,.5).X!=B.X) throw std::runtime_error("teleport interpolation");
}

struct Stage final : Scene
{
    Map Ground;
    bool Garage=false;
    bool Flat() const override { return Garage; }
    Cloud Skin(int I) const override { return Ground.Skin(I); }
    bool Trace(Vec A,Vec B,Plane& H) const override { return Ground.Trace(A,B,H); }
};

// Среднее вершин полной сетки P35M после CrashField. Замороженный лист
// при движении меняет только позу. Фары не получают смещения решётки.
struct Marker
{
    bool Fixed=false;
    Vec Centre{};
    Vec Local(const Cloud& Points,int I,const Rack& Panels,const Field& Base,Field& Scratch)
    {
        if (Fixed) return Centre;
        const Field* Grid=Panels.Frozen(I);
        if (Panels.BuildLive(I,Base,Scratch)) Grid=&Scratch;
        else Fixed=Grid || I==3 || I==4;
        Centre={};
        for (auto V:Points)
        {
            if (Grid)
            {
                const auto D=Grid->At({100.*V.Z,-100.*V.X,100.*V.Y});
                V=V+Vec{-D.Y,D.Z,D.X}*.01;
            }
            Centre=Centre+V;
        }
        Centre=Centre*(1./Points.size());
        return Centre;
    }
};
using Recording=std::array<std::vector<Pose>,Rack::Count>;

Recording Run(const std::vector<std::uint8_t>& Bytes,const Stage& World,int Hz,bool Fixed)
{
    Bodies Car;
    if (!Car.Load(3,Bytes) || !Car.Select(3)) throw std::runtime_error("torp.soft");
    auto& Shell=Car.Shell();
    auto& Panels=Car.Panels();
    constexpr Vec P{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z};
    constexpr Vec N{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
    Shell.Hit(P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    Panels.Hit(3,P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    const double Elapsed=float(1./Hz)*(World.Garage ? .14 : 1.);
    const int Seconds=World.Garage ? 40:6;
    double Time=0.,Remainder=0.;
    bool Dirty=true;
    Field Scratch;
    std::array<Marker,Rack::Count> Markers{};
    Recording Data;
    for (int J=1;J<=Seconds*Hz;++J)
    {
        Frame From{},To{};
        if (!World.Garage)
        {
            From.X=Time*12.;
            To.X=(Time+Elapsed)*12.;
            From.Vx=To.Vx=12.;
        }
        if (Fixed)
        {
            const bool WasActive=Shell.Active();
            const double Start=Remainder;
            const bool Changed=Advance(Remainder,Elapsed,Shell,Panels,From,To,World);
            if (Changed!=(WasActive && Start+Elapsed>=PosadkaDrive::StepTime) ||
                !(Remainder>=0. && Remainder<PosadkaDrive::StepTime))
                throw std::runtime_error("clock remainder or shell flag");
            Dirty|=Changed;
        }
        else
        {
            // В трафике за кадр передавалась сразу конечная поза,
            // на стенде интегрировалась и дробная часть последнего шага.
            for (double Left=Elapsed;Left>1.e-8;)
            {
                const double Dt=World.Garage ? std::min(Left,PosadkaDrive::StepTime):Left;
                Dirty|=Shell.Active();
                Shell.Step(Dt);
                Panels.Step(Dt,Shell,To,&World);
                Left-=Dt;
            }
        }
        Time+=Elapsed;
        if (J%(Hz/30)) continue;
        if (Dirty && !Car.Refresh()) throw std::runtime_error("frame");
        Dirty=false;
        for (int I:Parts)
        {
            auto T=Panels.Get(I,To);
            const auto V=Markers[I].Local(World.Ground.Source[I],I,Panels,Car.Grid,Scratch);
            T.Origin=To.Place()+T.Origin+T.Apply(V);
            if (!std::isfinite(T.Origin.Squared()+T.Right.Squared()+T.Up.Squared()+T.Forward.Squared()))
                throw std::runtime_error("nonfinite pose");
            Data[I].push_back(T);
        }
    }
    for (int I:Parts)
        if (Data[I].back().Mode<(World.Garage ? 3:2)) throw std::runtime_error("missing release or sleep");
    return Data;
}

bool Compare(const std::vector<std::uint8_t>& Bytes,const Stage& World,bool Fixed)
{
    constexpr int Hz[]={30,60,120};
    std::array<Recording,3> All;
    for (int H=0;H<3;++H) All[H]=Run(Bytes,World,Hz[H],Fixed);
    bool Ok=true;
    for (int H=0;H<3;++H) for (int K=0;K<H;++K) for (int I:Parts)
    {
        const auto& A=All[K][I];
        const auto& B=All[H][I];
        if (A.size()!=B.size()) throw std::runtime_error("sample count");
        double Shift=0.,Basis=0.;
        std::size_t Peak=0;
        int Different=0;
        for (std::size_t J=0;J<A.size();++J)
        {
            const double Delta=Norm(A[J].Origin-B[J].Origin);
            if (Delta>Shift) { Shift=Delta; Peak=J+1; }
            Basis=std::max({Basis,Norm(A[J].Right-B[J].Right),Norm(A[J].Up-B[J].Up),
                            Norm(A[J].Forward-B[J].Forward)});
            Different+=A[J].Mode!=B[J].Mode;
        }
        std::cout<<(World.Garage ? "garage":"traffic")<<','<<(Fixed ? "fixed":"previous")
            <<','<<Hz[K]<<','<<Hz[H]<<','<<I<<','<<A.size()<<','<<Shift*1000.<<','<<Peak
            <<','<<Norm(A.back().Origin-B.back().Origin)*1000.<<','<<Basis<<','<<Different<<'\n';
        if (Fixed && (Shift>.0001 || Basis>.0001 || Different)) Ok=false;
    }
    return Ok;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3) return 2;
    CheckPose();
    const auto Bytes=Read(fs::path(argv[1])/"torp.soft");
    Stage World;
    World.Ground=FromPanels(argv[2],"torp");
    World.Ground.Test=1;
    std::cout<<std::setprecision(10)
        <<"scene,clock,hz_a,hz_b,rack_id,samples,max_mm,peak_frame_30hz,end_mm,max_axis_delta,mode_mismatches\n";
    bool Ok=true;
    for (bool Garage:{false,true})
    {
        World.Garage=Garage;
        for (bool Fixed:{false,true}) Ok&=Compare(Bytes,World,Fixed);
    }
    return Ok ? 0:1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
