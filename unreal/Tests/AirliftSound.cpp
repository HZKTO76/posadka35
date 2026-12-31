// №69. ./AirliftSound > airlift-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
#include "AirliftTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaAirlift;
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

void Signals()
{
    Take V;
    V.Cut(Phase::Board);
    const auto Boarding=Foley::Sound(V);
    for (int At:{4320,6660})
    {
        const double Hit=Rms(Boarding,1,At,At+30);
        assert(Hit>1.7*Rms(Boarding,1,At-240,At-210));
        assert(Hit>Rms(Boarding,0,At,At+30));
    }
    V.Cut(Phase::Ride);
    const auto Car=Foley::Sound(V);
    V.Code=2;
    const auto Trophy=Foley::Sound(V);
    assert(std::equal(Car.begin(),Car.begin()+885*96,Trophy.begin()));
    assert(Rms(Trophy,1,885,931)>Rms(Car,1,885,931));
    assert(Rms(Car,1,2400,2480)>1.5*Rms(Car,1,2290,2370));
    V.Cut(Phase::Entry);
    const auto Flight=Foley::Sound(V);
    assert(Rms(Flight,0,2100,2460)>Rms(Flight,1,2100,2460));
    assert(Rms(Flight,0,6800,7090)<Rms(Flight,1,6800,7090));
    V.Cut(Phase::Proof);
    const auto Blank=Foley::Sound(V);
    V.Copy=true;
    const auto Copy=Foley::Sound(V);
    assert(std::equal(Blank.begin(),Blank.begin()+550*96,Copy.begin()));
    assert(Rms(Copy,0,550,608)>8.*Rms(Blank,0,550,608));
    assert(Rms(Copy,0,1170,1380)>Rms(Copy,1,1170,1380));
    assert(Rms(Copy,1,1550,1670)>Rms(Copy,0,1550,1670));
    assert(Rms(Blank,1,1810,1860)>4.*Rms(Copy,1,1810,1860));
    for (int Code:{1,2,3})
    {
        V.Cut(Phase::Sweep);V.Code=Code;
        const auto Reel=Foley::Sound(V);
        assert(Reel.size()==3000*96);
        for (int I=0;I<3;++I)
        {
            const int Light=I*1000,Hit=Light+500;
            assert(Rms(Reel,0,Light+8,Light+55)>4.*Rms(Reel,0,Light+370,Light+420));
            const double Pulse=Rms(Reel,0,Hit,Hit+51)+Rms(Reel,1,Hit,Hit+51);
            assert((Pulse>1100.)==(I+1==Code));
        }
        for (int Hz:{30,60,120})
        {
            V={};V.Cut(Phase::Sweep);V.Code=Code;
            for (int I=0;I<3*Hz;++I)
            {
                assert(V.Lit()==I/Hz+1);
                if (I==(2*Code-1)*Hz/2) assert(V.Window());
                V.Advance(1./Hz,0,false);
            }
            assert(V.Now==Phase::Miss);
            for (int I=0;I*1000<Hz*Slot;++I) V.Advance(1./Hz,0,false);
            assert(!V.Audible());
            V.Advance(1./Hz,3,false);
            assert(V.Now==Phase::Sweep && V.Auto && Foley::Sound(V)==Reel);
            for (int I=0;I<(2*Code-1)*Hz/2;++I) V.Advance(1./Hz,0,false);
            assert(V.Now==Phase::Proof && V.Copy && V.Assist);
        }
    }
}

// Сверяем прямой звук и панораму по исходному моно, вычитаем голос из
// результата для измерения приглушения фона в речевом окне.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto& W=L.Part;
    const bool Driver=W.Actor==Voice::Utug;
    Audio Solo(Bed.size()),WithRoom=Bed;
    const PosadkaConvoy::Dialogue::Line Mic{{},W.Id,Dialogue::Actor(W.Actor),
        W.Text,L.StartMs,Slot,Driver ? 65:51,Driver ? 51:65};
    for (auto* Track:{&Solo,&WithRoom})
        assert(PosadkaConvoy::Dialogue::Mix(*Track,Mic,Data.data(),Data.size()));
    assert(WithRoom==Out);
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (A>B)==Driver);
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        Residual+=std::pow(double(Out[N])-Solo[N],2);
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0,Sweeps=0;
    std::puts("phase,code,memory,copy,assist,told,rent,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    AirliftTakes([&](const char* Scene,const Take& V)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[5]{};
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
        for (int I=0;I<std::max(V.Parts(),1);++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=V.Parts() ? First+Slot:Span;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
                if (V.Now==Phase::Sweep) ++Sweeps; else ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Code,V.Memory,V.Copy,V.Assist,V.Told,V.Rent,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==92 && Silent==3 && Sweeps==3 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Signals();
    Windows();
}
