// №65. ./HeirSound > heir-sound.csv
// Слова замещены тестовыми сигналами. Проверяем каждый отсчёт в момент нажатия.
#include "HeirTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaHeir;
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

// Вычитаем ослабленный фон берега и сверяем каждую стереопару с №64.
// На первом заходе нет вдоха, на повторном он слышен перед двумя выдохами.
void Recording()
{
    namespace Cinema=PosadkaCinema::Foley;
    Audio Reel(Cinema::PlayMs*96);
    Cinema::Detail::Chuckle(Reel);
    Take V;
    V.Cut(Phase::Play);
    const auto Bed=Foley::Detail::Riverbank(4800,8741);
    const auto First=Foley::Sound(V);
    V.Hit=true;V.Lock=2.4;
    const auto Second=Foley::Sound(V);
    const auto Check=[&](const Audio& Track,int At,int In,int Span)
    {
        for (int I=0;I<Span*96;++I)
        {
            const int N=At*96+I;
            assert(Track.at(N)==std::lround((1.-.82)*Bed.at(N)+Reel.at(In*96+I)));
        }
    };
    Check(First,400,4000,704);
    Check(Second,3300,3905,95);
    Check(Second,4000,4000,704);
    assert(std::equal(First.begin(),First.begin()+2400*96,Second.begin()));
    assert(std::equal(First.begin()+3200*96,First.end(),Bed.begin()+3200*96));
    assert(Rms(Second,1,3340,3380)>3.*Rms(Second,1,3300,3310));
    for (int At:{400,4000})
    {
        const double One=Rms(Second,1,At+41,At+141);
        const double Two=Rms(Second,1,At+375,At+456);
        assert(One>Two && Two>3.*Rms(Second,1,At+266,At+321));
    }
    assert(Rms(First,0,2400,2420)>2.*Rms(First,0,2310,2330));
}

void Rewind()
{
    for (int Hz:{30,60,120}) for (int Delay:{-1,0,1}) for (bool Assist:{false,true})
    {
        Take V;
        V.Cut(Phase::Play);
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
    V.Cut(Phase::Call);
    const auto Track=Foley::Sound(V);
    for (int At:{102,608})
    {
        const double Buzz=Rms(Track,0,At,At+108);
        assert(Buzz>Rms(Track,1,At,At+108) && Buzz>3.*Rms(Track,0,420,513));
    }
    assert(Level(Voice::Anton,900)>2.*Level(Voice::Anton,60));
    assert(Level(Voice::Anton,900)>1.5*Level(Voice::Anton,9500));
    assert(Level(Voice::Roma,9500)>Level(Voice::Anton,9500));
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0;
    std::puts("phase,copy,hit,pick,key,actor,start_ms,end_ms,fx_peak,mix_peak,rms_l,rms_r");
    HeirTakes([&](const char* Scene,const Take& V)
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
                if (W.Actor==Voice::Roma) assert(std::abs(A-B)<.01*A);
                else assert(W.Actor==Voice::Tsarev ? B>A:A>B);
                ++Lines;
                --N;
            }
            std::printf("%s,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f\n",
                Scene,V.Copy,int(V.Hit),V.Pick,W.Id,W.Silent ? "fx":Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B);
        }
        assert(!N);
        if (V.Now==Phase::Play) assert(Track==Bed);
    });
    assert(Lines==26 && Silent==4 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Recording();
    Rewind();
    Phone();
    Windows();
}
