// Из unreal/: g++ -std=c++20 -O2 Tests/FirstFoley.cpp -o FirstFoley && ./FirstFoley
// ./FirstFoley --wav first.wav 0.72 Content/PosadkaData/runtime/fx
// Без каталога эффектов в WAV будет только шумовая дорожка пролога.
#include "../Source/Posadka35/PosadkaFirstFoley.h"
#include "../Source/Posadka35/PosadkaRoomTone.h"
#include <bit>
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

Pcm Render(double Delay,int Block,Pcm Output=Pcm(2*Frames))
{
    for (int I=0;I<Frames;I+=Block)
        Foley(Output.data()+2*I,std::min(Block,Frames-I),double(I)/Rate,Delay);
    return Output;
}

// Simulate a 50 ms prefill and a mixer that reads 512-frame chunks.
// This would duplicate or omit some of the latch if each buffer were
// rounded anew to the simulation time.
void PacketTest(const Pcm& Match,int Hz)
{
    Pcm Out(Match.size());
    int Written=0;
    double Next=-1.;
    for (int Tick=0;Written<Frames;++Tick)
    {
        const int Read=(Tick*(Rate/Hz)/512)*512;
        const int Left=Written-Read;
        const int Size=std::min(2400-Left,Frames-Written);
        assert(Left>=0 && Size>=0);
        if (!Size) continue;
        const double Start=PosadkaFirst::Packet(Next,double(Tick)/Hz,Left,Size);
        Foley(Out.data()+2*Written,Size,Start,0.);
        Written+=Size;
    }
    assert(Match==Out);
    assert(PosadkaFirst::Packet(Next,0.,0,2400)==0.);
    assert(PosadkaFirst::Packet(Next,.25,0,480)==.25);
}

int Peak(const Pcm& V,int StartMs=0,int EndMs=12000)
{
    int Max=0;
    for (int I=StartMs*96;I<EndMs*96;++I) Max=std::max(Max,std::abs(int(V[I])));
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
    Tone.Mix(V.data(),Frames);
    return true;
}

bool Wav(const char* Path,const Pcm& V)
{
    std::ofstream Out(Path,std::ios::binary);
    const auto Write=[&](uint32_t Value,int Count)
    {
        for (int I=0;I<Count;++I) Out.put(char((Value>>(8*I))&255));
    };
    Out << "RIFF"; Write(36+4*Frames,4); Out << "WAVEfmt "; Write(16,4);
    Write(1,2); Write(2,2); Write(Rate,4); Write(Rate*4,4); Write(4,2); Write(16,2);
    Out << "data"; Write(4*Frames,4);
    Out.write(reinterpret_cast<const char*>(V.data()),4*Frames);
    Out.close();
    return Out.good();
}
}

int main(int argc,char** argv)
{
    std::puts("delay,peak_pcm,snap_pcm,rms_quiet,rms_rain,rms_tail");
    const Pcm Now=Check(0.),Late=Check(.72);
    for (int Hz:{30,60,120}) PacketTest(Now,Hz);
    Pcm Delta(2*Frames);
    for (int I=0;I<2*Frames;++I) Delta[I]=int16_t(Now[I]-Late[I]);
    assert(Peak(Delta,0,5600)==0 && Peak(Delta,6410,12000)==0);
    assert(Rms(Delta,5800,6200)>20 && Peak(Delta,6320,6330)>700);
    if (argc==1) return 0;
    if (argc<3 || argc>5 || std::string_view(argv[1])!="--wav") return 2;
    const std::string_view Arg=argc>=4?argv[3]:"0";
    if (Arg!="0" && Arg!="0.72" && Arg!=".72") return 2;
    Pcm Wind(2*Frames);
    if (argc==5 && !Room(Wind,argv[4])) return 3;
    const bool Delayed=Arg!="0";
    const Pcm& V=Delayed?Late:Now;
    const Pcm Mix=Render(Delayed?.72:0.,960,Wind);
    assert(Peak(Mix)<32000);
    for (int I=0;I<2*Frames;++I) assert(int(Wind[I])+V[I]==Mix[I]);
    std::fprintf(stderr,"WAV peak %d PCM, wind %d PCM\n",Peak(Mix),Peak(Wind));
    return Wav(argv[2],Mix)?0:4;
}
