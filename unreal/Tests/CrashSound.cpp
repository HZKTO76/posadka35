// c++ -std=c++20 -O2 unreal/Tests/CrashSound.cpp -o crashsound
// ./crashsound --wav hit.wav [скорость_м_с] [полуширина_м]
#include "../Source/Posadka35/PosadkaCrashSound.h"
#include "../Source/Posadka35/PosadkaMotor.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using PosadkaSound::Impact;
using Samples = std::vector<int16_t>;
constexpr int Rate = Impact::Rate;
static_assert(Rate == PosadkaDrive::Motor::Rate);

static Samples Render(double Speed, double Width, int Block = PosadkaDrive::Motor::Block)
{
    Impact Sound;
    Samples Out(2 * Rate);
    Sound.Hit(Speed, Width);
    for (int I = 0; I < 2 * Rate; I += Block)
        Sound.Mix(Out.data() + I, std::min(Block, 2 * Rate - I));
    return Out;
}

static double Rms(const Samples& S, int StartMS, int EndMS)
{
    const int A = StartMS * Rate / 1000, B = EndMS * Rate / 1000;
    double Square = 0;
    for (int I = A; I < B; ++I) Square += double(S[I]) * S[I];
    return std::sqrt(Square / (B - A));
}

static void Check()
{
    const auto Pole = Render(20, .22), Wall = Render(20, 2), Bump = Render(3, .22);
    assert(Pole == Render(20, .22, 2 * Rate));
    assert(Pole == Render(20, .22, 137));
    assert(Pole != Wall && Rms(Pole, 0, 200) > 2 * Rms(Bump, 0, 200));
    assert(Rms(Pole, 220, 350) > Rms(Bump, 220, 350) * 3);
    assert(Rms(Pole, 500, 800) > 10 && Rms(Pole, 1500, 2000) == 0);
    int Peak = 0;
    for (int X : Pole) Peak = std::max(Peak, std::abs(X));
    assert(Peak > 10000 && Peak < 32767);

    // В отсутствие удара исходный сигнал двигателя должен пройти побитно.
    Impact Sound;
    Samples Engine{-32768, -32767, -110, 0, 1, 94, 32767};
    const auto Dry = Engine;
    Sound.Hit(1, .5);
    Sound.Hit(std::numeric_limits<double>::quiet_NaN(), .5);
    Sound.Hit(18, 0);
    Sound.Mix(Engine.data(), static_cast<int>(Engine.size()));
    assert(Engine == Dry);
    Sound.Hit(20, .22);
    Samples Replay(2 * Rate);
    Sound.Mix(Replay.data(), 1200);
    Sound.Reset();
    std::fill(Replay.begin(), Replay.end(), 0);
    Sound.Mix(Engine.data(), static_cast<int>(Engine.size()));
    assert(Engine == Dry);
    Sound.Hit(20, .22);
    Sound.Mix(Replay.data(), 2 * Rate);
    assert(Replay == Pole);

    // Повторный удар поверх ещё звучащего. Проверяем сложение на обоих краях PCM.
    for (int Level : {-32768, 0, 32767})
    {
        Impact Repeated;
        Samples Mixed(2 * Rate, static_cast<int16_t>(Level));
        Repeated.Hit(20, .22);
        Repeated.Mix(Mixed.data(), Rate / 10);
        Repeated.Hit(28, .9);
        Repeated.Mix(Mixed.data() + Rate / 10, 2 * Rate - Rate / 10);
        assert(Mixed != Pole && Mixed.back() == Level);
        if (Level) for (int I = 0; I < Rate / 10; ++I)
            if (Level * int(Pole[I]) > 0) assert(Mixed[I] == Level);
    }
    std::printf("48 kHz mono, peak %.1f dBFS, RMS 0-200 ms %.1f dBFS, 500-800 ms %.1f dBFS\n",
        20 * std::log10(Peak / 32768.), 20 * std::log10(Rms(Pole, 0, 200) / 32768.),
        20 * std::log10(Rms(Pole, 500, 800) / 32768.));
}

static void Record(const char* Path, const Samples& S)
{
    std::ofstream Out(Path, std::ios::binary);
    Out.exceptions(std::ios::failbit | std::ios::badbit);
    auto Put = [&](uint32_t V, int Bytes = 4) {
        for (int I = 0; I < Bytes; ++I) { Out.put(static_cast<char>(V & 255)); V >>= 8; }
    };
    const uint32_t Length = static_cast<uint32_t>(S.size()) * 2;
    Out.write("RIFF", 4); Put(36 + Length); Out.write("WAVEfmt ", 8);
    Put(16); Put(1, 2); Put(1, 2); Put(Rate); Put(Rate * 2); Put(2, 2); Put(16, 2);
    Out.write("data", 4); Put(Length);
    for (auto X : S) Put(static_cast<uint16_t>(X), 2);
    Out.close();
}

static double Number(const std::string& Arg)
{
    std::size_t End;
    const double V = std::stod(Arg, &End);
    if (End != Arg.size() || !std::isfinite(V)) throw std::runtime_error(Arg);
    return V;
}

int main(int Argc, char** Argv)
{
    try
    {
        if (Argc == 1) Check();
        else
        {
            if (Argc < 3 || Argc > 5 || std::string(Argv[1]) != "--wav")
                throw std::runtime_error("crashsound --wav file.wav [speed] [halfwidth]");
            const double Speed = Argc > 3 ? Number(Argv[3]) : 20;
            const double Width = Argc > 4 ? Number(Argv[4]) : .22;
            if (Speed < 0 || Speed >= 1000 || Width <= 0) throw std::runtime_error("invalid speed or halfwidth");
            Record(Argv[2], Render(Speed, Width));
        }
    }
    catch (const std::exception& E)
    {
        std::fprintf(stderr, "%s\n", E.what());
        return 1;
    }
}
