// c++ -std=c++20 -O1 unreal/Tests/TwelveShell.cpp -o TwelveShell && ./TwelveShell
#include "../Source/Posadka35/PosadkaBodies.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int Argc,char** Argv)
{
    using PosadkaDamage::Bodies;
    using PosadkaDamage::Field;
    using PosadkaSoft::Vec;
    constexpr int Id=PosadkaLineup::Twelve,Base=PosadkaLineup::Cars[Id].Base;
    static_assert(Base==4 && PosadkaLineup::Cars[Id].Source==Base);
    const std::string Dir=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime";
    std::ifstream In(Dir+"/partner.soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    Bodies Garage;
    assert(Garage.Load(Base,Data) && Garage.Select(Base,Id));
    const auto& Grid=Garage.Shell().Rest();
    const auto At=[&](int I,int J,int K){return Grid[I+Field::NX*(J+Field::NY*K)];};
    const auto Close=[](double A,double B){return std::abs(A-B)<.001;};
    assert(Close(Grid.front().Z,-2.035) && Close(Grid.back().Z,2.135));
    assert(Close(Grid.back().Z-Grid.front().Z,4.17));
    assert(Close(At(0,0,8).X,-.84) && Close(At(6,0,8).X,.84));
    // Заднее стекло от полки под спойлером до крыши. Край капота,
    // щит передка и верхняя точка крыши из собранных панелей.
    for (const auto& S:{Vec{0,1.042,-1.81},Vec{0,1.342,-1.41},Vec{0,1.413,-1.18},
                        Vec{0,1.435,-.22},Vec{0,.972,1.002},Vec{0,.718,2.135}})
    {
        bool Found=false;
        for (int K=0;K<Field::NZ;++K)
        {
            const auto P=At(3,4,K);
            if (Close(P.Z,S.Z) && Close(P.Y,S.Y)) Found=true;
        }
        assert(Found);
    }
    for (int K=0;K<Field::NZ;++K)
    for (int J=0;J<Field::NY;++J)
    for (int I=0;I<Field::NX;++I)
    {
        const auto P=At(I,J,K);
        assert(Close(P.X,-At(Field::NX-1-I,J,K).X));
        assert(Close(P.Y,At(0,J,K).Y) && Close(P.Z,At(0,0,K).Z));
        if (I) assert(P.X>At(I-1,J,K).X+.10);
        if (J) assert(P.Y>At(I,J-1,K).Y+.08);
        if (K) assert(P.Z>At(I,J,K-1).Z+.08);
    }
    // После укорочения свеса малый удар в нос не должен вызывать
    // самопроизвольного смятия или разрыва связей над пятой дверью.
    Garage.Shell().Hit({-.58,.45,2.135},{0,0,-1},1.6,.19);
    for (int I=0;I<30 && Garage.Shell().Active();++I)
    {
        Garage.Shell().Step(1./60.);
        for (int N=0;N<6*Field::NX*Field::NY;++N)
            assert((Grid[N]-Garage.Shell().Positions()[N]).Squared()<.0001);
    }
    assert(!Garage.Shell().Active() && !Garage.Shell().BrokenBeams());
    Garage.Repair();
    for (const double End:{-2.035,2.135})
    {
        const double Sign=End<0 ? 1. : -1.;
        Garage.Shell().Hit({0,.51,End},{0,0,Sign},18.,.34);
        Garage.Shell().Step(.15);
        assert(Garage.Refresh());
        const auto Dent=Garage.Grid.At({End*100.,0,51.}).X*Sign;
        assert(Dent>5. && Dent<150.);
        assert(Garage.Select(Base) && !Garage.Damaged() && Close(Garage.Shell().Rest().front().Z,-2.22));
        assert(Garage.Select(Base,PosadkaLineup::Ten) && !Garage.Damaged());
        assert(Garage.Select(Base,Id) && Garage.Damaged());
        assert(Close(Garage.Grid.At({End*100.,0,51.}).X*Sign,Dent));
        Garage.Repair();
        assert(!Garage.Damaged() && Garage.Grid.At({End*100.,0,51.}).Length()==0.);
    }
    std::cout<<"2112: "<<Grid.size()<<" nodes, 417 cm shell, roof, hatch, impacts and reset OK\n";
}
