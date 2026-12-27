// Проверка взаимодействия потока и ДПС на реальной сети и отбор постов
// на каждом 55-м метре. Высоты и препятствия проверяет движок отдельно.
#include "../Source/Posadka35/PosadkaRoadblock.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaTraffic;
using PosadkaPursuit::Chase;
using PosadkaRoadblock::Block;

void Placements(const Flow& F,double Wet,double Speed)
{
    Chase C;
    C.SetStars(3);
    C.InSight=true;
    int Placed=0,Total=0;
    const double Required=PosadkaRoadblock::Warning(Speed,Wet);
    double Min=1.e9;
    for(int I=0;I<int(F.Roads.size());++I)
    {
        const auto& R=F.Roads[I];
        for(double S=0.;S<R.Length;S+=55.)
        {
            ++Total;
            C.Ahead={I,S,0.,1.};
            auto P=R.Sample(S,3);
            P.Speed=Speed;
            Block B;
            B.Advance(Flow::Tick,F,C,Body(P),[](const Pose&){return true;},Wet);
            if(!B.Active()) continue;
            ++Placed;
            assert(B.Distance+1.e-6>=Required && B.Distance<=210.01);
            Min=std::min(Min,B.Distance);
        }
    }
    if(Required>210.) assert(!Placed);
    else assert(Placed>0);
    std::cout<<"roadblock wet="<<Wet<<" km/h="<<Speed*3.6<<" placed="<<Placed<<"/"<<Total
             <<" min="<<(Placed ? Min : 0.)<<" m required="<<Required<<" m\n";
}

void Mix(Flow& F,int FPS,double Wet,const std::array<Occupant,6>& Starts)
{
    int Checks=0;
    for(const auto& P:Starts)
    {
        F.Reset(P);
        Chase C;
        C.SetStars(5);
        C.Advance(0.,F,P,nullptr,false,Wet);
        assert(C.Count()==5);
        for(int I=0;I<15*FPS;++I)
        {
            std::array<Occupant,5> Police{};
            std::size_t N=0;
            for(const auto& A:C.Units) if(A.Active()) Police[N++]=Body(A.Car);
            F.Advance(1./FPS,P,nullptr,Wet,{Police.data(),N});
            C.Advance(1./FPS,F,P,nullptr,false,Wet);
            for(const auto& A:C.Units) if(A.Active())
            {
                for(const auto& B:F.Slots) if(B.Active())
                {
                    ++Checks;
                    assert(!Touch(A.Car,Body(B.Car)));
                }
                for(const auto& B:C.Units)
                    if(&B!=&A && B.Active()) assert(!Touch(A.Car,Body(B.Car)));
            }
        }
    }
    assert(Checks>0);
    std::cout<<"traffic wet="<<Wet<<" fps="<<FPS<<" pairs="<<Checks<<" overlap=0\n";
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==2);
    std::ifstream File(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    Flow F;
    assert(F.Load(Bytes.data(),Bytes.size()));
    std::array<Occupant,6> Starts{};
    for(int I=0;I<5;++I)
    {
        auto& P=Starts[I];
        std::cin>>P.X>>P.Y>>P.Heading;
        assert(std::cin);
    }
    Starts.back()=CrossingStart;
    for(double Wet:{0.,1.})
    {
        for(double Speed:{30.,35.,40.}) Placements(F,Wet,Speed);
    }
    for(double Wet:{0.,1.}) for(int FPS:{30,60,120}) Mix(F,FPS,Wet,Starts);
}
