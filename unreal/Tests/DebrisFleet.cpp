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
    int Mode[4]{},Sleep[4]{};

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
    void Measure(int K,const Pose& P,int Tick)
    {
        if (P.Mode<2) throw std::runtime_error("inconsistent release");
        if (Mode[K]==3) return;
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
            if (Minimum[K]<0. || Mode[K]!=3 || Last[K]>.02) Ok=false;
        }
        std::cout<<'\n';
        return Ok;
    }
};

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
    bool Ok=true;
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
    std::cout<<'\n';
    bool Ok=true;
    for (int Id=0;Id<PosadkaLineup::Count;++Id) Ok&=Run(Garage,Id,Args[2],Folds);
    return Ok ? 0:1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
