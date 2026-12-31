// №71. ./RelaySound > relay-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaRelayProps.h"
#include "RelayTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaRelay;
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

// Восстановление после смены канала и перед последними строками куплета.
void Resume()
{
    struct Prior {bool Load(std::string_view,Reading&) const {return false;}};
    for (int Hz:{30,60,120})
    {
        Reading B;
        while (B.Page<71) assert(B.Record(1,true));
        Take V;V.Begin(B,{});
        const auto ResumeAt=[&](Phase Next)
        {
            const auto Disk=V.Progress().Save(B,B.Encode());
            Prior Older;Order O;Reading R;
            assert(Disk.starts_with("R71/") && O.Load(Disk,R,Older) && O==V.Progress());
            Take Replay;Replay.Begin(R,O);
            assert(Replay.Now==Next && Replay.T==0.);
            assert(Replay.Band==Replay.Code && Foley::Sound(Replay)==Foley::Sound(V));
            V=Replay;
        };
        const auto Wait=[&](int Frames){while (Frames-->0) V.Advance(1./Hz,0,false);};
        Wait(4*Slot*Hz/1000);
        assert(V.Now==Phase::Dial);
        V.Advance(1./Hz,V.Code,false);
        Wait(16*Hz/10-1);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Find);
        Wait(3*Hz);
        ResumeAt(Phase::Find);
        Wait(5*Slot*Hz/1000);
        assert(V.Now==Phase::Choose);
        V.Advance(1./Hz,2,false);
        Wait(8*Hz);
        assert(V.Say().Actor==Voice::Bpanchik);
        ResumeAt(Phase::Answer);
        assert(V.Pick==2 && !V.Audible());
        int N=0;
        Dialogue::Render(V,[&](Audio&,const Dialogue::Line& L)
        {
            assert(L.StartMs==Slot*(++N));
            assert((L.Part.Actor==Voice::Bpanchik)==(N==3 || N==4));
            return false;
        });
        assert(N==5);
    }
}

void Signals()
{
    Take V;
    double Levels[3]{};
    for (int Code:{1,2,3}) for (int Band:{1,2,3})
    {
        V={};V.Code=Code;V.Tune(Band,false);
        const auto Listen=Foley::Sound(V);
        assert(Listen.size()==3000*96);
        Levels[std::abs(Band-Code)]=Rms(Listen,1,2000,2530);
        for (int At:{1000,1400})
        {
            const double Hit=Rms(Listen,0,At,At+60),Before=Rms(Listen,0,At-104,At-44);
            assert((Hit>4.*Before)==(Band==Code));
            if (Band==Code) assert(Hit>Rms(Listen,1,At,At+60));
        }
        for (int Hz:{30,60,120})
        {
            V={};V.Code=Code;V.Tune(Band,false);
            for (int I=0;I<3*Hz;++I)
            {
                assert(V.Now==Phase::Listen && !V.Audible());
                assert(Carrier(V)==(Code==Band && I*1000>=560*Hz));
                if (I*10>=16*Hz && I*10<=20*Hz) assert(V.Window()==(Code==Band));
                V.Advance(1./Hz,0,false);
            }
            assert(V.Now==Phase::Miss);
            for (int I=0;I*1000<Hz*Slot;++I) V.Advance(1./Hz,0,false);
            assert(!V.Audible());
            V.Advance(1./Hz,0,false,true);
            assert(V.Now==Phase::Listen && V.Auto && V.Band==V.Code);
            for (int I=0;I<18*Hz/10;++I) V.Advance(1./Hz,0,false);
            assert(V.Now==Phase::Find && V.Locked && V.Assisted);
        }
    }
    assert(Levels[2]>1.5*Levels[1] && Levels[1]>2.*Levels[0]);
    V.Cut(Phase::Answer);
    for (int Pick:{1,2})
    {
        V.Pick=Pick;
        const auto Bed=Foley::Sound(V);
        const int Side=Pick==1 ? 1:0;
        const double A=Rms(Bed,Side,350,420);
        assert(A>Rms(Bed,1-Side,350,420) && A>3.*Rms(Bed,Side,200,270));
        for (int Hz:{30,60,120}) for (int I=0;I<Hz;++I)
        {
            V.T=double(I)/Hz;
            assert(!V.Audible() && Sent(V)==(I*1000>=350*Hz));
            assert(Visible(V,Lamp)==(Sent(V) && Pick==1));
            assert(Visible(V,RecordLamp)==(Sent(V) && Pick==2));
        }
    }
}

// Сверяем радиосвязь и панораму по исходному моно, вычитаем голос из
// результата для измерения приглушения фона в речевом окне.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto& W=L.Part;
    const bool Left=W.Actor==Voice::Utug,ViaRadio=W.Actor==Voice::Bpanchik || W.Actor==Voice::Anton;
    Audio Solo(Bed.size()),WithRoom=Bed;
    const PosadkaConvoy::Dialogue::Line Mic{{},W.Id,Dialogue::Actor(W.Actor),
        W.Text,L.StartMs,Slot,ViaRadio ? 53:Left ? 64:53,ViaRadio ? 61:Left ? 53:64};
    for (auto* Track:{&Solo,&WithRoom})
    {
        if (ViaRadio)
        {
            using namespace PosadkaOpenAir::Dialogue;
            assert(Transmit(*Track,Mic,Data.data(),Data.size(),Link::Phone));
        }
        else assert(PosadkaConvoy::Dialogue::Mix(*Track,Mic,Data.data(),Data.size()));
    }
    if (ViaRadio)
    {
        auto Direct=Bed;
        assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()) && Direct!=Out);
    }
    assert(WithRoom==Out);
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (A>B)==Left);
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
    int Lines=0,Silent=0,Counts=0;
    std::puts("phase,city,told,warned,notice,stub,code,band,assisted,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    RelayTakes([&](const char* Scene,const Take& V)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[6]{};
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
                if (V.Now==Phase::Listen) ++Counts; else ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.City,V.Told,V.Warned,V.Notice,V.Stub,V.Code,V.Band,V.Assisted,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==71 && Silent==2 && Counts==9 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Resume();
    Signals();
    Windows();
}
