// №66. ./ScoreSound > score-sound.csv
// Слова замещены тестовыми сигналами. Проверяем каждый отсчёт в момент нажатия.
#include "ScoreTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaScore;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
constexpr int Slot=Foley::BeatMs;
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
    Check(Probe(Dialogue::Limit+1,400));
    Check(Tape(4800));
    auto Data=Probe(100,400);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Slot+1,int(Bed.size()/96)})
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

double Level(Voice Role,int Freq)
{
    Audio Out(2*Slot*96);
    const auto Data=Probe(500,Freq);
    assert(Dialogue::Overlay(Out,{{Role,"probe",""},Slot},Data.data(),Data.size()));
    return Rms(Out,0,Slot+71,Slot+460);
}

// В боксе слышны мотор у ворот, засов и пропуск. На столе переноска
// идёт справа к шву, после фиксации возвращается вправо.
void Bench()
{
    Take V;
    V.Cut(Phase::Entry);
    const auto Entry=Foley::Sound(V);
    assert(Rms(Entry,0,110,348)>Rms(Entry,1,110,348));
    assert(Rms(Entry,0,110,348)>2.*Rms(Entry,0,1050,1190));
    assert(Rms(Entry,0,4042,4110)>Rms(Entry,1,4042,4110));
    V.Cut(Phase::Pass);
    const auto Pass=Foley::Sound(V);
    assert(Rms(Pass,0,749,785)>Rms(Pass,1,749,785));
    V.Cut(Phase::Sweep);
    const auto First=Foley::Sound(V);
    V.Hit=true;V.Lock=2.4;
    const auto Second=Foley::Sound(V);
    for (const auto* Src:{&First,&Second})
    {
        assert(Rms(*Src,1,652,871)>Rms(*Src,0,652,871));
        for (int Ch:{0,1}) assert(Rms(*Src,Ch,2320,2410)>3.*Rms(*Src,Ch,2030,2130));
    }
    assert(Rms(Second,1,2980,3110)>2.*Rms(First,1,2980,3110));
    assert(Rms(Second,1,2980,3110)>Rms(Second,0,2980,3110));
    assert(std::equal(First.begin()+3700*96,First.end(),Second.begin()+3700*96));
}

void Sweep()
{
    for (int Hz:{30,60,120}) for (int Delay:{-1,0,1}) for (bool Assist:{false,true})
    {
        Take V;
        V.Cut(Phase::Sweep);
        V.Assist=Assist;
        const auto First=Foley::Sound(V);
        // Автоподхват может попасть между кадрами, время в очереди уже дальше метки.
        V.T=Take::Beat()+(Assist ? .25*(Delay+1)/Hz:Delay*Take::Margin)-1./Hz;
        V.Advance(1./Hz,0,!Assist);
        assert(V.Hit && std::abs(V.Lock-(Assist ? Take::Beat():V.T))<1.e-6);
        const int At=int(std::llround(V.T*48000.));
        const auto Full=Foley::Sound(V);
        assert(std::equal(First.begin(),First.begin()+2*std::llround(V.Lock*48000.),Full.begin()));
        auto Tail=Full;
        Foley::Resume(Tail,V);
        assert(Tail.size()+2*At==Full.size());
        for (int I=0;I<8*48;++I) for (int Ch:{0,1})
            assert(Tail[2*I+Ch]==int(Full[2*(I+At)+Ch])*I/(8*48));
        assert(std::equal(Tail.begin()+768,Tail.end(),Full.begin()+2*At+768));
        V.T+=1./Hz;
        assert(Foley::Sound(V)==Full);
    }
}

void Phone()
{
    Take V;
    V.Cut(Phase::Answer);
    V.Pick=1;
    const auto Call=Foley::Sound(V);
    V.Pick=2;
    const auto Down=Foley::Sound(V);
    assert(Rms(Call,1,216,336)>Rms(Call,0,216,336));
    // Проверяем именно гудок на 425 Гц. В те же мгновения в другой
    // ветке с этой стороны слышен шорох руки по корпусу телефона.
    const auto Ring=[](const Audio& Src)
    {
        double A=0.,B=0.;
        for (int N=200*48;N<440*48;++N)
        {
            const double PhaseRad=PosadkaCafe::WindowSound::Tau*425.*N/48000.;
            const double Value=Src.at(2*N+1);
            A+=Value*std::cos(PhaseRad);
            B+=Value*std::sin(PhaseRad);
        }
        return 2.*std::hypot(A,B)/(240.*48);
    };
    assert(Ring(Call)>1300. && Ring(Down)<180.);
    assert(Rms(Down,1,384,396)>Rms(Down,0,384,396));
    assert(Rms(Down,1,384,396)>2.*Rms(Down,1,855,971));
    assert(Rms(Down,1,7636,7712)>2.*Rms(Call,1,7636,7712));
    assert(Level(Voice::Tsarev,900)>2.*Level(Voice::Tsarev,60));
    assert(Level(Voice::Tsarev,900)>1.5*Level(Voice::Tsarev,9500));
    assert(Level(Voice::Anton,9500)>Level(Voice::Tsarev,9500));
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0;
    std::puts("phase,copy,waiver,seen,hit,pick,key,actor,start_ms,end_ms,fx_peak,mix_peak,rms_l,rms_r");
    ScoreTakes([&](const char* Scene,const Take& V)
    {
        const auto Bed=Foley::Sound(V);
        const int Span=Foley::SpanMs(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Limit=Dialogue::Limit;
            assert(L.StartMs%Slot==0 && std::string_view(L.Part.Id)==V.Say(L.StartMs/Slot).Id);
            const auto Data=Probe(Limit,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            const int I=L.StartMs*96,J=I+int(Data.size())*2;
            assert(std::equal(Copy.begin(),Copy.begin()+I,Out.begin()));
            assert(std::equal(Copy.begin()+J,Copy.end(),Out.begin()+J));
            assert(!std::equal(Copy.begin()+I,Copy.begin()+J,Out.begin()+I));
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=First+Dialogue::Limit;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                ++Silent;
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
            }
            else
            {
                assert(A>1300. && B>1300.);
                assert(W.Actor==Voice::Utug ? A>B:B>A);
                ++Lines;
                --N;
            }
            std::printf("%s,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f\n",
                Scene,V.Copy,int(V.Waiver),V.Seen,int(V.Hit),V.Pick,W.Id,W.Silent ? "fx":Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B);
        }
        assert(!N);
        if (V.Now==Phase::Sweep) assert(Track==Bed);
    });
    assert(Lines==49 && Silent==4 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Bench();
    Sweep();
    Phone();
    Windows();
}
