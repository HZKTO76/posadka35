// c++ -std=c++20 -O2 unreal/Tests/Roadblock.cpp -o /tmp/block && /tmp/block
#include "../Source/Posadka35/PosadkaRoadblock.h"
#include "../Source/Posadka35/PosadkaTyreDamage.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaRoadblock;
using PosadkaPursuit::Chase;
using PosadkaPursuit::Locate;
constexpr auto Accept=[](const Pose&){return true;};

void Timeline()
{
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{1200,0,14,1200}},{{1,1,405}},1200,false});
    Occupant P{300,0,0,0,0};
    Chase C;
    C.Ahead=Locate(F,P);
    Block B;
    for (int I=0;I<3;++I)
    {
        C.SetStars(I);
        B.Advance(.1,F,C,P,Accept);
        assert(!B.Active() && B.Distance<0.);
    }
    C.SetStars(3);
    B.Advance(.1,F,C,P,[](const Pose&){return false;});
    assert(!B.Active() && B.Wait>0.);
    auto& Car=F.Slots[0];
    Car.Path=0;
    Car.Car=F.Roads[0].Sample(429,1);
    for (int I=0;I<12;++I) B.Advance(.1,F,C,P,Accept);
    assert(B.Active() && std::abs(B.Along-405.)>=24. && std::abs(B.Along-429.)>16.);
    assert(B.Distance>75. && B.Distance<180. && B.Reach==0.);
    const double X=B.Origin.X;
    assert(B.Barrier({X-3,0,0},{X-2,0,0}));
    assert(!B.Barrier({X-2,0,0},{X-3,0,0}));
    assert(!B.Barrier({X-3,-3,0},{X-2,-3,0}));
    Car.S=B.Along-9.;
    Car.Car.Speed=16.;
    B.SlowTraffic(F);
    assert(Car.Car.Brake && !Car.Car.Speed);
    P.X=X-40;
    B.Advance(.1,F,C,P,Accept);
    assert(B.Reach==0.);
    P.Vx=18.;
    B.Advance(.1,F,C,P,Accept);
    assert(B.Reach>0. && B.Reach<1.);
    const double Before=B.Reach;
    B.Advance(0.,F,C,P,Accept);
    assert(B.Reach==Before);
    for (int I=0;I<6;++I) B.Advance(.1,F,C,P,Accept);
    assert(B.Reach==1.);
    P.X=X+4.;
    B.Advance(.1,F,C,P,Accept);
    assert(B.Active() && B.Distance<0.);
    P.X=X+33.;
    B.Advance(.1,F,C,P,Accept);
    assert(!B.Active() && B.Wait>0. && !B.Reach);
    C.Ahead=Locate(F,P);
    B.Advance(.1,F,C,P,Accept);
    assert(!B.Active());
    B.Reset();
    B.Advance(.1,F,C,P,Accept);
    assert(B.Active());
    C.SetStars(2);
    B.Advance(.1,F,C,P,Accept);
    assert(!B.Active() && B.Wait==0.);
    C.SetStars(5);
    B.Advance(.1,F,C,P,Accept);
    assert(B.Active());
    P.Foot=true;
    B.Advance(.1,F,C,P,Accept);
    assert(!B.Active());
}

void Contact()
{
    Block B;
    B.Path=0;
    assert(!B.Crossed(0,{StripX,StartY,true}));
    B.Wheels={};
    B.Reach=B.PreviousReach=1.;
    PosadkaTyres::Damage Tyres;
    // Переднее левое проходит ленту за кадр, правое объезжает.
    // Два задних колеса пролетают над иглами и приземляются после.
    for (int I=0;I<4;++I)
    {
        const double Y=I==1 ? EndY-.3 : -.71;
        assert(!B.Crossed(I,{StripX-3.,Y,I!=2}));
        if (B.Crossed(I,{StripX+3.,Y,I!=3})) assert(Tyres.Pierce(I));
    }
    assert(Tyres.Mask==1);
    assert(!B.Crossed(3,{StripX+3.,0.,true}));
    assert(B.Crossed(3,{StripX-3.,0.,true}));
    B.Wheels={};
    assert(!B.Crossed(1,{StripX-.12,StartY,true}));
    assert(B.Crossed(1,{StripX+.12,StartY,true}));
    assert(B.Crossed(2,{StripX,EndY,true}));
    assert(!B.Crossed(0,{StripX,StartY+.20,true}));
    // За кадр шина проходит 2 м. При снижении с 20 см в середине пути
    // достаёт до шипа (12.3 см), при снижении с 60 см перелетает его.
    B.Wheels={};
    for (int I=0;I<4;++I)
    {
        const double Height=I%2 ? .6 : .2;
        assert(!B.Crossed(I,{StripX-1.,StartY,I>=2,I>=2 ? 0. : Height}));
        assert(B.Crossed(I,{StripX+1.,StartY,I<2,I<2 ? 0. : Height})==(I%2==0));
    }
    // Раскрытие под колесом и отсутствие ложных проколов до выхода игл.
    B.Wheels={};
    B.PreviousReach=0.;
    B.Reach=.1;
    assert(!B.Crossed(1,{StripX,-.73,true}));
    B.PreviousReach=.1;
    B.Reach=.9;
    assert(B.Crossed(1,{StripX,-.73,true}));
    B.Wheels={};
    B.PreviousReach=0.;
    B.Reach=.23;
    assert(!B.Crossed(0,{StripX-.2,StartY,true}));
    assert(!B.Crossed(0,{StripX+1.,StartY,true}));
    B.Reset();
    assert(!B.Active() && !B.Wheels[0].Ground);
}

void Geometry()
{
    int Count=0;
    auto Face=[&](Vec A,Vec B,Vec C,unsigned RGB)
    {
        const Vec U{B.X-A.X,B.Y-A.Y,B.Z-A.Z},V{C.X-A.X,C.Y-A.Y,C.Z-A.Z};
        const double N=U.X*V.Y-U.Y*V.X;
        assert(RGB && Sq(U.Y*V.Z-U.Z*V.Y,U.Z*V.X-U.X*V.Z)+N*N>1.e-16);
        for (auto P:{A,B,C}) assert(P.Z>=0 && P.Z<1. && P.Y>=EndY-.11 && P.Y<3.);
        ++Count;
    };
    Barriers(Face);
    assert(Count>200);
    int Size=0;
    for (double T:{0.,.25,.5,.75,1.})
    {
        Count=0;
        Strip(T,Face);
        assert(Count>500 && (!Size || Size==Count));
        Size=Count;
    }
}

void Kharovsk(const char* File)
{
    std::ifstream In(File,std::ios::binary);
    const std::vector<std::uint8_t> Buf{std::istreambuf_iterator<char>(In),{}};
    Flow F;
    assert(F.Load(Buf.data(),Buf.size()));
    int Total=0;
    Chase C;
    C.SetStars(5);
    for (int I=0;I<int(F.Roads.size());++I)
    {
        const auto& R=F.Roads[I];
        for (double S=0.;S<R.Length;S+=55.)
        {
            const auto P=PosadkaTraffic::Body(R.Sample(S,6));
            C.Ahead={I,S,0.,1.};
            Block B;
            B.Advance(.1,F,C,P,Accept);
            if (!B.Active()) continue;
            assert(B.Path==I && B.Distance>54. && B.Distance<=180.);
            for (const auto& J:R.Lights)
                assert(std::abs(R.Loop ? std::remainder(J.Gap-B.Along,R.Length) : J.Gap-B.Along)>=24.-1.e-6);
            ++Total;
        }
    }
    assert(Total>20);
    std::cout<<Total<<" safe locations on "<<F.Roads.size()<<" routes\n";
}
}
int main(int argc,char** argv)
{
    Timeline();
    Contact();
    Geometry();
    Kharovsk(argc>1 ? argv[1] : "unreal/Content/PosadkaData/runtime/traffic.bin");
    std::cout<<"Roadblock OK: levels, sight line, bypass, cooldown, geometry, swept wheel contacts\n";
}
