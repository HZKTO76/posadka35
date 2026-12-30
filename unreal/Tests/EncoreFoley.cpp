// c++ -std=c++20 -O2 -UNDEBUG Tests/EncoreFoley.cpp Source/Posadka35/PosadkaMaster.cpp -o /tmp/EncoreFoley
// /tmp/EncoreFoley --wav /tmp/encore Content/PosadkaData/runtime/fx Content/PosadkaStory/Music/r02.mp3
// Без каталога fx записываются только процедурные эффекты, без ветра.
#include "../Source/Posadka35/PosadkaEncore.h"
#include "../Source/Posadka35/PosadkaEncoreFoley.h"
#include "../Source/Posadka35/PosadkaRoomTone.h"
#include "../Source/Posadka35/PosadkaMaster.h"
#include "../Source/Posadka35/PosadkaFinaleAudio.h"
#include <iterator>
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string_view>

namespace
{
using PosadkaEncore::Foley;
using PosadkaStory::Encore;
using Pcm=std::vector<int16_t>;
constexpr int Rate=48000,Frames=16*Rate,Ms=Rate/1000;
static_assert(PosadkaSound::RoomTone::Rate==Rate && PosadkaSound::RoomTone::Channels==2);
static_assert(Encore::Duration==16. && Encore::Ring==8.86 && Encore::Out+.05<Encore::Ring);

int Peak(const Pcm& V,int Begin=0,int End=16000)
{
    int P=0;
    for (int I=2*Ms*Begin;I<2*Ms*End;++I) P=std::max(P,std::abs(int(V[I])));
    return P;
}

double Rms(const Pcm& V,int Begin,int End)
{
    double Energy=0.;
    for (int I=2*Ms*Begin;I<2*Ms*End;++I) Energy+=double(V[I])*V[I];
    return std::sqrt(Energy/(2*Ms*(End-Begin)));
}

// Состояние Sampled поступает из настоящего QTE. Аудиопоток читает
// по 512 кадров, а в очереди UE держим до 50 мс. Проверяем результат
// даже при вводе в последний разрешённый игровой кадр.
void Stream(const Pcm& Reference,int Hz,bool Caught)
{
    using namespace PosadkaStory;
    Encore Shot;
    Shot.Start(Hero::Tsarev,Job::Kept,true);
    Pcm Out(2*Frames);
    double Next=-1.;
    int Written=0;
    for (int I=0;I<16*Hz;++I)
    {
        const int Read=I*(Rate/Hz)/512*512;
        const int Left=Written-Read;
        const int Size=std::min(2400-Left,Frames-Written);
        assert(Left>=0 && Size>=0 && Shot.Open());
        if (Size)
        {
            const double First=PosadkaFirst::Packet(Next,Shot.Time,Left,Size);
            Foley(Out.data()+2*Written,Size,First,Shot.Sampled);
            Written+=Size;
        }
        if (I>=9*Hz) assert(Shot.Sampled==Caught);
        const bool Down=!Caught || (Shot.Window() && Shot.Time+1.f/Hz+1.e-6>=Encore::Out);
        Shot.Advance(1.f/Hz,Down,false,false);
    }
    assert(!Shot.Open() && Written==Frames && Out==Reference);
    assert(PosadkaFirst::Packet(Next,0.,0,2400)==0.);
}

Pcm Track(bool Caught)
{
    Pcm V(2*Frames);
    Foley(V.data(),Frames,0.,Caught);
    assert(Peak(V,0,8860)==0 && Peak(V,8860,8870)>4800);
    assert(Peak(V,9390,9400)==0 && Rms(V,9400,9530)>100.);
    assert(Rms(V,9540,9640)>2000. && Peak(V,13900,16000)==0);
    assert(Peak(V)<20000);
    for (int Hz:{30,60,120}) Stream(V,Hz,Caught);
    Pcm Chunk(2*1993,71);
    Foley(Chunk.data(),1993,-1.,Caught);
    Foley(Chunk.data(),1993,16.,Caught);
    Foley(Chunk.data(),1993,std::numeric_limits<double>::quiet_NaN(),Caught);
    Foley(nullptr,1993,8.85,Caught);
    Foley(Chunk.data(),0,8.85,Caught);
    assert(Chunk==Pcm(2*1993,71));
    Foley(Chunk.data(),1993,8.85,Caught);
    for (int I=0;I<2*1993;++I) assert(Chunk[I]==71+V[2*8850*Ms+I]);
    return V;
}

void Compare(const Pcm& Live,const Pcm& Sampled)
{
    Pcm Delta(2*Frames);
    for (int I=0;I<2*Frames;++I) Delta[I]=int16_t(Sampled[I]-Live[I]);
    assert(Peak(Delta,0,9721)==0 && Peak(Delta,13642,16000)==0);
    // Первые 15 мс в правом канале — прямой удар до первого отражения.
    // Каждый фрагмент в петле воспроизводит его без изменения высоты.
    for (int Tick:{1,2,7,10,15,19,22})
    {
        const int Start=9540*Ms+int(std::lround(Tick*Rate/5.5));
        assert(Peak(Delta,Start/Ms,Start/Ms+16)>2000);
        double XX=0.,YY=0.,XY=0.;
        for (int J=0;J<15*Ms;++J)
        {
            const double X=Live[2*(8860*Ms+J)+1],Y=Delta[2*(Start+J)+1];
            XX+=X*X;
            YY+=Y*Y;
            XY+=X*Y;
        }
        assert(XY/std::sqrt(XX*YY)>.99999);
    }
}

bool Wind(Pcm& V,const std::filesystem::path& Dir)
{
    PosadkaSound::RoomTone Room;
    for (int I:{3,4})
    {
        std::ifstream In(Dir/(std::string(Room.Names[I])+".pcm"),std::ios::binary|std::ios::ate);
        const std::streamoff Size=In.tellg();
        if (Size<4800 || Size%2) return false;
        Room.Clips[I].resize(Size/2);
        if (!In.seekg(0).read(reinterpret_cast<char*>(Room.Clips[I].data()),Size)) return false;
    }
    Room.Mix(V.data(),Frames);
    return true;
}

void CheckFinale(const PosadkaSound::Master& Master)
{
    using namespace PosadkaStory;
    using Tape=PosadkaSound::FinaleTrack;
    int Cases=0;
    for (auto End:{Ending::Premiere,Ending::SecondTake,Ending::TsarevAlone,Ending::UtyugAlone})
    for (auto Version:{Job::Kept,Job::Broken,Job::Missed})
    for (bool Legacy:{true,false})
    for (bool Rescue:{true,false})
    {
        Campaign C;
        C.Place=Stop::End;
        C.Mode=Phase::Scene;
        C.Mix=Version;
        C.Final=End;
        C.Legacy=Legacy;
        C.Live=C.Receipt=C.Together=Rescue;
        C.Film=C.Caught=false;
        C.Keys=Job::Missed;
        Tape Mixer;
        Mixer.Start(C);
        int Heard[4]{};
        Pcm Room(Tape::Buffer*2);
        for (int First=0;First<13*Tape::Rate && First<C.Duration()*Tape::Rate;)
        {
            C.Time=double(First)/Tape::Rate;
            const int Count=Mixer.Fill(C,317,Room.data());
            Pcm Out=Room;
            Mixer.Playback(C,Master,Count,Out.data());
            assert(Count>0 && Count<=Tape::Buffer);
            assert(std::all_of(Out.begin(),Out.begin()+2*Count,[](int V){return std::abs(V)<32767;}));
            for (int I=0;I<Count;++I)
                if (Out[2*I]!=Room[2*I] || Out[2*I+1]!=Room[2*I+1])
                    ++Heard[(First+I)/(4*Tape::Rate)];
            First+=Count;
        }
        const bool Start=!Legacy && End==Ending::Premiere && Version!=Job::Missed && !(Rescue && Version==Job::Broken);
        assert(!Heard[0] && !Heard[3]);
        assert((Heard[1]>0)==Start && (Heard[2]>0)==(Start && Version==Job::Kept));
        ++Cases;
    }
    assert(Cases==48);
}

void VerifyMusic(PosadkaSound::Master& Master,const std::filesystem::path& Source)
{
    std::ifstream Input(Source,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(Input),{}};
    assert(int(Data.size())==Master.Bytes && Master.Load(Data.data(),int(Data.size())));
    assert(!Master.Load(Data.data(),int(Data.size()-1)) && !Master.Ready());
    Data[3000]^=1;
    assert(!Master.Load(Data.data(),int(Data.size())));
    Pcm Silent(Frames*2);
    Master.OnTheBet(Silent.data(),Frames,0.);
    assert(Peak(Silent)==0);
    Data[3000]^=1;
    assert(Master.Load(Data.data(),int(Data.size())) && Master.Ready());

    // The same two-channel probe used by -PosadkaSmoke -PosadkaStory.
    int16_t Check[1024]{};
    Master.OnTheBet(Check,512,9.54);
    for (int Side:{0,1})
    {
        int High=0;
        for (int J=0;J<512;++J) High=std::max(High,std::abs(int(Check[2*J+Side])));
        assert(High>=500);
        std::fprintf(stderr,"YA TSAREV channel %d peak %d\n",Side,High);
    }
    CheckFinale(Master);
    // Номер отсчёта задаётся с начала сцены. Дубль после R должен совпадать
    // при любой длине пакета, в том числе по обе стороны сигнала REC.
    for (int Cut=0;Cut<=4;++Cut)
    {
        const double Delay=Cut&1 ? .72:0.,Wait=Cut&2 ? 1.2:0.;
        const auto Mix=[&](int Block)
        {
            Pcm V(Frames*2);
            for (int I=0;I<Frames;I+=Block)
            {
                const int N=std::min(Block,Frames-I);
                if (Cut==4) Master.OnTheBet(&V[2*I],N,double(I)/Rate);
                else Master.FirstRow(&V[2*I],N,double(I)/Rate,Delay,Wait);
            }
            return V;
        };
        const auto Reference=Mix(Frames);
        if (Cut<4)
        {
            const int In=Delay>0 ? 6320:5600,Out=Wait>0 ? 13200:12000;
            assert(Peak(Reference,0,In)==0 && Peak(Reference,In,In+500)>500);
            assert(Peak(Reference,Out,16000)==0 && Peak(Reference,Out-500,Out)>500);
        }
        else assert(Peak(Reference,0,500)>500 && Peak(Reference,15500,16000)>500);
        for (int Block:{512,1993,Rate/30,Rate/60,Rate/120}) assert(Reference==Mix(Block));
    }
}

bool Write(const std::filesystem::path& Path,const Pcm& V)
{
    static_assert(std::endian::native==std::endian::little);
    std::ofstream File(Path,std::ios::binary);
    const auto Put=[&](uint32_t Value,int N)
    {
        for (int J=0;J<N;++J) File.put(char((Value>>(8*J))&255));
    };
    File<<"RIFF"; Put(36+4*Frames,4); File<<"WAVEfmt "; Put(16,4);
    Put(1,2); Put(2,2); Put(Rate,4); Put(4*Rate,4); Put(4,2); Put(16,2);
    File<<"data"; Put(4*Frames,4);
    File.write(reinterpret_cast<const char*>(V.data()),4*Frames);
    File.close();
    return File.good();
}
}

int main(int argc,char** argv)
{
    const bool Export=argc>1;
    if (Export && (argc<3 || argc>5 || std::string_view(argv[1])!="--wav")) return 2;
    const Pcm Live=Track(false),Sampled=Track(true);
    Compare(Live,Sampled);
    Pcm Bed(2*Frames);
    if (argc>=4 && !Wind(Bed,argv[3])) return 3;
    if (Export) std::filesystem::create_directories(argv[2]);
    PosadkaSound::Master Master;
    if (argc==5) VerifyMusic(Master,argv[4]);
    std::puts("take,peak_pcm,bell_peak,door_rms,body_rms,first_insert_rms,wind_peak,ya_tsarev");
    for (bool Caught:{false,true})
    {
        Pcm Mix=Bed;
        const auto& Reference=Caught ? Sampled:Live;
        for (int I=0;I<Frames;I+=1993)
            Foley(Mix.data()+2*I,std::min(1993,Frames-I),double(I)/Rate,Caught);
        for (int I=0;I<2*Frames;++I) assert(int(Bed[I])+Reference[I]==Mix[I]);
        Master.OnTheBet(Mix.data(),Frames,0.);
        assert(Peak(Mix)<32767);
        const char* Name=Master.Ready() ? (Caught ? "bet.wav":"bet-live.wav"):(Caught ? "sampled.wav":"live.wav");
        std::printf("%s,%d,%d,%.2f,%.2f,%.2f,%d,%d\n",Name,Peak(Mix),Peak(Mix,8860,8870),
                    Rms(Mix,9400,9530),Rms(Mix,9540,9640),Rms(Mix,9722,9822),Peak(Bed),int(Master.Ready()));
        if (Export && !Write(std::filesystem::path(argv[2])/Name,Mix)) return 4;
    }
}
