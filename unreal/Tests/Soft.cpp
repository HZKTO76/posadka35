// c++ -std=c++20 -O3 unreal/Tests/Soft.cpp -o soft
// ./soft --trace saray.soft Гц кадров x y z nx ny nz скорость_м_с полуширина_м
#include "../Source/Posadka35/PosadkaSoft.h"
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>

using namespace PosadkaSoft;

static int Trace(Body& B, int Argc, char** Argv)
{
    auto Val=[&](int I,double D){return Argc>I ? std::atof(Argv[I]) : D;};
    const double Fps=Val(3,60), Frames=Val(4,60);
    if (!(Fps>0 && Fps<=2200 && Frames>=1 && Frames<=2200)) return 3;
    B.Hit({Val(5,0),Val(6,.5),Val(7,2.15)}, {Val(8,0),Val(9,0),Val(10,-1)}, Val(11,20),Val(12,.22));
    for (int Frame=0; Frame<Frames; ++Frame)
    {
        for (std::size_t I=0; I<B.Rest().size(); ++I)
        {
            Vec D=B.Positions()[I]-B.Rest()[I];
            std::cout<<D.X<<' '<<D.Y<<' '<<D.Z<<' ';
        }
        std::cout<<'\n';
        B.Step(1./Fps);
    }
    return std::cout.flush() ? 0 : 4;
}

static Vec Shift(const Body& B,int I)
{
    return B.Positions()[I]-B.Rest()[I];
}

static double Largest(const Body& B, bool Center=false)
{
    double Distance=0;
    for (int I=0; I<700; ++I)
    {
        const Vec R=B.Rest()[I];
        if (Center && (std::abs(R.X)>.4 || std::abs(R.Z)>.4)) continue;
        const double D=Shift(B,I).Squared();
        assert(std::isfinite(D) && D<2.25*2.25 && B.Positions()[I].Y>.0249);
        Distance=std::max(Distance,D);
    }
    return std::sqrt(Distance);
}

static double Difference(const Body& B,const std::vector<Vec>& P)
{
    double D=0;
    for (int I=0; I<700; ++I) D=std::max(D,(B.Positions()[I]-P[I]).Squared());
    return std::sqrt(D);
}

static double Settle(Body& B,int Fps=60)
{
    double Peak=0;
    for (int Frame=0; Frame<Fps && B.Active(); ++Frame)
    {
        B.Step(1./Fps);
        Peak=std::max(Peak,Largest(B));
    }
    assert(!B.Active());
    const auto Stop=B.Positions();
    B.Step(2.);
    assert(Difference(B,Stop)==0);
    return Peak;
}

static void Test(Body& B,std::vector<std::uint8_t> Data)
{
    const Vec Front{0,.52,2.15}, Back{0,.52,-2.15}, In{0,0,-1};
    assert(B.Rest().size()==700 && Largest(B)==0 && !B.Active());
    B.Hit(Front,{},30,.15);
    B.Hit(Front,In,1,2);
    B.Hit(Front,In,30,0);
    assert(!B.Active() && !B.Load({}));
    B.Hit(Front,In,20,2);
    assert(B.Active() && Largest(B)==0);
    B.Step(1./4400);
    assert(Largest(B)==0);
    B.Step(1./4400);
    assert(Largest(B)>0);
    // Неудачная загрузка не должна менять уже работающий экземпляр.
    const auto Working=B.Positions();
    for (int I:{0,4,8,12,16+15,16+700*16+1,16+700*16+11})
    {
        Data[I]^=0x80;
        assert(!B.Load(Data) && B.Active() && Difference(B,Working)==0);
        Data[I]^=0x80;
    }
    assert(!B.Load(std::span(Data).first(Data.size()-1)));
    double Previous=0;
    for (double Speed:{4.,10.,20.,30.})
    {
        B.Reset();
        assert(Largest(B)==0);
        B.Hit(Front,In,Speed,2);
        const double Peak=Settle(B);
        const double Rest=Largest(B);
        assert(Rest>Previous+.015 && Peak>=Rest);
        Previous=Rest;
        assert(Largest(B,true)<.09 && std::abs(Shift(B,17).Z)<.06);
        std::cout<<"Wall "<<Speed<<" m/s, peak "<<Peak<<" m, permanent "<<Rest<<" m\n";
    }

    constexpr int Nose=19*35+2*7;
    B.Reset();
    B.Hit({-.22,.52,2.15},In,19.4,.19);
    const double Peak=Settle(B,120);
    assert(Peak>Largest(B)+.04 && Shift(B,Nose+1).Z<-.28 && std::abs(Shift(B,Nose+6).Z)<.1);
    const auto Stop=B.Positions();
    for (int Rate:{24,60,144})
    {
        B.Reset();
        B.Hit({-.22,.52,2.15},In*2,19.4,.19);
        Settle(B,Rate);
        assert(Difference(B,Stop)<1e-9);
    }

    // Знак скольжения направляет складку к крылу. Шаг рендера не должен
    // менять траекторию опоры и накопленную пластическую деформацию.
    B.Reset();
    B.Hit({-.22,.52,2.15},In,19.4,.19,std::numeric_limits<double>::quiet_NaN());
    Settle(B);
    assert(Difference(B,Stop)<1e-9);
    Body Sliding=B;
    Sliding.Reset();
    Sliding.Hit({.22,.58,2.15},In,16.,.16,-12.);
    Settle(Sliding,24);
    const auto Fold=Sliding.Positions();
    for (int Rate:{60,144})
    {
        Sliding.Reset();
        Sliding.Hit({.22,.58,2.15},In,16.,.16,-12.);
        Settle(Sliding,Rate);
        assert(Difference(Sliding,Fold)<1e-9);
    }
    // На крыше нет горизонтальной касательной. Скольжение по дороге
    // не должно сдвигать капот вдоль произвольной поперечной оси.
    Sliding.Reset();
    Sliding.Hit({0,1.5,.1},{0,-1,0},7.,.65);
    Settle(Sliding);
    const auto Roof=Sliding.Positions();
    Sliding.Reset();
    Sliding.Hit({0,1.5,.1},{0,-1,0},7.,.65,20.);
    Settle(Sliding);
    assert(Difference(Sliding,Roof)<1e-9);

    // Повторные удары в разные панели и сохранение предыдущей складки.
    B.Hit(Back,{0,0,1},17,.26);
    Settle(B);
    assert(Shift(B,17).Z>.2 && Shift(B,Nose+1).Z<-.25);
    B.Hit({-.83,.57,.12},{1,0,0},16,.27);
    Settle(B);
    assert(Shift(B,8*35+14).X>.12 && Shift(B,17).Z>.15 && Shift(B,Nose+1).Z<-.25);
    B.Reset();
    B.Hit({-.71,.6,2.15},{.22,0,-.98},19.4,.285);
    Settle(B);
    assert(Shift(B,Nose).Z<-.4 && std::abs(Shift(B,Nose+6).Z)<.06);
    B.Reset();
    for (int I=0; I<4; ++I)
    {
        B.Hit(Front,In,32,.15);
        Settle(B);
        assert(Largest(B,true)<.12 && Largest(B)<1.5);
    }
    assert(B.Load(Data) && Largest(B)==0 && !B.Active());
    std::cout<<"Soft OK, 700 nodes, 8363 beams, offset / side / rear, repeat, 24-144 Hz, sleep\n";
}

static void Bench(Body& B)
{
    using Clock=std::chrono::steady_clock;
    double Ms=0;
    int Frames=0;
    for (int I=0; I<6; ++I)
    {
        B.Reset();
        B.Hit({-.22,.52,2.15},{0,0,-1},19.4,.19);
        const auto Start=Clock::now();
        while (B.Active()) { B.Step(1./60); ++Frames; }
        Ms+=std::chrono::duration<double,std::milli>(Clock::now()-Start).count();
    }
    std::cout<<Frames<<" active steps, "<<Ms/Frames<<" ms per 1/60 s of solver time\n";
}

int main(int Argc,char** Argv)
{
    const bool Movie=Argc>1 && std::string(Argv[1])=="--trace";
    const bool Time=Argc>1 && std::string(Argv[1])=="--bench";
    const int Path=Movie || Time ? 2 : 1;
    std::ifstream In(Argc>Path ? Argv[Path] : "unreal/Content/PosadkaData/runtime/saray.soft",std::ios::binary);
    std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    Body B;
    if (!B.Load(Data)) return 2;
    if (Movie) return Trace(B,Argc,Argv);
    if (Time) Bench(B);
    else Test(B,Data);
}
