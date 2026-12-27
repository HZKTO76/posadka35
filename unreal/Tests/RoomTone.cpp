// Из каталога unreal. Без аргументов — тест, с аргументами — звук для видео.
// roomtone garage.wav 12.5 0.5:1 1.8:2 2.5:3 3.8:4:0.77
// Секунды: 1 — выбор, 2 — установка, 3 — опустить, 4 — поднять. Сила пневмы 0..1.
#include "../Source/Posadka35/PosadkaRoomTone.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

using Room = PosadkaSound::RoomTone;

static void Load(Room& Mixer)
{
    for (int I = 0; I < Room::ClipCount; ++I)
    {
        const auto Path = std::string("Content/PosadkaData/runtime/fx/") + Room::Names[I] + ".pcm";
        std::ifstream File(Path, std::ios::binary | std::ios::ate);
        const auto Bytes = static_cast<std::streamsize>(File.tellg());
        if (!File || Bytes < 64 || Bytes % 2) throw std::runtime_error(Path);
        Mixer.Clips[I].resize(Bytes / 2);
        File.seekg(0);
        if (!File.read(reinterpret_cast<char*>(Mixer.Clips[I].data()), Bytes)) throw std::runtime_error(Path);
    }
}

static int Frame(const std::string& Text)
{
    std::size_t End;
    const double Seconds = std::stod(Text, &End);
    if (End != Text.size() || !(Seconds >= 0 && Seconds <= 3600)) throw std::runtime_error(Text);
    return static_cast<int>(std::round(Seconds * Room::Rate));
}

static void Record(Room& Mixer, int argc, char** argv)
{
    if (argc < 3) throw std::runtime_error("roomtone out.wav seconds [time:1 time:2 time:3[:level] time:4[:level] ...]");
    const int Frames = Frame(argv[2]);
    if (!Frames) throw std::runtime_error("zero duration");
    struct Cue { int At, Id; double Level; };
    std::vector<Cue> Events;
    for (int I = 3; I < argc; ++I)
    {
        const std::string Arg = argv[I];
        const auto Colon = Arg.find(':');
        if (Colon == std::string::npos || Colon + 1 >= Arg.size() || Arg[Colon+1] < '1' || Arg[Colon+1] > '4')
            throw std::runtime_error(Arg);
        const int At = Frame(Arg.substr(0, Colon));
        if (At >= Frames || (!Events.empty() && At < Events.back().At)) throw std::runtime_error(Arg);
        const int Id = Arg[Colon+1] - '0';
        double Level = 1;
        if (Colon + 2 < Arg.size())
        {
            if (Id < 3 || Arg[Colon+2] != ':') throw std::runtime_error(Arg);
            std::size_t End;
            Level = std::stod(Arg.substr(Colon+3), &End);
            if (Colon+3+End != Arg.size() || !(Level >= 0 && Level <= 1)) throw std::runtime_error(Arg);
        }
        Events.push_back({At, Id, Level});
    }
    Events.push_back({Frames, 0, 0});
    std::ofstream Out(argv[1], std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    auto Put = [&](uint32_t V, int N=4) {
        for (int I=0; I<N; ++I) { Out.put(static_cast<char>(V & 255)); V >>= 8; }
    };
    Out.write("RIFF", 4); Put(36 + Frames * 4); Out.write("WAVEfmt ", 8);
    Put(16); Put(1, 2); Put(2, 2); Put(Room::Rate); Put(Room::Rate * 4);
    Put(4, 2); Put(16, 2); Out.write("data", 4); Put(Frames * 4);
    int16_t Block[2048];
    int Position = 0;
    for (const auto& [At, Id, Level] : Events)
    {
        while (Position < At)
        {
            const int N = std::min(1024, At-Position);
            Mixer.Mix(Block, N);
            Out.write(reinterpret_cast<const char*>(Block), N * 4);
            Position += N;
        }
        if (Id >= 3) Mixer.Suspension(Id == 4, Level);
        else Mixer.Trigger(Id);
    }
    Out.close();
}

static void CheckAir()
{
    // Без загруженных клипов остаются только пневмоподвеска и комната.
    constexpr int Ms = Room::Rate / 1000;
    Room Effects;
    auto Render = [&](bool Up, double Level, bool Drag = false) {
        Effects.Reset();
        Effects.Suspension(Up, Level);
        std::vector<int16_t> Data(2 * Room::Rate * 2);
        if (Drag)
        {
            for (int I=0; I<2000; ++I)
            {
                if (I>0 && I<=360) Effects.Suspension(I <= 105 ? !Up : Up, .27);
                Effects.Mix(Data.data()+2*I*Ms, Ms);
            }
        }
        else Effects.Mix(Data.data(), 2*Room::Rate);
        return Data;
    };
    auto Rms = [](const std::vector<int16_t>& Data, int Start, int Stop, bool Side = false) {
        double Sum = 0;
        for (int I=2*Ms*Start; I<2*Ms*Stop; I+=2)
        {
            const double V = Side ? Data[I]-Data[I+1] : Data[I];
            Sum += V*V;
        }
        return std::sqrt(Sum / ((Stop-Start)*Ms));
    };
    const auto Silence = Render(false,0);
    assert(Rms(Silence,0,2000)==0 && Render(true,std::numeric_limits<double>::quiet_NaN())==Silence);
    const auto Down = Render(false,1), Up = Render(true,1);
    assert(Down != Up && Render(false,1,true)==Down && Render(true,1,true)==Up);
    assert(Render(true,2)==Up);
    // Смена направления сразу за границей 105 мс должна сработать.
    Effects.Reset();
    auto Reverse = Silence;
    const int Turn = 105*Ms + 1;
    Effects.Suspension(false);
    Effects.Mix(Reverse.data(),Turn);
    Effects.Suspension(true);
    Effects.Mix(Reverse.data()+2*Turn,2*Room::Rate-Turn);
    assert(std::equal(Reverse.begin(),Reverse.begin()+2*Turn,Down.begin()));
    assert(!std::equal(Reverse.begin(),Reverse.begin()+2*Ms*160,Down.begin()));
    const auto Half = Render(false,.5);
    assert(std::abs(Rms(Half,0,700)/Rms(Down,0,700)-.5)<.001);
    // Сжатие даёт низкочастотную вибрацию, выпуск длится дольше.
    auto Motor = [](const std::vector<int16_t>& Data) {
        double Low=0, Energy=0;
        for (int I=2*Ms*100; I<2*Ms*350; I+=2)
        {
            Low += .027*(Data[I]-Low);
            Energy += Low*Low;
        }
        return Energy;
    };
    assert(Motor(Up)>10*Motor(Down) && Rms(Down,570,650)>Rms(Up,570,650));
    for (const auto* Data : {&Down, &Up})
    {
        assert(Rms(*Data,0,200)>500 && Rms(*Data,0,14,true)==0 && Rms(*Data,20,300,true)>50);
        const int Tail = Data==&Down ? 700 : 500;
        assert(Rms(*Data,Tail,Tail+60)>1 && Rms(*Data,1800,2000)<1);
    }
    Effects.Reset();
    std::vector<int16_t> Drag(4*Room::Rate);
    for (int I=0; I<2000; I+=10)
    {
        Effects.Suspension(I>=510);
        Effects.Mix(Drag.data()+2*I*Ms,10*Ms);
    }
    assert(std::equal(Drag.begin(),Drag.begin()+2*Ms*370,Down.begin()));
    assert(!std::equal(Drag.begin(),Drag.begin()+2*Ms*500,Down.begin()));
    assert(Rms(Drag,1800,1990)>500);
    int Peak=0;
    for (auto V : Drag) Peak=std::max(Peak,std::abs(int(V)));
    assert(Peak<32767);
    Effects.Reset();
    Effects.Mix(Drag.data(),2*Room::Rate);
    assert(Drag==Silence);
    std::printf("air down/up RMS %.0f/%.0f, drag peak %d, no retrigger for 360/105 ms\n",
                Rms(Down,0,200),Rms(Up,0,200),Peak);
}

static void Check(Room& Mixer)
{
    std::vector<int16_t> Bed(20 * Room::Rate * 2), Replay(Bed.size());
    Mixer.Mix(Bed.data(), static_cast<int>(Bed.size()/2));
    Mixer.Reset();
    int Peak=0;
    double Energy=0, Stereo=0;
    for (int FrameIndex = 0; FrameIndex < 20 * Room::Rate; FrameIndex += 480)
    {
        Mixer.Mix(Replay.data() + 2*FrameIndex, 480);
        for (int I = 2*FrameIndex; I < 2*FrameIndex+960; I+=2)
        {
            const double Sample = Replay[I], Diff = Sample - Replay[I+1];
            Energy += Sample*Sample;
            Stereo += Diff*Diff;
            Peak = std::max(Peak, std::abs(int(Replay[I])));
        }
    }
    assert(Replay == Bed && Peak < 32767 && Stereo > 0);
    const double Rms=std::sqrt(Energy/(20*Room::Rate));
    assert(Rms > 8 && Rms < 800);
    // Изолируем прямой звук и проверяем хвост после окончания исходника.
    Room Effects;
    for (int I=0; I<3; ++I) Effects.Clips[I]=Mixer.Clips[I];
    std::vector<int16_t> A(Room::Rate*2), B(A.size());
    Effects.Trigger(1);
    Effects.Mix(A.data(), Room::Rate);
    const int Begin=Room::Rate/20*2;
    auto Magnitude = [](const std::vector<int16_t>& Data, int Start, int Stop) {
        int Value=0;
        for (int I=Start; I<Stop; ++I) Value=std::max(Value,std::abs(int(Data[I])));
        return Value;
    };
    const int Dry=Magnitude(A,0,Begin), Echo=Magnitude(A,Begin,Begin*6);
    assert(Dry>1000 && Dry<32767 && Echo>20 && Echo<Dry && Magnitude(A,Room::Rate,2*Room::Rate)<100);
    Effects.Trigger(1);
    Effects.Mix(B.data(), Room::Rate);
    assert(A!=B);
    Effects.Reset();
    Effects.Trigger(2);
    Effects.Mix(B.data(), Room::Rate);
    assert(A!=B && Magnitude(B,Begin,Begin*2)>Echo && Magnitude(B,0,Room::Rate)<32767);
    std::printf("20 s, stereo 48 kHz, room %.1f dBFS RMS, tick peak %d, echo %d, install %d\n",
                20*std::log10(Rms/32768),Dry,Echo,Magnitude(B,0,Room::Rate));
}

int main(int argc, char** argv)
{
    try
    {
        Room Mixer;
        Load(Mixer);
        if (argc==1) { Check(Mixer); CheckAir(); }
        else Record(Mixer,argc,argv);
    }
    catch (const std::exception& E)
    {
        std::fprintf(stderr,"%s\n", E.what());
        return 1;
    }
    return 0;
}
