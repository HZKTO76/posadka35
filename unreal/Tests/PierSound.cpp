// №75. ./PierSound > pier-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaPierProps.h"
#include "PierTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaPier;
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

// Круг уходит из руки, петли скользят по доскам. Даже на длинном
// кадре бросок доигрывает до воды. На промахе всплеск короче возврата.
void Signals()
{
    const auto Launch=Foley::Throw(),Splash=Foley::Splash();
    assert(Launch.size()==96*Foley::ThrowMs && Splash.size()==96*Foley::SplashMs);
    assert(Peak(Launch)>800 && Peak(Launch)<16000 && Peak(Splash)>900 && Peak(Splash)<8400);
    assert(Foley::ThrowMs<1000.*(PosadkaLifebuoy::Cast::Flight()-.1));
    assert(Foley::SplashMs<1000.*(PosadkaLifebuoy::Cast::Pull-.1));
    assert(Rms(Launch,0,0,130)>Rms(Launch,1,0,130));
    assert(Rms(Splash,1,0,140)>2.*Rms(Splash,1,340,510));
    Take V;
    V.Cut(Phase::Pull);V.Pick=1;
    const auto Hand=Foley::Sound(V);
    V.Pick=2;V.Rope=true;V.Mechanic=true;
    const auto Helper=Foley::Sound(V);
    V.Mechanic=false;V.UnderDeck=true;
    const auto Deck=Foley::Sound(V);
    assert(Hand!=Helper && Helper!=Deck && Deck!=Hand);
    assert(std::equal(Deck.begin()+96*Slot,Deck.end(),Helper.begin()+96*Slot));
    assert(Rms(Deck,0,Slot+112,Slot+250)>2.*Rms(Deck,0,Slot,Slot+100));
    assert(Rms(Deck,1,Slot+780,Slot+1200)>Rms(Deck,0,Slot+780,Slot+1200));
    V.Cut(Phase::After);
    const auto Alone=Foley::Sound(V);
    V.Mechanic=true;
    assert(Alone!=Foley::Sound(V));
}

// Вычитаем голосовой тестовый сигнал из полного микса. Проверяем
// приглушение воды, точные границы и расположение голоса в стерео.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    Audio Solo(Bed.size());
    assert(Dialogue::Overlay(Solo,L,Data.data(),Data.size()));
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (A>B)==(L.Part.Actor==Voice::Tsarev));
    assert((A+B<8500.)==(L.Part.Actor==Voice::Anton));
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        const double Y=double(Out[N])-Solo[N];
        Residual+=Y*Y;
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0;
    std::puts("phase,hurt,mechanic,last_call,pick,under_deck,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    PierTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        if (V.Waiting())
        {
            auto Later=V;
            Later.T=Take::WashSeconds+.1;
            assert(!Later.Audible() && Later.WashCycle()==1 && Foley::Sound(Later)!=Bed);
        }
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[3]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Part=L.StartMs/Slot;
            assert(L.StartMs%Slot==0 && Part<V.Parts() && std::string_view(L.Part.Id)==V.Say(Part).Id);
            const auto Data=Probe(Slot,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[Part]=CheckMix(Copy,Out,L,Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000);
        if (V.Now==Phase::Grip)
        {
            const auto Splash=Foley::Splash();
            for (size_t I=0;I<Splash.size();++I) assert(std::abs(Track[I]+Splash[I])<30000);
            assert(Rms(Splash,1,0,620)*5.<Rms(Track,1,0,620));
        }
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=First+Slot;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
                ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Hurt,V.Mechanic,V.LastCall,V.Pick,V.UnderDeck,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==31 && Silent==3 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Signals();
    Windows();
}
