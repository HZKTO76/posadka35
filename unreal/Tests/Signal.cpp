// c++ -std=c++20 unreal/Tests/Signal.cpp -o signal
// Для сверки с браузерным светофором запустите node tools/test/unreal-signal.mjs ./signal
#include "../Source/Posadka35/PosadkaSignal.h"

#include <cassert>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace PosadkaSignal;

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--samples")
    {
        std::cout << std::setprecision(15);
        for (const Post& P : Posts)
            std::cout << P.X << ' ' << P.Y << ' ' << P.Z << ' ' << P.Yaw << ' ' << P.Axis << ' '
                      << LensX << ' ' << LensZ[0] << ' ' << LensZ[1] << ' ' << LensZ[2] << '\n';
        double Seconds;
        while (std::cin >> Seconds)
            std::cout << Lamps(At(Seconds,1)) << ' ' << Stop(Seconds,1) << ' '
                      << Lamps(At(Seconds,2)) << ' ' << Stop(Seconds,2) << '\n';
        return std::cin.eof() ? 0 : 1;
    }

    for (int Axis : {-1,0,3})
    {
        assert(At(0.,Axis) == Color::Off && Lamps(At(0.,Axis)) == 0);
        assert(!Stop(0.,Axis) && !Stop(20.,Axis));
    }
    assert(At(0.,1) == Color::Green && At(0.,2) == Color::Red);
    assert(At(std::nextafter(14.,0.),1) == Color::Green);
    assert(At(14.,1) == Color::Yellow && Stop(14.,1));
    assert(At(std::nextafter(17.,0.),1) == Color::Yellow);
    assert(At(17.,1) == Color::Red);
    assert(At(34.6,1) == Color::Red);
    assert(At(std::nextafter(34.6,36.),1) == Color::RedYellow);
    assert(At(35.,1) == Color::RedYellow && Stop(35.,1));
    assert(At(36.,1) == Color::Green);
    assert(At(17.,2) == Color::RedYellow && Stop(17.,2));
    assert(At(18.,2) == Color::Green && !Stop(18.,2));
    assert(At(32.,2) == Color::Yellow && At(35.,2) == Color::Red);
    for (int Frame = 0; Frame < 10*36*60; ++Frame)
    {
        const double Seconds = Frame / 60.;
        assert(At(Seconds,2) == At(Seconds+18.,1));
        assert(Stop(Seconds,1) || Stop(Seconds,2));
        for (int Axis : {1,2})
            assert(Stop(Seconds,Axis) == (Lamps(At(Seconds,Axis)) != 4));
    }
    std::cout << "Signal OK, 10 cycles at 60 Hz\n";
}
