// №74. ./BackwaterSound > backwater-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaBackwaterProps.h"
#include "BackwaterTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaBackwater;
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

// Последний допустимый кадр QTE может уже открыть следующий план.
// Очередь ремня остаётся независимой от удара и доигрывает до конца.
void Signals()
{
    const auto Lock=Foley::Belt();
    assert(Lock.size()==96*418 && Peak(Lock)<19000);
    assert(Rms(Lock,0,90,115)>4.*Rms(Lock,0,42,67));
    for (bool Convoy:{false,true})
    {
        Take V;V.Convoy=Convoy;V.Cut(Phase::Brace);
        const auto Prompt=Foley::Sound(V);
        const int At=Convoy ? 450:650;
        assert(Prompt.size()==96*1450);
        assert(Rms(Prompt,1,At,At+35)>2.*Rms(Prompt,1,At-45,At-10));
        for (int Hz:{30,60,120})
        {
            const int First=(At*Hz+999)/1000,End=(1450*Hz+999)/1000;
            for (int Frame:{-1,First-1,First,End-1})
            {
                V={};V.Convoy=Convoy;V.Cut(Phase::Brace);
                for (int I=0;I<End;++I)
                {
                    assert(Visible(V,Warning)==(!V.Braced && V.T+1.e-6>=At*.001));
                    V.Advance(1./Hz,0,I==Frame);
                }
                const bool Hit=Frame>=First;
                assert(V.Now==Phase::Splash && V.Pick==(Hit ? 1:2));
                if (!Hit) {assert(!V.PressAt && !V.Braced);continue;}
                assert(V.PressAt>=At*.001-1.e-6 && V.PressAt<=Deadline);
                const double Since=V.PressAt-Deadline+Foley::BeltMs*.001;
                V.Cut(Since<0. ? Phase::Brace:Phase::Splash);
                V.T=Since<0. ? Since+Deadline:Since;
                assert(Press(V)>.9999);
            }
        }
    }
    Take V;V.Cut(Phase::Splash);V.Pick=1;
    const auto Safe=Foley::Sound(V);
    V.Pick=2;const auto Hurt=Foley::Sound(V);
    const auto Base=Foley::Detail::Cabin(V,Foley::SpanMs(V));
    assert(std::equal(Base.begin(),Base.begin()+120*96,Safe.begin()));
    assert(std::equal(Hurt.begin(),Hurt.begin()+1441*96,Safe.begin()) && Hurt!=Safe);
    assert(Rms(Safe,0,120,155)>Rms(Safe,1,120,155));
    assert(Rms(Safe,0,650,1040)>Rms(Safe,0,4120,4510)*3.);
    assert(Rms(Safe,1,2475,2555)>Rms(Base,1,2475,2555)*2.);
    for (int At:{120,640,1380})
    {
        assert(Rms(Safe,1,At,At+31)>Rms(Safe,1,At-43,At-12)*1.45);
        for (int Hz:{30,60,120})
        {
            V.T=std::floor(At*.001*Hz)/Hz;
            assert(Punch(V)<.001);
            V.T+=2./Hz;
            assert(Punch(V)>.0 && V.Say().Silent);
        }
    }
    // Складываем обе очереди при каждом возможном нажатии вплоть
    // до последнего кадра. До границы фазы идёт сигнал, далее уже вода.
    for (bool Convoy:{false,true})
    {
        V={};V.Cut(Phase::Brace);V.Convoy=Convoy;
        const auto Prompt=Foley::Sound(V);
        const int End=int(Prompt.size());
        for (int Hz:{30,60,120})
            for (int N=int(V.Start()*Hz);N<=int(std::ceil(Deadline*Hz));++N)
            {
                const int First=std::min(End,N*96000/Hz);
                for (int I=0;I<int(Lock.size());++I)
                {
                    const int At=First+I;
                    const int Main=At<End ? Prompt[At]:Safe[At-End];
                    assert(std::abs(Main+Lock[I])<30000);
                }
            }
    }
}

// В сохранении уже есть результат, но отдельная очередь нажатия
// не должна проигрываться повторно при восстановлении.
void Resume()
{
    Reading B;
    while (B.Page<74) assert(B.Record(1,true));
    for (int Hz:{30,60,120}) for (bool Buckle:{false,true})
    {
        Take V;
        V.Begin(B,{true,true,true,0});
        for (int I=0;I<4*Hz && V.Now!=Phase::Splash;++I)
            V.Advance(1./Hz,0,Buckle && V.Window());
        assert(V.Now==Phase::Splash && V.Pick==(Buckle ? 1:2));
        assert((V.PressAt>0.)==Buckle);
        Take R;
        R.Begin(B,V.Progress());
        assert(R.Now==Phase::Splash && R.PressAt==0. && R.Braced==Buckle);
        assert(Foley::Sound(R)==Foley::Sound(V));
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
    const bool Left=W.Actor==Voice::Utug,ViaRadio=W.Actor==Voice::Tsarev;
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
    std::puts("phase,convoy,mechanic,side,last_call,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    BackwaterTakes([&](const char* Scene,const Take& V)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[4]{};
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
            std::printf("%s,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Convoy,V.Mechanic,V.Side,V.LastCall,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==37 && Silent==8 && Counts==2 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Signals();
    Resume();
    Windows();
}
