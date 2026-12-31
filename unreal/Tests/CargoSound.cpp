// №72. ./CargoSound > cargo-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaCargoProps.h"
#include "CargoTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaCargo;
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

// Заново запускаем только незавершённую фазу. Сохраняются первая
// защёлка, предупреждение, выбор по тросу и результат оклика.
void Resume()
{
    struct Prior {bool Load(std::string_view,Reading&) const {return false;}};
    for (int Hz:{30,60,120})
    {
        Reading B;
        while (B.Page<72) assert(B.Record(1,true));
        Take V;V.Begin(B,{});
        const auto ResumeAt=[&](Phase Next)
        {
            const auto Disk=V.Progress().Save(B,B.Encode());
            Prior Older;Order O;Reading R;
            assert(Disk.starts_with("C72/") && O.Load(Disk,R,Older) && O==V.Progress());
            Take Replay;Replay.Begin(R,O);
            assert(Replay.Now==Next && Replay.T==0.);
            assert(Foley::Sound(Replay)==Foley::Sound(V));
            V=Replay;
        };
        const auto Wait=[&](int Frames){while (Frames-->0) V.Advance(1./Hz,0,false);};
        Wait(4*Slot*Hz/1000);
        assert(V.Now==Phase::Choose);
        V.Advance(1./Hz,2,false);
        Wait(Hz);
        ResumeAt(Phase::Close);
        Wait(3*Slot*Hz/1000);
        V.Advance(1./Hz,2,false);
        Wait(12*Hz/10);
        ResumeAt(Phase::Locks);
        assert(V.Mask==2 && Foley::Sound(V).empty());
        V.Advance(1./Hz,1,false);
        Wait(12*Hz/10);
        ResumeAt(Phase::Alarm);
        Wait(3*Slot*Hz/1000);
        ResumeAt(Phase::Standby);
        V.Advance(1./Hz,0,true);
        Wait(Hz);
        V.Advance(1./Hz,0,true);
        Wait(4*Hz);
        assert(V.Say().Silent);
        ResumeAt(Phase::After);
        assert(V.Pick==1 && V.Strap==2 && V.Say().Actor==Voice::Utug);
        Wait(6*Slot*Hz/1000);
        assert(V.Ready() && Foley::Sound(V).empty());
        V.Advance(1./Hz,0,false,true);
        V.Advance(1./Hz,0,true);
        Wait(2*Hz);
        assert(V.Pick==2 && std::string_view(V.Say().Id)=="m72_late");
    }
}

void Signals()
{
    Take V;
    V.Cut(Phase::Close);
    V.Strap=1;const auto Near=Foley::Sound(V);
    V.Strap=2;const auto Far=Foley::Sound(V);
    assert(Rms(Near,0,1450,1510)>3.*Rms(Near,0,1310,1370));
    assert(Rms(Near,0,3610,3690)>Rms(Far,0,3610,3690));
    assert(std::equal(Near.begin(),Near.begin()+2800*96,Far.begin()));
    for (int Side:{1,2})
    {
        V.Side=Side;V.Cut(Phase::Latch);
        const auto Latch=Foley::Sound(V);
        const int Ear=Side-1;
        assert(Latch.size()==1200*96);
        assert(Rms(Latch,Ear,550,604)>Rms(Latch,1-Ear,550,604));
        assert(Rms(Latch,Ear,550,604)>3.*Rms(Latch,Ear,470,524));
        for (int Hz:{30,60,120}) for (int I=0;I<Hz;++I)
        {
            V.T=double(I)/Hz;
            assert(!V.Audible() && (Clip(V,Side)>.999999)==(I*1000>=550*Hz));
            assert(!Clip(V,3-Side));
        }
    }
    for (bool Stub:{false,true}) for (bool Tuned:{false,true})
    {
        V={};V.Stub=Stub;V.Tuned=Tuned;V.Cut(Phase::Call);
        const int At=int(V.Start()*1000.+.5);
        const auto Signal=Foley::Sound(V);
        assert(Signal.size()==1450*96);
        assert(Rms(Signal,0,At,At+40)>Rms(Signal,1,At,At+40));
        assert(Rms(Signal,0,At,At+40)>2.*Rms(Signal,0,At-90,At-50));
        for (int Hz:{30,60,120}) for (int I=0;I*1000<1450*Hz;++I)
        {
            V.T=double(I)/Hz;
            assert(!V.Audible() && Visible(V,Alert)==(I*1000>=At*Hz));
        }
    }
    V.Pick=1;V.Cut(Phase::After);
    const auto After=Foley::Sound(V);
    V.CarryClick=true;
    const auto Early=Foley::Sound(V);
    V.CarryClick=false;
    assert(Rms(Early,0,0,40)>Rms(After,0,0,40));
    assert(std::equal(After.begin()+Slot*96,After.end(),Early.begin()+Slot*96));
    const auto Base=Foley::Detail::Engine(V.Now,Foley::SpanMs(V));
    // Проверка по фактическому сигналу. Первая атака слева, после неё
    // отражение справа, на полторы секунды фон приглушён и вновь возвращается.
    assert(std::equal(After.begin(),After.begin()+2720*96,Base.begin()));
    assert(Rms(After,0,2720,2740)>Rms(After,1,2720,2740));
    assert(Rms(After,0,2720,2740)>3.*Rms(After,0,2650,2670));
    assert(Rms(After,0,3320,3500)<Rms(Base,0,3320,3500));
    assert(std::equal(After.begin()+4500*96,After.begin()+4800*96,Base.begin()+4500*96));
    for (int Hz:{30,60,120})
    {
        V.T=std::ceil(2.72*Hz)/Hz;
        assert(Flash(V)>.99f && V.Say().Silent);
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
    const bool Left=W.Actor==Voice::Utug,ViaRadio=W.Actor==Voice::Bpanchik || W.Actor==Voice::Tsarev;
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
    std::puts("phase,city,tape,warned,stub,tuned,strap,mask,side,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    CargoTakes([&](const char* Scene,const Take& V)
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
                if (!V.Parts()) ++Counts; else ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.City,V.Tape,V.Warned,V.Stub,V.Tuned,V.Strap,V.Mask,V.Side,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==66 && Silent==10 && Counts==8 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Resume();
    Signals();
    Windows();
}
