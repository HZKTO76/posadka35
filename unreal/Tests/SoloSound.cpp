// №63. ./SoloSound [Content/PosadkaStory/Music/r02.mp3] > solo-sound.csv
// Все дубли заменены проверочным сигналом. PCM на диск не выводим.
#include "SoloTakes.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaSolo;
using Dialogue::Limit;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;

Tape Probe(int Ms,int Freq)
{
    Tape Data(48*Ms);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Y=uint16_t(std::lround(11900.*std::sin(PosadkaCafe::WindowSound::Tau*Freq*double(I)/48000.)));
        Data[I]=uint8_t(Y);
        Data[I+1]=uint8_t(Y>>8);
    }
    return Data;
}

int Peak(const Audio& A)
{
    int High=0;
    for (int V:A) High=std::max(High,std::abs(V));
    return High;
}

double Rms(const Audio& A,int Ch,int Start,int End)
{
    double Sum=0.;
    for (int I=Start*48;I<End*48;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48.*(End-Start)));
}

void Invalid(const Audio& Bed,const Dialogue::Line& L)
{
    auto Out=Bed;
    const auto Check=[&](const Tape& Data)
    {
        assert(!Dialogue::Overlay(Out,L,Data.data(),Data.size()) && Out==Bed);
    };
    Check({});
    Check(Probe(99,400));
    Check(Probe(Limit+1,400));
    Check(Tape(4800));
    auto Data=Probe(100,400);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Limit+1,int(Bed.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0},Data.data(),Data.size()));
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

double VoiceLevel(Voice Role,int Freq)
{
    Audio Out(96*Limit);
    const auto Data=Probe(350,Freq);
    assert(Dialogue::Overlay(Out,{{Role,"probe",""},0},Data.data(),Data.size()));
    if (Role==Voice::Victoria)
        for (size_t N=0;N<Out.size();N+=2) assert(Out[N]==Out[N+1]);
    return Rms(Out,0,40,290);
}

// Измеряем весь вклад мастера. Позиция в исходной записи не прыгает
// при подсказке, смене исполнителя и возвращении громкости после хлопка.
void Recording(const PosadkaSound::Master& Music,const Audio& Dry,const Audio& Live)
{
    using PosadkaCafe::WindowSound::Soft;
    constexpr int Frames=7200*48;
    Audio Source(2*Frames);
    Music.OnTheBet(Source.data(),Frames,8.41);
    for (int I=0;I<Frames;++I)
    {
        const int Delta=I%115200-900*48;
        const double Duck=1.-.75*Soft(Delta+102*48,78*48)*Soft(179*48-Delta,126*48);
        const double Gain=.83*Soft(I-8*48,58*48)*Soft(Frames-8*48-I,174*48)*Duck;
        for (int Ch:{0,1})
        {
            const int N=2*I+Ch;
            assert(Live.at(N)-Dry.at(N)==std::lround(Gain*Source[N]));
        }
    }
    assert(Peak(Source)>3000);
}

void Signals(const Audio& Clip)
{
    static_assert(Foley::SignalMs(0)==900 && Foley::SignalMs(1)==3300 && Foley::SignalMs(2)==5700);
    for (int I=0;I<3;++I)
    {
        const int At=Foley::SignalMs(I);
        const int Near=I==1 ? 1:0;
        const double Cue=Rms(Clip,Near,At,At+15);
        assert(Cue>1500. && Cue>1.5*Rms(Clip,Near,At-18,At));
        assert(Cue>Rms(Clip,1-Near,At,At+15));
    }
    for (int Hz:{30,60,120}) for (bool Pass:{false,true})
    {
        Take V;
        V.Pick=Pass ? 3:1;
        V.Cut(Phase::Live);
        for (int Step=1;Step<=7200*Hz/1000;++Step)
        {
            const bool Hit=Step*1000==Foley::SignalMs(V.Hits)*Hz;
            const bool Tab=Hit && Pass && V.Hits==1;
            V.Advance(1./Hz,0,Hit && !Tab,Tab);
            if (Hit) assert(std::abs(1000.*V.T-Foley::SignalMs(V.Hits-1))<1.e-6);
        }
        assert(V.Now==Phase::Verse && V.Hits==3 && V.Shared==Pass);
    }
}

void Staging()
{
    Take V;
    V.Cut(Phase::Till);
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        const auto Clip=Foley::Sound(V);
        assert(Rms(Clip,0,860,883)>2.*Rms(Clip,0,822,845));
        assert(Rms(Clip,0,860,883)>Rms(Clip,1,860,883));
    }
    V.Cut(Phase::Count);
    auto Plain=Foley::Sound(V);
    V.Knock=true;
    auto Hotel=Foley::Sound(V);
    assert(Plain!=Hotel && std::equal(Plain.begin()+1800*96,Plain.end(),Hotel.begin()+1800*96));
    V.Cut(Phase::Verse);
    const auto Solo=Foley::Sound(V);
    V.Shared=true;
    const auto Pair=Foley::Sound(V);
    assert(Rms(Pair,1,9050,9550)>4.*Rms(Solo,1,9050,9550));
    assert(VoiceLevel(Voice::Victoria,900)>2.*VoiceLevel(Voice::Victoria,60));
    assert(VoiceLevel(Voice::Victoria,900)>1.5*VoiceLevel(Voice::Victoria,9500));
    assert(VoiceLevel(Voice::Utug,9500)>VoiceLevel(Voice::Victoria,9500));
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    PosadkaSound::Master Music,Empty;
    if (argc==2)
    {
        std::ifstream File(argv[1],std::ios::binary);
        std::vector<uint8_t> Bytes(PosadkaSound::Master::Bytes);
        if (!File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) || File.peek()!=EOF ||
            !Music.Load(Bytes.data(),int(Bytes.size()))) return 1;
    }
    std::set<std::string_view> Seen;
    int Lines=0,Live=0;
    std::puts("phase,pick,shared,assist,key,actor,start_ms,end_ms,master,fx_peak,mix_peak,rms_l,rms_r");
    SoloTakes([&](const char* Scene,const Take& V)
    {
        const auto Dry=Foley::Sound(V);
        const auto Bed=Foley::Sound(V,&Music);
        const int Span=Foley::SpanMs(V);
        const bool Master=Music.Ready() && V.Now==Phase::Live;
        assert(Bed.size()==size_t(Span)*96 && Dry==Foley::Sound(V,&Empty) && (Bed!=Dry)==Master);
        assert(Bed==Dialogue::Render(V,&Music,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts() && V.Now!=Phase::Live);return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        const auto Row=[&](const char* Id,const char* Actor,int First,int End,const Audio& Out)
        {
            std::printf("%s,%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%.2f,%.2f\n",
                Scene,V.Pick,int(V.Shared),int(V.Assist),Id,Actor,First,End,int(Master),
                High,Peak(Out),Rms(Out,0,First,End),Rms(Out,1,First,End));
        };
        int N=0;
        const auto Track=Dialogue::Render(V,&Music,[&](Audio& Out,const Dialogue::Line& L)
        {
            const auto Role=L.Part.Actor;
            assert(L.StartMs==N*Limit && std::string_view(L.Part.Id)==V.Say(N).Id);
            const auto Data=Probe(Limit,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            const int I=L.StartMs*96,J=I+int(Data.size())*2;
            assert(std::equal(Copy.begin(),Copy.begin()+I,Out.begin()));
            assert(std::equal(Copy.begin()+J,Copy.end(),Out.begin()+J));
            assert(!std::equal(Copy.begin()+I,Copy.begin()+J,Out.begin()+I));
            const int First=L.StartMs,End=First+Limit;
            const double A=Rms(Out,0,First,End),B=Rms(Out,1,First,End);
            assert(A>1800. && B>1800.);
            if (Role==Voice::Victoria) assert(std::abs(A-B)<.01*A);
            else assert(Role==Voice::Utug ? B>A:A>B);
            Row(L.Part.Id,Dialogue::Actor(Role),First,End,Out);
            ++N;
            return true;
        });
        assert(Peak(Track)<30000 && N==V.Parts());
        Lines+=N;
        if (V.Now==Phase::Live)
        {
            assert(!N && Track==Bed);
            if (!Live)
            {
                Signals(Dry);
                if (Master) {Signals(Bed);Recording(Music,Dry,Bed);}
            }
            Row("","fx",0,Span,Bed);
            ++Live;
        }
    });
    assert(Lines==59 && Live==6 && Seen.size()==std::size(Sheet));
    Staging();
}
