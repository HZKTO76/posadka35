// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic Tests/DebrisFleet.cpp -o DebrisFleet
// ./DebrisFleet Content/PosadkaData/runtime <корень экспортов Coachwork> > fleet.csv
// С -DPREVIOUS и заголовками b113131 те же поверхности только измеряют пролёт.
// Стенд «Стена» 70 км/ч. Четыре одинаковых запуска с общей решёткой кузова.
// --folds применяет PF_FloatRGBA и ветвь CRASH_SHIFT для металла ко всем
// вершинам листа. Это дополнительная проба, фактические слоты различаются.
#include "DebrisFixture.h"
#include "DamageSampling.h"
namespace
{
using namespace DebrisFixture;
struct Sample
{
    int Released=0;
    bool Fixed=false;
    Cloud Vertices;
    double Furthest=-1.e9,Trailing=-1.e9;
    double Minimum[4]={1.e9,1.e9,1.e9,1.e9},Last[4]{};
    int Mode[4]{},Sleep[4]{},Support[4]={-1,-1,-1,-1};

    // Контакт не меняет замороженную форму. Проверяем все вершины P35M,
    // независимо от сокращённой выборки опор, которую получил решатель.
    void Shape(const Cloud& Stock,Rack& Pieces,int I,const Field& Body,Field& Temp,bool Folds)
    {
        if (Fixed) return;
        const auto* Grid=Pieces.Frozen(I);
        Fixed=!Pieces.HasLive(I);
        if (!Fixed)
        {
            if (!Pieces.BuildLive(I,Body,Temp)) throw std::runtime_error("live sheet");
            Grid=&Temp;
        }
        Vertices=Stock;
        if (!Grid) return;
        if (Folds)
        {
            if (Grid!=&Temp) Temp=*Grid;
            DamageSampling::ToHalf(Temp);
        }
        for (auto& V:Vertices)
        {
            const PosadkaDamage::Point Local{100.*V.Z,-100.*V.X,100.*V.Y};
            const auto D=Folds ? DamageSampling::Metal(Temp,Local):Grid->At(Local);
            V=V+Vec{-D.Y,D.Z,D.X}*.01;
        }
    }
    int Wake=0,After=0,Other=-1;
    double Height=0.;
    void Measure(int K,const Pose& P,int Tick)
    {
        if (P.Mode<2) throw std::runtime_error("inconsistent release");
        if (Mode[K]==3 && P.Mode==3) return;
        Mode[K]=P.Mode;
        if (Mode[K]==3) Sleep[K]=Tick;
        double Gap=1.e9,Rear=1.e9;
        for (auto V:Vertices)
        {
            const auto Q=P.Origin+P.Apply(V);
            if (!std::isfinite(Q.Squared())) throw std::runtime_error("invalid trajectory");
            Gap=std::min(Gap,Q.Y-Grades[K]*Q.Z);
            if (!K)
            {
                Furthest=std::max(Furthest,Q.Z);
                Rear=std::min(Rear,Q.Z);
            }
        }
        if (!K) Trailing=std::max(Trailing,Rear);
        Last[K]=Gap/std::sqrt(1.+Grades[K]*Grades[K]);
        Minimum[K]=std::min(Minimum[K],Last[K]);
    }
    bool Report(int Variant,int Id) const
    {
        std::cout<<Variant<<','<<PosadkaLineup::Cars[Variant].Spec.Type<<','<<Id<<','<<Released<<','
                 <<Vertices.size()<<','<<Furthest<<','<<Trailing;
        // Проверяем лицевую плоскость стены и просвет под реальной сеткой.
        bool Ok=Released && Furthest<=Wall && Trailing<Back;
        for (int K=0;K<4;++K)
        {
            std::cout<<','<<Mode[K]<<','<<Minimum[K]*1000.<<','<<Last[K]*1000.;
            std::cout<<','<<Sleep[K];
            if (Minimum[K]<0. || Mode[K]!=3 || (Last[K]>.02 && Support[K]<0)) Ok=false;
        }
        for (int Link:Support) std::cout<<','<<Link;
        std::cout<<','<<Wake<<','<<After<<','<<Height*1000.<<','<<Other;
#ifndef PREVIOUS
        if ((Support[0]==Rack::Count && !Wake) || After!=3 || Height<0. ||
            (Height>.02 && Other<0)) Ok=false;
#endif
        std::cout<<'\n';
        return Ok;
    }
};

#ifndef PREVIOUS
// Независимая проверка опоры. Чтобы разрешить зазор над дорогой,
// ищем пару точек на выпуклых оболочках всех вершин P35M не дальше
// 20 мм друг от друга. Итерации Гилберта дают верхнюю границу дистанции.
// Массивы контактов и нормали рабочего решателя здесь не участвуют.
bool Near(const Cloud& A,const Cloud& B)
{
    const auto Extreme=[](const Cloud& Set,Vec D)
    {
        Vec V=Set.front();
        for (auto P:Set) if (D.Dot(P)>D.Dot(V)) V=P;
        return V;
    };
    Vec Gap=A.front()-B.front();
    std::array<Vec,3> Face{Gap};
    int Count=1;
    for (int T=0;T<64;++T)
    {
        constexpr double Limit=.02;
        if (Gap.Squared()<=Limit*Limit) return true;
        const Vec Edge=Extreme(A,Gap*(-1.))-Extreme(B,Gap);
        if (Edge.Dot(Gap)>Limit*Norm(Gap)) return false;

        // Берём ближайшую точку новой вершины, ребра или треугольника.
        // Каждая проба является выпуклой комбинацией пар исходных точек.
        Vec Best=Edge;
        std::array<Vec,3> Next{Edge};
        int Size=1;
        for (int I=0;I<Count;++I)
        {
            const auto U=Face[I]-Edge;
            if (U.Squared()<1.e-20) continue;
            const Vec V=Edge+U*std::clamp(-U.Dot(Edge)/U.Squared(),0.,1.);
            if (V.Squared()<Best.Squared()) { Best=V; Next={Edge,Face[I]}; Size=2; }
            for (int J=0;J<I;++J)
            {
                const Vec W=Face[J]-Edge,N=Cross(U,W);
                if (N.Squared()<1.e-20) continue;
                const double S=Cross(W,Edge).Dot(N)/N.Squared();
                const double R=Cross(Edge,U).Dot(N)/N.Squared();
                if (S<0. || R<0. || S+R>1.) continue;
                const Vec Q=Edge+U*S+W*R;
                if (Q.Squared()<Best.Squared()) { Best=Q; Next={Edge,Face[I],Face[J]}; Size=3; }
            }
        }
        if (Best.Squared()>=Gap.Squared()) break;
        Gap=Best;
        Face=Next;
        Count=Size;
    }
    return false;
}

void CheckStack(std::array<Sample,Rack::Count>& Data,int K,const Rack& Panels,const PosadkaSoft::Body& Body)
{
    std::array<Cloud,Rack::Count> World;
    for (int I:Parts)
    {
        const auto P=Panels.Get(I,{});
        for (auto V:Data[I].Vertices) World[I].push_back(P.Origin+P.Apply(V));
    }
    const auto Nodes=Body.Positions();
    const Cloud FramePoints(Nodes.begin(),Nodes.end());
    bool Progress;
    do
    {
        Progress=false;
        for (int I:Parts)
        {
            auto& A=Data[I];
            if (A.Last[K]<=.02 || A.Support[K]>=0) continue;
            // Сертифицируем только зависимости, по которым деталь действительно
            // проснётся при смещении опоры. Запрещаем висячие циклы.
            const auto Mask=Panels.RestingOn(I);
            if ((Mask&(1u<<Rack::Count)) && Near(World[I],FramePoints)) A.Support[K]=Rack::Count;
            for (int J:Parts)
                if ((Mask&(1u<<J)) && (Data[J].Last[K]<=.02 || Data[J].Support[K]>=0) &&
                    Near(World[I],World[J])) A.Support[K]=J;
            if (A.Support[K]>=0) Progress=true;
        }
    } while (Progress);
}
#endif

bool Run(Bodies& Garage,int Id,const fs::path& Root,bool Folds)
{
    const auto& Car=PosadkaLineup::Cars[Id];
    if (!Garage.Select(Car.Base,Id)) throw std::runtime_error("vehicle selection");
    Garage.Repair();
    auto World=FromPanels(Root/std::to_string(Id),Bodies::File(Car.Source));
    const Vec At{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z},In{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
    auto& Body=Garage.Shell();
    Body.Hit(At,In,Trial.Speed,Trial.Radius,Trial.Slip);
    Rack Racks[4];
    for (auto& R:Racks) R.Hit(Profile(Id,Car.Base),At,In,Trial.Speed,Trial.Radius,Trial.Slip);
    std::array<Sample,Rack::Count> Data{};
    Field Temp;
    for (int Tick=1;Tick<=Steps;++Tick)
    {
        Body.Step(PosadkaDrive::StepTime);
        for (int K=0;K<4;++K)
        {
#ifndef PREVIOUS
            World.Test=K;
            Racks[K].Step(PosadkaDrive::StepTime,Body,{},&World);
#else
            Racks[K].Step(PosadkaDrive::StepTime,Body,{});
#endif
        }
        bool Ready=false;
        for (int I:Parts)
        {
            if (Racks[0].Get(I,{}).Mode<2) continue;
            auto& A=Data.at(I);
            if (!A.Released) A.Released=Tick;
            if (!A.Fixed && !Ready)
            {
                Garage.Grid.CopyScratches(Racks[0].Wear);
                if (!Garage.Grid.Update(Body.Positions())) throw std::runtime_error("body field");
                Ready=true;
            }
            A.Shape(World.Source[I],Racks[0],I,Garage.Grid,Temp,Folds);
            for (int K=0;K<4;++K) A.Measure(K,Racks[K].Get(I,{}),Tick);
        }
    }
#ifndef PREVIOUS
    for (int K=0;K<4;++K) CheckStack(Data,K,Racks[K],Body);
    // После 12 с убираем из-под деталей единственную подвижную опору.
    // За 3 с кузов сдаёт на 4 м со скоростью до 2 м/с. Стена остаётся.
    World.Test=0;
    Frame Road{};
    auto& WallPanels=Racks[0];
    for (int Tick=1;Tick<=Steps;++Tick)
    {
        const double T=std::min(3.,Tick*PosadkaDrive::StepTime);
        Road.Vx=-2.*std::min({T,1.,3.-T});
        Road.X=T<1. ? -T*T : T<2. ? 1.-2.*T : -4.+(3.-T)*(3.-T);
        WallPanels.Step(PosadkaDrive::StepTime,Body,Road,&World);
        for (int I:Parts) if (!Data[I].Wake && WallPanels.Get(I,{}).Mode==2) Data[I].Wake=Tick;
    }
    bool Detached=true;
    auto Away=Data;
    for (int I:Parts)
    {
        auto& A=Away[I];
        A.Mode[0]=0;
        A.Support[0]=-1;
        A.Measure(0,WallPanels.Get(I,{}),Steps);
        Data[I].After=A.Mode[0];
        Data[I].Height=A.Last[0];
        if (WallPanels.RestingOn(I)&(1u<<Rack::Count)) Detached=false;
    }
    CheckStack(Away,0,WallPanels,Body);
    for (int I:Parts) Data[I].Other=Away[I].Support[0];
#endif
    bool Ok=true;
#ifndef PREVIOUS
    Ok=Detached;
#endif
    for (int I:Parts) Ok&=Data[I].Report(Id,I);
    return Ok;
}
}

int main(int Count,char** Args)
try
{
    const bool Folds=Count==4 && std::string(Args[3])=="--folds";
    if (Count!=3 && !Folds) return 2;
    Bodies Garage;
    for (int I=0;I<Bodies::Size;++I)
        if (!Garage.Load(I,Read(fs::path(Args[1])/(std::string(Bodies::File(I))+".soft")))) return 2;
    std::cout<<"variant,car,panel,release_tick,vertices,max_leading_x_m,max_trailing_x_m";
    for (const char* Name:{"wall","flat","up","down"})
        std::cout<<','<<Name<<"_mode,"<<Name<<"_min_mm,"<<Name<<"_end_mm,"<<Name<<"_sleep_tick";
    for (const char* Name:{"wall","flat","up","down"}) std::cout<<','<<Name<<"_support";
    std::cout<<",wake_tick,away_mode,away_end_mm,away_support\n";
    bool Ok=true;
    for (int Id=0;Id<PosadkaLineup::Count;++Id) Ok&=Run(Garage,Id,Args[2],Folds);
    return Ok ? 0:1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
