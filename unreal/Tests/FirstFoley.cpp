// Из unreal/: g++ -std=c++20 -O2 Tests/FirstFoley.cpp -o FirstFoley && ./FirstFoley
// ./FirstFoley --wav first.wav 0.72 Content/PosadkaData/runtime/fx [секунды паузы 0..1.2]
// ./FirstFoley --wav held.wav 0 - 1.2
// Без каталога эффектов в WAV будет только шумовая дорожка пролога.
#include "../Source/Posadka35/PosadkaFirstFoley.h"
#include "../Source/Posadka35/PosadkaRoomTone.h"
#include "../Source/Posadka35/PosadkaFirstTake.h"
#include <bit>
#include <charconv>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string_view>

namespace
{
using PosadkaFirst::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Rate=48000,Frames=12*Rate;
static_assert(PosadkaSound::RoomTone::Rate==Rate && PosadkaSound::RoomTone::Channels==2);

Pcm Render(double Delay,int Block,double Wait=0.,Pcm Output={})
{
    const int Count=Frames+int(std::lround(Wait*Rate));
    if (Output.empty()) Output.resize(2*Count);
    assert(int(Output.size())==2*Count);
    for (int I=0;I<Count;I+=Block)
        Foley(Output.data()+2*I,std::min(Block,Count-I),double(I)/Rate,Delay,Wait);
    return Output;
}

// Simulate a 50 ms prefill and a mixer that reads 512-frame chunks.
// This would duplicate or omit some of the latch if each buffer were
// rounded anew to the simulation time.
void PacketTest(const Pcm& Match,int Hz,double Delay,int Release)
{
    Pcm Out(Match.size());
    const int Count=int(Out.size()/2);
    int Written=0;
    double Next=-1.;
    PosadkaStory::FirstTake Take;
    Take.Start(PosadkaStory::Hero::Tsarev,false);
    for (int Tick=0;Written<Count;++Tick)
    {
        const int Read=(Tick*(Rate/Hz)/512)*512;
        const int Left=Written-Read;
        const int Size=std::min(2400-Left,Count-Written);
        assert(Left>=0 && Size>=0 && Take.Open());
        if (Size)
        {
            // Как в игре, конечную длительность паузы узнаём только
            // после отпускания. Пока на экране одна поза, лента идёт.
            const double Wait=Take.KeyWait();
            const double Start=PosadkaFirst::Packet(Next,Take.Time+Wait,Left,Size);
            Foley(Out.data()+2*Written,Size,Start,Take.Delay(),Wait);
            Written+=Size;
        }
        const bool Record=Delay==0. && Tick==3*Hz;
        Take.Advance(1.f/Hz,Record || (Tick>=8*Hz && Tick<Release),false,false);
    }
    assert(Match==Out);
    assert(PosadkaFirst::Packet(Next,0.,0,2400)==0.);
    assert(PosadkaFirst::Packet(Next,.25,0,480)==.25);
}

int Peak(const Pcm& V,int StartMs=0,int EndMs=-1)
{
    int Max=0;
    const int Stop=EndMs<0 ? int(V.size()):EndMs*96;
    for (int I=StartMs*96;I<Stop;++I) Max=std::max(Max,std::abs(int(V[I])));
    return Max;
}

double Rms(const Pcm& V,int StartMs,int EndMs)
{
    double Power=0;
    for (int I=StartMs*96;I<EndMs*96;++I) Power+=double(V[I])*V[I];
    return std::sqrt(Power/((EndMs-StartMs)*96));
}

void Boundaries(const Pcm& V,double Delay)
{
    const Pcm Bed(2*960,103);
    Pcm Buffer=Bed;
    for (const double Time:{-2.,-.02,12.,13.,std::numeric_limits<double>::infinity()})
        Foley(Buffer.data(),960,Time,Delay);
    Foley(Buffer.data(),960,2.,std::numeric_limits<double>::quiet_NaN());
    Foley(Buffer.data(),960,2.,Delay,std::numeric_limits<double>::infinity());
    Foley(Buffer.data(),0,2.,Delay);
    Foley(nullptr,960,2.,Delay);
    assert(Buffer==Bed);
    Foley(Buffer.data(),960,-.01,Delay);
    for (int I=0;I<1920;++I) assert(Buffer[I]==103+(I<960?0:V[I-960]));
    Buffer=Bed;
    Foley(Buffer.data(),960,11.99,Delay);
    for (int I=0;I<1920;++I) assert(Buffer[I]==103+(I>=960?0:V[2*Frames-960+I]));
    // Произвольный вход на отражение защёлки, без проигрывания начала.
    Buffer.assign(2*960,0);
    Foley(Buffer.data(),960,5.611,Delay);
    assert(std::equal(Buffer.begin(),Buffer.end(),V.begin()+5611*96));
}

Pcm Check(double Delay)
{
    Pcm V=Render(Delay,Frames);
    for (int Block:{Rate/30,Rate/60,Rate/120,2371})
        assert(Render(Delay,Block)==V);
    Boundaries(V,Delay);
    const double Quiet=Rms(V,1500,3500),Rain=Rms(V,7000,8500);
    const int Snap=Peak(V,5600,5608);
    assert(Peak(V)<22000 && Snap>6000 && Peak(V,5400,5410)>800);
    assert(Quiet>50 && Rain>Quiet*1.5 && Rms(V,5000,5300)<.8*Quiet);
    assert(Peak(V,0,1)==0 && Peak(V,11999,12000)==0);
    assert(Rms(V,11900,12000)<.15*Rms(V,11000,11400));
    int Distinct=0;
    for (int I=0;I<Frames;++I) Distinct+=V[I*2]!=V[I*2+1];
    assert(Distinct>.9*Frames);
    std::printf("%.2f,%d,%d,%.2f,%.2f,%.2f\n",Delay,Peak(V),Snap,Quiet,Rain,Rms(V,11900,12000));
    return V;
}

void Rings(const Pcm& Base,double Delay)
{
    const auto Short=Render(Delay,2371,.55);
    const auto Long=Render(Delay,2371,1.2);
    assert(Short.size()==12550*96 && Long.size()==13200*96);
    assert(Peak(Base,10160,10166)>800 && Peak(Base,10390,10396)>900);
    assert(Peak(Long,13199,13200)==0 && Peak(Short,12549,12550)==0);
    // До звона на выходе у всех дублей один и тот же фон. После
    // затухания кольца разность тоже нулевая до самого фейда.
    const auto Same=[&](int A,int B,int Offset){return std::equal(
        Base.begin()+A*96,Base.begin()+B*96,Long.begin()+(A+Offset)*96);};
    assert(Same(0,10390,0) && Same(10476,11500,0));
    assert(!Same(10390,10396,0) && !Same(10250,10350,100)); // нет зацикливания
    assert(Peak(Short,10940,10946)>900 && Peak(Long,11590,11596)>900);
    // Вычитаем неизменённый фон из трёх вариантов. Один и тот же
    // удар смещён на точное число сэмплов, расхождение до 1 LSB.
    for (int I=10390*96;I<10476*96;++I)
    {
        const int Ring=Base[I]-Long[I],J=I+550*96,K=I+1200*96;
        assert(std::abs(Short[J]-Base[J]-Ring)<=1);
        assert(std::abs(Long[K]-Short[K]-Ring)<=1);
    }
    for (int Hz:{30,60,120})
    {
        PacketTest(Base,Hz,Delay,0);
        PacketTest(Short,Hz,Delay,108*Hz/10);
        PacketTest(Long,Hz,Delay,14*Hz);
    }
}

bool Room(Pcm& V,const std::filesystem::path& Dir)
{
    static_assert(std::endian::native==std::endian::little);
    PosadkaSound::RoomTone Tone;
    for (int I:{3,4})
    {
        std::ifstream File(Dir/(std::string(Tone.Names[I])+".pcm"),std::ios::binary|std::ios::ate);
        const std::streamoff Bytes=File.tellg();
        if (Bytes<4800 || Bytes%2) return false;
        Tone.Clips[I].resize(Bytes/2);
        if (!File.seekg(0).read(reinterpret_cast<char*>(Tone.Clips[I].data()),Bytes)) return false;
    }
    Tone.Mix(V.data(),int(V.size()/2));
    return true;
}

bool Wav(const char* Path,const Pcm& V)
{
    std::ofstream Out(Path,std::ios::binary);
    const auto Write=[&](uint32_t Value,int Count)
    {
        for (int I=0;I<Count;++I) Out.put(char((Value>>(8*I))&255));
    };
    const auto Bytes=uint32_t(2*V.size());
    Out << "RIFF"; Write(36+Bytes,4); Out << "WAVEfmt "; Write(16,4);
    Write(1,2); Write(2,2); Write(Rate,4); Write(Rate*4,4); Write(4,2); Write(16,2);
    Out << "data"; Write(Bytes,4);
    Out.write(reinterpret_cast<const char*>(V.data()),Bytes);
    Out.close();
    return Out.good();
}
}

int main(int argc,char** argv)
{
    std::puts("delay,peak_pcm,snap_pcm,rms_quiet,rms_rain,rms_tail");
    const Pcm Now=Check(0.),Late=Check(.72);
    Rings(Now,0.);
    Rings(Late,.72);
    Pcm Delta(2*Frames);
    for (int I=0;I<2*Frames;++I) Delta[I]=int16_t(Now[I]-Late[I]);
    assert(Peak(Delta,0,5600)==0 && Peak(Delta,6410,12000)==0);
    assert(Rms(Delta,5800,6200)>20 && Peak(Delta,6320,6330)>700);
    if (argc==1) return 0;
    if (argc<3 || argc>6 || std::string_view(argv[1])!="--wav") return 2;
    const std::string_view Arg=argc>=4?argv[3]:"0";
    if (Arg!="0" && Arg!="0.72" && Arg!=".72") return 2;
    double Wait=0.;
    if (argc==6)
    {
        const std::string_view Raw=argv[5];
        const auto End=Raw.data()+Raw.size();
        const auto Result=std::from_chars(Raw.data(),End,Wait);
        if (Result.ec!=std::errc{} || Result.ptr!=End || !std::isfinite(Wait) ||
            Wait<0. || Wait>PosadkaStory::FirstTake::MaxWait) return 2;
    }
    const double Delay=Arg=="0" ? 0.:.72;
    const Pcm V=Render(Delay,2371,Wait);
    Pcm Wind(V.size());
    if (argc>=5 && std::string_view(argv[4])!="-" && !Room(Wind,argv[4])) return 3;
    const Pcm Mix=Render(Delay,960,Wait,Wind);
    assert(Peak(Mix)<32000);
    for (std::size_t I=0;I<V.size();++I) assert(int(Wind[I])+V[I]==Mix[I]);
    std::fprintf(stderr,"WAV peak %d PCM, wind %d PCM\n",Peak(Mix),Peak(Wind));
    return Wav(argv[2],Mix)?0:4;
}
