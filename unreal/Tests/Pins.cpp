// c++ -std=c++17 Tests/Pins.cpp -o pins
// --project читает W H eyeXYZ targetXYZ FOV, затем строки Section Axle XYZ Fixed.
#include "../Source/Posadka35/PosadkaPins.h"

#include <cassert>
#include <iostream>
#include <string>

using namespace PosadkaPins;
using PosadkaOrbit::Shot;

static void Check(const std::vector<Mark>& Marks, double W, double H)
{
    for (std::size_t I=0; I<Marks.size(); ++I)
    {
        const Mark& M = Marks[I];
        assert(M.X >= 21 && M.X <= W-21 && M.Y >= 123 && M.Y <= H-134);
        assert(Pick(Marks,M.X,M.Y) == static_cast<int>(I));
        assert(Pick(Marks,M.X+20.99,M.Y) == static_cast<int>(I));
        for (std::size_t J=0; J<I; ++J)
            assert(std::hypot(M.X-Marks[J].X,M.Y-Marks[J].Y) >= 43);
    }
}

static int ProjectInput()
{
    double W,H;
    Shot S;
    if (!(std::cin >> W >> H >> S.Eye.X >> S.Eye.Y >> S.Eye.Z >>
          S.Target.X >> S.Target.Y >> S.Target.Z >> S.Fov)) return 2;
    std::vector<Anchor> Points;
    Anchor A;
    while (std::cin >> A.Section >> A.Axle >> A.Point.X >> A.Point.Y >> A.Point.Z >> A.Fixed)
        Points.push_back(A);
    const auto Pins = Project(Points,S,W,H);
    Check(Pins,W,H);
    for (const auto& M : Pins)
        std::cout << M.Section << ' ' << M.Axle << ' ' << M.X << ' ' << M.Y << '\n';
    return std::cin.eof() ? 0 : 2;
}

int main(int Argc, char** Argv)
{
    if (Argc == 2 && std::string(Argv[1]) == "--project") return ProjectInput();
    // Привязки кузова из showroom.js и штатные центры колёс с крышками.
    const std::vector<Anchor> Points = {
        {0,-1,{0,0,147}}, {1,-1,{134,0,89}}, {2,-1,{209,57,65}}, {3,-1,{216,38.9,44}},
        {4,-1,{213.6,0,17.3}}, {5,-1,{204,73,32}}, {6,-1,{132,79,74}}, {7,-1,{63,87,104}},
        {8,-1,{0,79,23}}, {9,-1,{-124,79,74}}, {10,-1,{-205,75,34}}, {11,-1,{-206,69,69}},
        {12,-1,{-194,0,149}}, {13,-1,{-204,0,111}}, {14,-1,{-208,0,85}}, {15,-1,{-212,32,56}},
        {16,-1,{-212,-32,56}}, {17,-1,{-217,0,43.8}}, {18,-1,{-219,0,17}}, {19,-1,{-220,46,24.5}},
        {20,0,{127.5,76.7,28.08}}, {20,1,{-115.5,76.8,28.08}}
    };
    const Shot Front{{500,0,70},{0,0,70},90}, Rear{{-500,0,70},{0,0,70},90};
    for (const auto& M : Project(Points,Front,1280,720)) assert(M.Section < 8 && M.Axle == -1);
    for (const auto& M : Project(Points,Rear,1280,720)) assert(!M.Section || (M.Section >= 10 && M.Axle == -1));
    const auto Center = Project({{0,-1,{220,0,70}},{1,-1,{218,0,70}}},Front,1280,720);
    assert(Center.size() == 1 && Center[0].Section == 0);
    assert(Pick(Center,640,381) == 0 && Pick(Center,640,381.01) == -1);
    assert(Project({{0,-1,{700,0,70}}},Front,1280,720).empty());
    const Shot Side{{0,600,70},{0,0,70},60};
    const auto Near = Project({{0,-1,{128,87,28}},Points[20]},Side,1280,720);
    assert(Near.size() == 1 && Near[0].Axle == 0);
    assert(Project({{0,-1,{0,-79,48},true}},Side,1280,720).empty());
    Shot Reverse = Side;
    Reverse.Eye.Y *= -1;
    const auto Opposite = Project(Points,Reverse,1280,720);
    const auto Normal = Project(Points,Side,1280,720);
    assert(Normal.size() >= 7 && Normal.size() == Opposite.size());
    for (std::size_t I=0; I<Normal.size(); ++I)
    {
        assert(Normal[I].Section == Opposite[I].Section && Normal[I].Axle == Opposite[I].Axle);
        assert(std::abs(Normal[I].X + Opposite[I].X - 1280) < 1e-6);
    }
    const std::vector<Anchor> Pipe{{1,-1,{-220,46,24.5},true},{2,-1,{-220,46,24.5}}};
    const auto Fixed = Project(Pipe,{{-500,-80,70},{0,0,70},60},1280,720);
    assert(Fixed.size() == 2);
    PosadkaOrbit::Camera Rig;
    const auto Overview = Project(Points,Rig.Tick(0),1280,720);
    assert(Overview.size() >= 6 && Overview[0].Axle == 0 && Overview[1].Axle == 1);
    for (int I=0; I<720; ++I)
    {
        Rig.Orbit(0.018,I<360 ? 0.002 : -0.002);
        const auto S = Rig.Tick(1.0/60);
        Check(Project(Points,S,1280,720),1280,720);
        Check(Project(Points,S,1920,1080),1920,1080);
    }
    std::cout << "Pins OK, overview " << Overview.size() << ", 1440 projected frames\n";
}
