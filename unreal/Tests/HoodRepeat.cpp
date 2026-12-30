// c++ -std=c++20 -O2 Tests/HoodRepeat.cpp -o HoodRepeat
// ./HoodRepeat Content/PosadkaData/runtime Saved/torp_1.p35 [--baseline] > hood.csv
// --export DIR выгружает полные панели, --timing замеряет время на CPU.
// ВАЗ-2114, поднятый капот после первого углового удара из RepeatImpact.
// no_hit: только первый удар. shell_only: второй удар только в каркас,
// вместе с нагрузкой через опоры Mount::Step. actual: второй удар также в Rack.
// Сравниваем одну и ту же форму P35M до поворота и отдельно сам поворот.
#include "ImpactMesh.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <numbers>
#include <string_view>

namespace
{
using namespace DebrisFixture;
using PosadkaDamage::Point;
constexpr int Model=3,Start=24;
constexpr double Dt=1./120.,Width=.18;
constexpr Vec Normal{.6,0.,-.8};
struct Case
{
    const char* Name;
    double Speed,Height,Half;
};
constexpr Case Cases[]={
    {"miss",7.,.35,.09},{"miss",13.,.35,.09},{"miss",22.,.35,.09},
    {"high",13.,1.,.50},{"wall",13.,1.,0.}
};

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

struct BenchScene final : Scene
{
    Cloud SkinPoints;
    Cloud Skin(int I) const override { return I==0 ? SkinPoints:Cloud{}; }
    bool Trace(Vec,Vec,Plane&) const override { return false; }
};

void Step(Bodies& Car,const Scene* World=nullptr)
{
    Car.Shell().Step(Dt);
    Car.Panels().Step(Dt,Car.Shell(),{},World);
}

void Strike(Bodies& Car,Vec P,Vec N,double Speed,double Radius,double Slip,double Half,bool Direct)
{
    Check(Car.Shell().Hit(P,N,Speed,Radius,Slip,Half),"rejected contact");
    if (Direct) Car.Panels().Hit(Model,P,N,Speed,Radius,Slip,Half,&Car.Grid);
}

struct Sample
{
    Pose T;
    int Mask;
    double Pitch,PinError=-1.;
    Vec PinOffset[3]{};
    Cloud Local;
    explicit Sample(Bodies& Car,const Cloud& Mesh)
    {
        Check(Car.Refresh(),"body field");
        const auto& Rack=Car.Panels();
        T=Rack.Get(0,{});
        Mask=Rack.Broken(0);
        Pitch=std::atan2(T.Forward.Y,T.Forward.Z)*180./std::numbers::pi;
        Field Live;
        const Field* Grid=Rack.Frozen(0);
        if (!Grid)
        {
            Check(Rack.BuildLive(0,Car.Grid,Live),"missing hood field");
            Grid=&Live;
        }
        // Несовпадение полей в точке живого болта до поворота на рычаге.
        // Это не расстояние между двумя видимыми кромками после поворота.
        const auto& S=Shapes[Model];
        for (int I:{1,2}) if (!(Mask&(1<<I)))
        {
            const Point Pin{100.*S.Hinge,(I==1 ? 77.:-77.)*S.Width,100.*S.Height};
            const auto D=Grid->At(Pin)-Car.Grid.At(Pin);
            PinOffset[I]=Vec{-D.Y,D.Z,D.X}*.01;
            PinError=std::max(PinError,1000.*Norm(PinOffset[I]));
        }
        Local.reserve(Mesh.size());
        for (Vec V:Mesh)
        {
            const auto D=Grid->At({100.*V.Z,-100.*V.X,100.*V.Y});
            Local.push_back(V+Vec{-D.Y,D.Z,D.X}*.01);
        }
    }
    // У контроля с теми же живыми петлями ход рычагов идентичен.
    // Вычитаем его, чтобы отдельно измерить компенсацию движения щита.
    double Residual(const Sample& Shell) const
    {
        if (T.Mode!=1 || Mask!=Shell.Mask || std::abs(Pitch-Shell.Pitch)>.0001) return -1.;
        double Peak=-1.;
        for (int I:{1,2}) if (!(Mask&(1<<I)))
            Peak=std::max(Peak,1000.*Norm(PinOffset[I]+T.Origin-Shell.T.Origin));
        return Peak;
    }
    Vec Placed(Vec V) const { return T.Origin+T.Apply(V); }
};

struct Diff
{
    double Median,P95,Peak,Posed=0.,Gap=1.e6;
    bool InBand=false;
    Diff(const Sample& Now,const Sample& Ref,const Case& C)
    {
        std::vector<double> D;
        D.reserve(Now.Local.size());
        for (std::size_t I=0;I<Now.Local.size();++I)
        {
            const Vec V=Now.Placed(Now.Local[I]);
            const Vec Offset=V-Vec{-.59,C.Height,2.02};
            // Минимум всех вершин над верхней плоскостью ограничивает
            // снизу все треугольники. У сплошной стены верхней кромки нет.
            if (C.Half>0.) Gap=std::min(Gap,1000.*(Offset.Y-C.Half));
            if (std::abs(Offset.Y)<=C.Half && std::abs(Offset.Dot({Normal.Z,0.,-Normal.X}))<=Width)
                InBand=true;
            const double Mm=1000.*Norm(Now.Local[I]-Ref.Local[I]);
            Check(std::isfinite(Mm) && std::isfinite(V.Squared()),"nonfinite hood");
            D.push_back(Mm);
            Posed=std::max(Posed,1000.*Norm(V-Ref.Placed(Ref.Local[I])));
        }
        std::sort(D.begin(),D.end());
        Median=D[D.size()/2];
        P95=D[D.size()*95/100];
        Peak=D.back();
    }
};

void Log(const Case& C,int Tick,const char* Branch,const Sample& Now,const Sample& Shell,const Diff& D)
{
    std::cout<<C.Name<<','<<C.Speed<<','<<Tick<<','<<Branch<<','<<Now.T.Mode<<','<<Now.Mask
             <<','<<Now.Pitch<<','<<Now.Pitch-Shell.Pitch<<',';
    if (C.Half>0.) std::cout<<D.Gap;
    std::cout<<','<<D.Median<<','<<D.P95<<','<<D.Peak<<','<<D.Posed<<',';
    if (Now.PinError>=0.) std::cout<<Now.PinError;
    std::cout<<',';
    const double Residual=Now.Residual(Shell);
    if (Residual>=0.) std::cout<<Residual;
    std::cout<<'\n';
}

void Second(Bodies& Car,const Case& C,bool Direct)
{
    Strike(Car,{-.59,C.Height,2.02},Normal,C.Speed,Width,0.,C.Half,Direct);
}

bool Run(const Bodies& First,const Cloud& Mesh,const Case& C)
{
    Bodies Control=First,Indirect=First,Actual=First;
    Second(Indirect,C,false);
    Second(Actual,C,true);
    const bool Miss=std::string_view(C.Name)=="miss";
    bool Clean=true;
    for (int Tick=Start;Tick<=60;++Tick)
    {
        if (Tick>Start) for (Bodies* Car:{&Control,&Indirect,&Actual}) Step(*Car);
        const Sample A(Control,Mesh),B(Indirect,Mesh),D(Actual,Mesh);
        const Diff Change(D,A,C);
        Log(C,Tick,"no_hit",A,B,Diff(A,A,C));
        Log(C,Tick,"shell_only",B,B,Diff(B,A,C));
        Log(C,Tick,"actual",D,B,Change);
        if (Tick==Start)
        {
            Check(D.T.Mode==1 && D.Mask==1 && Change.Posed<.01,"initial pose");
            if (!Miss && C.Half>0.) Check(Change.InBand,"high obstacle misses the raised hood");
        }
        if (Miss)
        {
            Check(Change.Gap>0.,"obstacle intersects the hood");
            Clean&=D.Mask==B.Mask && D.T.Mode==B.T.Mode && std::abs(D.Pitch-B.Pitch)<.0001;
            const double Residual=D.Residual(B);
            Clean&=Change.Peak<30. && Change.P95<16. && Residual>=0. && Residual<8.;
            if (Tick==42) Clean&=D.T.Mode==1 && D.Mask==5;
        }
        else if (Tick==27)
            Check(std::abs(D.Pitch-B.Pitch)>1.,"lost direct impact on raised hood");
    }
    return Clean;
}

void Open(Bodies& Car,const BenchScene& Road)
{
    Strike(Car,{.59,.45,2.02},{-.6,0.,-.8},13.,.19,6.,0.,true);
    for (int Tick=0;Tick<Start;++Tick) Step(Car,&Road);
}

void CheckDirect(const Bodies& First,const Case& C,const Cloud& Mesh)
{
    Bodies A=First,B=First;
    Second(A,C,true);
    Second(B,C,false);
    for (int I=0;I<3;++I) { Step(A); Step(B); }
    const Sample P(A,Mesh),Q(B,Mesh);
    Check(P.Mask!=Q.Mask || std::abs(P.Pitch-Q.Pitch)>1.,"direct impact suppressed");
}

void Recovery(Bodies Car,const BenchScene& Road,const Cloud& Mesh)
{
    Second(Car,Cases[1],true);
    for (int I=0;I<4;++I) Step(Car);
    CheckDirect(Car,Cases[3],Mesh);
    Car.Repair();
    Check(!Car.Damaged() && !Car.Panels().Broken(0) && !Car.Panels().Get(0,{}).Mode,"repair");
    // После ремонта пакет без точек не должен унаследовать предыдущую сетку.
    Open(Car,{});
    CheckDirect(Car,Cases[1],Mesh);
    Car.Repair();
    Open(Car,Road);
    const Sample Restored(Car,Mesh);
    Check(Restored.Mask==1 && std::abs(Restored.Pitch-43.66572)<.01,"repaired replay");
}

// Время одного события на CPU без подготовки сетки и без GPU.
// Пять прогревов перед серией. Сортируем только время, не состояния машины.
void Timing(const Bodies& Fresh,const BenchScene& Road)
{
    using Clock=std::chrono::steady_clock;
    std::cout<<"case,samples,open_median_us,open_p95_us,impact_median_us,impact_p95_us,"
               "follow_median_us,follow_p95_us\n";
    for (int K:{1,3,4})
    {
        std::vector<double> First,Hit,Next;
        for (int I=0;I<55;++I)
        {
            Bodies Car=Fresh;
            const auto A=Clock::now();
            Open(Car,Road);
            const auto B=Clock::now();
            Second(Car,Cases[K],true);
            const auto C=Clock::now();
            for (int J=0;J<12;++J) Step(Car,&Road);
            const auto D=Clock::now();
            Check(Car.Panels().Broken(0)!=0,"missing latch failure");
            if (I<5) continue;
            using Microseconds=std::chrono::duration<double,std::micro>;
            First.push_back(Microseconds(B-A).count());
            Hit.push_back(Microseconds(C-B).count());
            Next.push_back(Microseconds(D-C).count());
        }
        std::cout<<Cases[K].Name<<','<<Road.SkinPoints.size();
        for (auto* V:{&First,&Hit,&Next})
        {
            std::sort(V->begin(),V->end());
            std::cout<<','<<((*V)[24]+(*V)[25])*.5<<','<<(*V)[47];
        }
        std::cout<<'\n';
    }
}

void Clocks(const Bodies& Fresh,const BenchScene& Road,const Cloud& Mesh)
{
    std::vector<Sample> Reference;
    for (int Hz:{120,60,30})
    {
        Bodies Car=Fresh;
        double Remainder=0.;
        Strike(Car,{.59,.45,2.02},{-.6,0.,-.8},13.,.19,6.,0.,true);
        double Peak=0.;
        for (int K=0;K<Hz/2;++K)
        {
            if (K==Hz/5) Second(Car,Cases[1],true);
            Advance(Remainder,1.f/Hz,Car.Shell(),Car.Panels(),{},{},Road);
            if (K+1<Hz/5 || (K+1)%(Hz/30)) continue;
            const auto Index=(K+1-Hz/5)/(Hz/30);
            if (Hz==120) Reference.emplace_back(Car,Mesh);
            else
            {
                const Sample FrameAt(Car,Mesh);
                const auto& Ref=Reference.at(Index);
                Check(FrameAt.T.Mode==Ref.T.Mode && FrameAt.Mask==Ref.Mask,"clock mismatch");
                Peak=std::max(Peak,Diff(FrameAt,Ref,Cases[1]).Posed);
            }
        }
        Check(Peak<.01 && Reference.back().Mask==5,"clock drift");
        std::cerr<<Hz<<" Hz, peak against 120 Hz in mm "<<Peak<<'\n';
    }
}
}

int main(int argc,char** argv)
try
{
    const bool Baseline=argc==4 && std::string_view(argv[3])=="--baseline";
    const bool Export=argc==5 && std::string_view(argv[3])=="--export";
    const bool Measure=argc==4 && std::string_view(argv[3])=="--timing";
    if (argc!=3 && !Baseline && !Export && !Measure) return 2;
    const auto Hood=Mesh(argv[2]);
    Bodies Car;
    Check(Car.Load(Model,Read(fs::path(argv[1])/"torp.soft")) && Car.Select(Model,Model),"torp");
    BenchScene Road;
    Road.SkinPoints=SampleSkin(Hood);
    Check(!Road.SkinPoints.empty(),"missing sample points");
    if (Measure)
    {
        Timing(Car,Road);
        return 0;
    }
    Bodies Fresh=Car;
    Open(Car,Road);
    if (Export)
    {
        Second(Car,Cases[1],true);
        const auto Hubs=[&](const fs::path& Folder)
        {
            std::ofstream Out(Folder/"hubs.csv");
            Out.precision(17);
            Out<<"corner,x,y,z,dx,dy,dz,toe\n";
            for (int I=0;I<4;++I)
            {
                const auto H=PosadkaDamage::StockHub(Model,I);
                const auto D=Car.AtStrut(I,PosadkaDamage::StrutSite(I,H));
                // На плоскости RestStroke компенсирует смятие по вертикали.
                Out<<I<<','<<H.X+D.Shift.X<<','<<H.Y+D.Shift.Y<<','<<H.Z<<','
                   <<D.Shift.X<<','<<D.Shift.Y<<','<<D.Shift.Z<<','<<D.Toe<<'\n';
            }
            if (!Out.flush()) throw std::runtime_error("incomplete hubs.csv");
        };
        for (int Tick=Start+1;Tick<=50;++Tick)
        {
            Step(Car);
            if (Tick!=36 && Tick!=50) continue;
            const auto Folder=fs::path(argv[4])/std::to_string(Tick);
            fs::create_directories(Folder);
            Check(Car.Refresh(),"invalid body field");
            ImpactMesh::Export(Car.Panels(),Car.Grid,"torp",fs::path(argv[2]).parent_path(),Folder,{});
            Hubs(Folder);
        }
        return 0;
    }
    std::cout<<std::setprecision(10)
             <<"case,speed_mps,tick,branch,mode,mask,pitch_deg,delta_vs_shell_deg,above_top_mm,"
               "median_local_mm,p95_local_mm,peak_local_mm,peak_posed_mm,pin_field_mm,pin_adjusted_mm\n";
    bool Clean=true;
    for (const auto& C:Cases) Clean&=Run(Car,Hood,C);
    Check(std::cout.flush().good(),"incomplete output");
    Check(Baseline || Clean,"unwanted impulse or deformation below raised sheet");
    if (!Baseline)
    {
        Recovery(Car,Road,Hood);
        Clocks(Fresh,Road,Hood);
    }
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
