// Без аргументов — проверки. Запись прохода с улицы в машину и разгона:
// RainAudio --wav rain.wav 4 .8 0 0 4 .8 0 1 4 1 90 1
#include "../Source/Posadka35/PosadkaRainAudio.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using PosadkaRainAudio::Shower;
static constexpr int Rate = Shower::Rate;

struct Stats
{
    double Rms, High;
};

static Stats Measure(const char* Label, double Rain, double Kmh, bool InCar)
{
    Shower S;
    constexpr int Count = Rate * 6;
    std::vector<int16_t> Data(Count * 2);
    S.Render(Data.data(), Count, Rain, Kmh, InCar);
    double Left = 0, Right = 0, Cross = 0, DcL = 0, DcR = 0, Edge = 0, Peak = 0;
    for (int I = Rate; I < Count; ++I)
    {
        const double L = Data[I * 2], R = Data[I * 2 + 1];
        Left += L * L;
        Right += R * R;
        Cross += L * R;
        DcL += L;
        DcR += R;
        Peak = std::max(Peak, std::max(std::abs(L), std::abs(R)));
        const double A = L - Data[I * 2 - 2], B = R - Data[I * 2 - 1];
        Edge += A * A + B * B;
    }
    const double Rms = std::sqrt((Left + Right) / (2 * (Count - Rate)));
    const double High = std::sqrt(Edge / (Left + Right));
    const double Correlation = Cross / std::sqrt(Left * Right);
    std::printf("%s RMS %.2f dBFS, peak %.2f dBFS, HF %.3f, stereo %.3f\n",
        Label, 20 * std::log10(Rms / 32768.), 20 * std::log10(Peak / 32768.), High, Correlation);
    assert(Rms > 30 && Rms < 2400 && Peak < 25000);
    assert(Peak > Rms * 4.8); // Близкие одиночные всплески.
    assert(std::abs(DcL) + std::abs(DcR) < 4 * (Count - Rate));
    assert(std::abs(Correlation) < .85 && Left > .72 * Right && Left < 1.38 * Right);
    return {Rms, High};
}

static void Test()
{
    Shower S;
    std::vector<int16_t> A(Rate * 6, 1), B(A.size(), 2);
    const auto Silent = [](int16_t V) { return V == 0; };
    S.Render(A.data(), Rate * 3, -1, 100, true);
    assert(std::all_of(A.begin(), A.end(), Silent));
    S.Render(A.data(), Rate * 3, 1, 105, true);
    S.Reset();
    for (int I = 0; I < Rate * 3; I += 997)
        S.Render(B.data() + I * 2, std::min(997, Rate * 3 - I), 5, -150, true);
    assert(A == B && !std::all_of(B.begin(), B.end(), Silent));
    // При выходе из машины и прекращении дождя нет резкого обрыва.
    S.Render(B.data(), Rate * 3, 0, 0, false);
    assert(!std::all_of(B.begin(), B.begin() + Rate / 5, Silent));
    assert(std::all_of(B.end() - Rate, B.end(), Silent));
    S.Render(B.data(), Rate * 3, std::numeric_limits<double>::quiet_NaN(), 0, false);
    assert(std::all_of(B.begin(), B.end(), Silent));

    const Stats Light = Measure("drizzle", .16, 0, false);
    const Stats Heavy = Measure("street ", 1, 0, false);
    const Stats Still = Measure("parked ", 1, 0, true);
    const Stats Drive = Measure("driving", 1, 105, true);
    assert(Light.Rms * 3 < Heavy.Rms);
    assert(Still.High < Heavy.High * .78 && Still.Rms < Heavy.Rms);
    assert(Drive.Rms > Still.Rms * 1.15);
}

static void WriteWav(int argc, char** argv)
{
    if (argc < 7 || std::string(argv[1]) != "--wav" || (argc - 3) % 4)
        throw std::runtime_error("RainAudio --wav out.wav seconds rain kmh inCar [seconds rain kmh inCar ...]");
    const auto Number = [](const std::string& Text)
    {
        std::size_t End;
        const double V = std::stod(Text, &End);
        if (!std::isfinite(V) || End != Text.size()) throw std::runtime_error(Text);
        return V;
    };
    struct Segment { int Frames; double Rain, Kmh; bool InCar; };
    std::vector<Segment> Segments;
    int Frames = 0;
    for (int I = 3; I < argc; I += 4)
    {
        const double Count = std::round(Number(argv[I]) * Rate);
        const double Rain = Number(argv[I + 1]), Kmh = Number(argv[I + 2]), Cabin = Number(argv[I + 3]);
        if (Count < 1 || Count > 3600 * Rate - Frames || Rain < 0 || Rain > 1 || (Cabin != 0 && Cabin != 1))
            throw std::runtime_error("invalid rain segment");
        Segments.push_back({int(Count), Rain, Kmh, Cabin == 1});
        Frames += int(Count);
    }
    std::ofstream File(argv[2], std::ios::binary);
    File.exceptions(std::ios::badbit | std::ios::failbit);
    const auto Put = [&](uint32_t V, int Bytes = 4)
    {
        for (int I = 0; I < Bytes; ++I) { File.put(char(V & 255)); V >>= 8; }
    };
    File.write("RIFF", 4); Put(36 + Frames * 4); File.write("WAVEfmt ", 8);
    Put(16); Put(1, 2); Put(2, 2); Put(Rate); Put(4 * Rate);
    Put(4, 2); Put(16, 2); File.write("data", 4); Put(Frames * 4);
    Shower S;
    int16_t Buffer[2048];
    for (const auto& Part : Segments)
    {
        for (int I = 0; I < Part.Frames; I += 1024)
        {
            const int N = std::min(1024, Part.Frames - I);
            S.Render(Buffer, N, Part.Rain, Part.Kmh, Part.InCar);
            for (int J = 0; J < N * 2; ++J) Put(uint16_t(Buffer[J]), 2);
        }
    }
}

int main(int argc, char** argv)
{
    try
    {
        if (argc != 1) WriteWav(argc, argv);
        else Test();
        return 0;
    }
    catch (const std::exception& E)
    {
        std::fprintf(stderr, "%s\n", E.what());
        return 1;
    }
}
