// Из unreal: g++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/StrutField.cpp -o StrutField
// ./StrutField Content/PosadkaData/runtime
// CPU-время std::clock на комплект из четырёх стоек, без шага решателя Soft.
// Сравниваем с полным полем текущей версии, заголовки других ревизий не нужны.
#include "HubTyre.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include <cstring>
#include <ctime>
#include <iomanip>
#include <limits>

namespace
{
using namespace PosadkaDamage;
using PosadkaSoft::Vec;

void Require(bool Pass,const char* Reason)
{
    if (!Pass) throw std::runtime_error(Reason);
}

struct Stats
{
    unsigned Frames=0,Points=0,Runs=0;
    double Sparse=0.,WithCopy=0.,Full=0.,Sum=0.;
    template<class Call> double Time(int N,Call F)
    {
        const auto Start=std::clock();
        for (int I=0;I<N;++I) Sum+=F();
        return 1.e6*(std::clock()-Start)/(double(N)*CLOCKS_PER_SEC);
    }
};

void Run(int Id,const std::filesystem::path& Root,Stats& Result)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    Bodies Car;
    const auto File=Root/(std::string(Bodies::File(Model.Base))+".soft");
    Require(Car.Load(Model.Base,ReleaseMesh::Read(File)) && Car.Select(Model.Base,Id),"load body");
    auto& F=Car.Grid;
    auto& Body=Car.Shell();
    auto& Wear=Car.Panels().Wear;

    Point Sites[4],Custom[4],D[4];
    PosadkaStance::Motion Ride;
    Ride.Applied.Value={110,4,5,3,2,4};
    Ride.Drop=Ride.Applied.Drop();
    Ride.Pivot=HubTyre::Centre(Id,0).Z;
    for (int I=0;I<4;++I)
    {
        Sites[I]=StrutSite(I,HubTyre::Centre(Id,I));
        // Те же оси и обратное преобразование наклонённого кузова, что в AlignMounts.
        const auto P=Sites[I];
        const auto Q=Ride.Body({P.X,P.Y+Ride.Side(I),P.Z},true);
        Custom[I]={Q.X,Q.Y,Q.Z};
    }
    Field Empty;
    Require(!Empty.SampleStruts(Body.Rest(),Sites,D),"unbound field");
    auto Invalid=Body.Positions();
    Invalid.back().Z=std::numeric_limits<double>::quiet_NaN();
    Require(!F.SampleStruts(Invalid,Sites,D),"invalid frame");
    Invalid.pop_back();
    Require(!F.SampleStruts(Invalid,Sites,D),"short frame");
    const auto First=Sites[0];
    Sites[0].X=std::numeric_limits<double>::quiet_NaN();
    Require(!F.SampleStruts(Body.Rest(),Sites,D),"invalid site");
    Sites[0]=First;

    for (const auto& S:Bench)
    {
        Car.Repair();
        const Vec P{S.Centre.X,S.Centre.Y,S.Centre.Z},N{S.Normal.X,S.Normal.Y,S.Normal.Z};
        Body.Hit(P,N,S.Speed,S.Radius,S.Slip);
        Wear.Scratch(P,N,S.Slip,S.Speed,S.Radius);
        if (S.Slip!=0.)
        {
            // Пересечение борозды со стойкой даже на коротком кузове Tico.
            const Vec Start{-Sites[1].Y*.01,Sites[1].Z*.01,Sites[1].X*.01+.08};
            Wear.Scratch(Start,{1,0,0},12.,7.,.19);
        }
        for (int Tick=0;Tick<=24;++Tick)
        {
            if (Tick) Body.Step(1./120.);
            if (Tick>4 && Tick!=12 && Tick!=24) continue;
            const auto& State=Body.Positions();
            const auto Display=F.Texels;
            F.CopyScratches(Wear);
            const Point Edges[4]={{-275,-100,-5},{125,0,105},{225,100,170},{287,111,181}};
            Point Tuned[4],Boundary[4];
            Require(F.SampleStruts(State,Sites,D) && F.SampleStruts(State,Custom,Tuned) &&
                F.SampleStruts(State,Edges,Boundary),"sparse update");
            Require(Display.size()==F.Texels.size() &&
                !std::memcmp(Display.data(),F.Texels.data(),Display.size()*sizeof(Pixel)),"texture modified");
            Require(Car.Refresh(),"full update");
            const auto Compare=[&](const Point (&At)[4],const Point (&Values)[4])
            {
                for (int I=0;I<4;++I)
                {
                    const auto A=F.At(At[I]),B=Values[I];
                    if (A.X!=B.X || A.Y!=B.Y || A.Z!=B.Z)
                    {
                        std::cerr<<"id="<<Id<<" tick="<<Tick<<" corner="<<I<<" error_cm="<<(A-B).Length()<<'\n';
                        throw std::runtime_error("field mismatch");
                    }
                    ++Result.Points;
                }
            };
            Compare(Sites,D);
            Compare(Custom,Tuned);
            Compare(Edges,Boundary);
            ++Result.Frames;
            // Один фронтальный удар и один скользящий на каждую машину.
            if (Tick!=4 || (&S!=&Bench[3] && &S!=&Bench[4])) continue;
            const auto ReadStruts=[&]()
            {
                Require(F.SampleStruts(State,Sites,D),"sample");
                return D[0].X+D[1].Y+D[2].Z+D[3].X;
            };
            Result.Sparse+=Result.Time(250,ReadStruts);
            Result.WithCopy+=Result.Time(250,[&](){F.CopyScratches(Wear);return ReadStruts();});
            Result.Full+=Result.Time(5,[&]()
            {
                Require(Car.Refresh(),"refresh");
                return F.At(Sites[0]).X+F.At(Sites[1]).Y+F.At(Sites[2]).Z+F.At(Sites[3]).X;
            });
            ++Result.Runs;
        }
    }
}
}

int main(int argc,char** argv)
try
{
    if (argc!=2) return 2;
    Stats Result;
    for (int Id=0;Id<PosadkaLineup::Count;++Id) Run(Id,argv[1],Result);
    Require(Result.Runs && std::isfinite(Result.Sum),"no samples");
    std::cout<<"cars,states,points,runs,sparse_us,sparse_and_copy_us,refresh_and_at_us,checksum\n"
        <<std::setprecision(9)<<PosadkaLineup::Count<<','<<Result.Frames<<','<<Result.Points<<','<<Result.Runs
        <<','<<Result.Sparse/Result.Runs<<','<<Result.WithCopy/Result.Runs<<','<<Result.Full/Result.Runs<<','<<Result.Sum<<'\n';
    return std::cout.flush() ? 0 : 2;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
