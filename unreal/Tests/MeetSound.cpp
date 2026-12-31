// №67. ./MeetSound > meet-sound.csv
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
#include "MeetTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaMeet;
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

// Для одинакового шага выпуск воздуха короче по затуханию, чем
// работа насоса. Оба источника находятся слева от судейской линейки.
void Controls()
{
    using namespace PosadkaMeet;
    for (int Hz:{30,60,120})
    {
        Take V;
        V.Cut(Phase::Dial);
        assert(Foley::Sound(V).empty());
        V.Advance(1./Hz,1,false);
        auto Down=Foley::Sound(V);
        assert(Down.size()==315*96 && Peak(Down)>1000);
        for (int I=0;I<2*Hz;++I) V.Advance(1./Hz,0,false);
        V.Advance(1./Hz,2,false);
        auto Up=Foley::Sound(V);
        assert(Down.size()==Up.size() && Down!=Up);
        for (auto* Track:{&Up,&Down}) assert(Rms(*Track,0,10,241)>Rms(*Track,1,10,241));
        assert(Rms(Down,0,14,38)>Rms(Up,0,14,38));
        assert(Rms(Up,0,195,235)>4.*Rms(Down,0,195,235));
        V={};V.Cut(Phase::Dial);V.Missed=true;
        V.Advance(1./Hz,3,false);
        const auto Auto=Foley::Sound(V);
        assert(Auto.size()==595*96 && Auto.size()>Down.size());
        V.Drop=0.;V.Target=55;
        assert(Foley::Sound(V).size()==665*96);
        V.Drop=55.;V.Target=0;
        assert(Foley::Sound(V).size()==665*96);
    }
}

void Lot()
{
    Take V;
    V.Cut(Phase::Entry);
    const auto Entry=Foley::Sound(V);
    assert(Rms(Entry,0,414,750)>Rms(Entry,1,414,750));
    // Кронштейн справа сдаёт до реплики Бпанчика, даже при отказе от замера.
    V.Cut(Phase::Mark);
    for (bool Measured:{false,true})
    {
        V.Measured=Measured;
        const auto Mark=Foley::Sound(V);
        const int Snap=Slot-318;
        assert(Rms(Mark,1,Snap,Snap+35)>Rms(Mark,0,Snap,Snap+35));
        assert(Rms(Mark,1,Snap,Snap+35)>2.*Rms(Mark,1,Snap-111,Snap-47));
    }
    V.Cut(Phase::Answer);
    V.Pick=1;const auto Spare=Foley::Sound(V);
    V.Pick=2;const auto Cup=Foley::Sound(V);
    V.Pick=3;const auto Lift=Foley::Sound(V);
    assert(Spare!=Cup && Cup!=Lift && Lift!=Spare);
    for (int N:{3687,4487})
    {
        assert(Rms(Lift,1,N,N+27)>Rms(Lift,0,N,N+27));
        assert(Rms(Lift,1,N,N+27)>3.*Rms(Lift,1,N-74,N-37));
    }
}
void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0;
    std::puts("phase,told,error,measured,assist,lift,pick,key,actor,start_ms,end_ms,fx_peak,mix_peak,rms_l,rms_r");
    MeetTakes([&](const char* Scene,const Take& V)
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
            assert(!W.Silent && A>1300. && B>1300.);
            assert(W.Actor==Voice::Bpanchik ? B>A:A>B);
            ++Lines;
            --N;
            std::printf("%s,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f\n",
                Scene,V.Told,V.Error,V.Measured,V.Assist,V.Lift,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B);
        }
        assert(!N);
        if (V.Now==Phase::Dial) assert(Track==Bed);
    });
    assert(Lines==42 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Controls();
    Lot();
    Windows();
}
