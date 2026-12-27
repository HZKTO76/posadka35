// Прогон исходных PCM через игровой микшер без Unreal. Запуск из каталога unreal.
#include "../Source/Posadka35/PosadkaMotor.h"
#include <filesystem>
#include <iomanip>
#include <stdexcept>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>

using namespace PosadkaDrive;
constexpr Contact Points[4] = {{1,-1,0,true},{1,1,0,true},{-1,-1,0,true},{-1,1,0,true}};
const Road Flat(Points, 0, 0);

static void Load(Motor& M)
{
    for (int I = 0; I < 15; ++I)
    {
        const auto File = std::string("Content/PosadkaData/runtime/fx/") + M.Names[I] + ".pcm";
        std::ifstream Input(File, std::ios::binary | std::ios::ate);
        const auto Bytes = static_cast<std::streamsize>(Input.tellg());
        if (!Input || Bytes <= 64 || Bytes % 2) throw std::runtime_error(File);
        M.Clips[I].resize(Bytes / 2);
        if (I < 12 && I % 2 && M.Clips[I].size()!=M.Clips[I-1].size()) throw std::runtime_error(File);
        Input.seekg(0);
        Input.read(reinterpret_cast<char*>(M.Clips[I].data()), Bytes);
        if (!Input) throw std::runtime_error(File);
    }
}

static void TestDrive(Motor& M)
{
    State Car;
    int16_t Output[Motor::Block];
    double Z = 0, Energy = 0, Time = 0, Idle = 0;
    int Peak = 0, Shifts = 0, Samples = 0;
    for (int I = 0; I < 3750; ++I)
    {
        const double T = double(I * Motor::Block) / Motor::Rate;
        const Controls Input{T < 2 ? 0.0 : T < 13 ? 1.0 : -1.0, 0, false};
        while (Time < T)
        {
            Car.Advance(Input, Flat, Z);
            Time += StepTime;
        }
        if (M.Gear != Car.Gear) ++Shifts;
        M.Mix(Output, Car, true);
        for (auto Sample : Output)
        {
            Peak = std::max(Peak, std::abs(int(Sample)));
            Energy += double(Sample) * Sample;
            ++Samples;
        }
        if (I == 374)
        {
            Idle = std::sqrt(Energy / Samples);
            assert(M.Rpm == 850 && M.Rolling == 0);
        }
    }
    const double Rms = std::sqrt(Energy / Samples);
    assert(Peak < 32767 && Idle > 100 && Rms > Idle && Shifts >= 5 && M.Gear == -1);
    M.Reset();
    assert(M.Gain == 0 && M.Shift == -1 && M.Gear == 1);
    std::printf("20 s, shifts %d, idle %.1f dBFS RMS, overall %.1f dBFS RMS, peak %.1f dBFS\n",
        Shifts, 20*std::log10(Idle/32768), 20*std::log10(Rms/32768), 20*std::log10(Peak/32768.0));
}

// Одни и те же обороты и нагрузка. Отличия даёт только выбранное оборудование.
static void TestEquipment(Motor& M)
{
    auto Record = [&](int Charger, int Exhaust, bool Boost, int Tune=0, int Bottles=3) {
        M.Reset();
        State Car;
        Car.Equipment.Level[4]=Charger;
        Car.Equipment.Level[10]=Exhaust;
        Car.Equipment.Level[12]=Bottles;
        Car.Equipment.Tune[16]=Tune;
        Car.Rpm=5140;
        Car.Pedal=1;
        std::vector<int16_t> Audio(375*Motor::Block);
        for (int I=0; I<375; ++I)
        {
            Car.Boost=Boost && I>=80 && I<200;
            if (I==225) Car.Pedal=0;
            M.Mix(Audio.data()+I*Motor::Block,Car,true);
        }
        for (int Sample : Audio) assert(std::abs(Sample)<32767);
        return Audio;
    };
    const auto Stock=Record(0,0,false);
    const auto Straight=Record(0,3,false);
    const auto Belt=Record(1,3,false), Single=Record(2,3,false), Twins=Record(3,3,false);
    const auto Nos=Record(3,3,true), High=Record(3,3,true,10), Long=Record(3,3,true,-10);
    const auto Difference=[](const auto& A, const auto& B,int Start=0,int End=375) {
        double Energy=0;
        for (int I=Start*Motor::Block; I<End*Motor::Block; ++I)
        {
            const double X=A[I]-B[I];
            Energy+=X*X;
        }
        return std::sqrt(Energy/((End-Start)*Motor::Block));
    };
    assert(Stock==Record(0,0,false) && Stock==Record(0,0,true,10,0));
    assert(Difference(Stock,Straight)>300 && Difference(Belt,Straight)>100);
    assert(Difference(Single,Belt)>100 && Difference(Twins,Single)>45);
    assert(Difference(Twins,Nos,0,80)==0 && Difference(Twins,Nos,300)<1);
    const double Burst=Difference(Twins,Nos,80,200);
    assert(Burst>200 && Difference(Twins,High,80,200)>Burst && Burst>Difference(Twins,Long,80,200));
    std::printf("equipment RMS delta: exhaust %.1f, belt %.1f, twin vs single %.1f, NOS %.1f\n",
                Difference(Stock,Straight),Difference(Belt,Straight),Difference(Twins,Single),Burst);
}

static double Seconds(const std::string& Text)
{
    std::size_t End;
    const double V = std::stod(Text,&End);
    if (End != Text.size() || !(V>=0 && V<=90)) throw std::runtime_error(Text);
    return V;
}

// motor --wav stock.wav stock|tuned|nos [пауза в начале] [секунд всего]
// Пишем CSV и PCM одной поездки. Время и путь от начала файла, шаг физики 1/120 с.
static void RecordSprint(Motor& M, int argc, char** argv)
{
    if (argc<4 || argc>6 || std::string(argv[1])!="--wav")
        throw std::runtime_error("motor --wav demo.wav stock|tuned|nos [idle_seconds] [total_seconds]");
    const std::string Mode = argv[3];
    if (Mode!="stock" && Mode!="tuned" && Mode!="nos") throw std::runtime_error(Mode);
    const double Idle = argc>4 ? Seconds(argv[4]) : .5;
    const double Total = argc>5 ? Seconds(argv[5]) : 0.;
    if (Total && Total<=Idle) throw std::runtime_error("duration <= idle");
    const std::filesystem::path Path(argv[2]);
    auto Csv = Path;
    Csv.replace_extension(".csv");
    if (Path.extension()!=".wav") throw std::runtime_error("expected .wav");
    std::ofstream Log(Csv);
    Log.exceptions(std::ios::badbit | std::ios::failbit);
    Log<<"t,kmh,rpm,gear,nos,tank,throttle,shift,slip,distance\n"<<std::fixed<<std::setprecision(7);

    constexpr int Tick = int(Motor::Rate * StepTime);
    static_assert(double(Tick)/Motor::Rate==StepTime);
    const int Launch = int(std::lround(Idle/StepTime)) * Tick;
    int End = Total ? int(std::lround(Total*Motor::Rate)) : Launch + 60*Motor::Rate;
    State Car;
    if (Mode!="stock") Car.Equipment.Level.fill(3);
    std::vector<int16_t> Audio;
    int At=0, Finish=-1;
    double Z=0, Distance=0;
    for (int Next=0; Next<End; Next+=Tick)
    {
        if (Next>0)
        {
            const bool Gas = Next>Launch && Finish<0;
            const double Previous=Car.Forward();
            Car.Advance({Gas ? 1. : 0.,0.,false,Gas && Mode=="nos"},Flat,Z);
            Distance += .5 * (Previous+Car.Forward()) * StepTime;
        }
        const double Kmh = Car.Forward()*3.6;
        if (Finish<0 && Kmh>=100)
        {
            Finish=Next;
            if (!Total) End=Finish+Motor::Rate;
        }
        Log<<double(Next)/Motor::Rate<<','<<Kmh<<','<<Car.Rpm<<','<<Car.Gear<<','<<Car.Boost<<','
           <<Car.Tank<<','<<Car.Pedal<<','<<Car.Shift<<','<<Car.Slip<<','<<Distance<<'\n';
        while (At<Next+Tick && At<End)
        {
            Audio.resize(At+Motor::Block);
            M.Mix(Audio.data()+At,Car,true);
            At+=Motor::Block;
        }
    }
    Log.close();
    if (!Total && Finish<0) throw std::runtime_error("100 km/h not reached");
    Audio.resize(End);
    int Peak=0;
    for (int I=0; I<End; ++I)
    {
        // Последние 20 мс нужны для склейки ролика без скачка на обрыве.
        const double Fade=std::min(1.,double(End-1-I)/(Motor::Rate/50));
        Audio[I]=static_cast<int16_t>(Audio[I]*Fade);
        Peak=std::max(Peak,std::abs(int(Audio[I])));
    }
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    auto Put = [&](uint32_t V, int N=4) {
        for (int I=0; I<N; ++I) { Out.put(static_cast<char>(V & 255)); V >>= 8; }
    };
    Out.write("RIFF",4); Put(36+End*2); Out.write("WAVEfmt ",8);
    Put(16); Put(1,2); Put(1,2); Put(Motor::Rate); Put(Motor::Rate*2);
    Put(2,2); Put(16,2); Out.write("data",4); Put(End*2);
    for (int16_t Sample : Audio) Put(uint16_t(Sample),2);
    Out.close();
    std::printf("%s: %.4f s, sprint %.4f s, peak %d/32767\n",Mode.c_str(),double(End)/Motor::Rate,
                Finish>=0 ? double(Finish-Launch)/Motor::Rate : -1.,Peak);
}

int main(int argc,char** argv)
{
    try
    {
        Motor M;
        Load(M);
        if (argc==1) { TestDrive(M); TestEquipment(M); }
        else RecordSprint(M,argc,argv);
    }
    catch (const std::exception& E)
    {
        std::fprintf(stderr,"%s\n",E.what());
        return 1;
    }
}
