// №76. ./SilenceSound > silence-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaSilenceProps.h"
#include "SilenceTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaSilence;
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

// Ключи слышны отдельно от мотора в обеих конфигурациях пульта.
// Нажатие на неверной дорожке не тянет за собой фейдер.
void Signals()
{
    const auto Reject=Foley::Reject();
    assert(Reject.size()==96*Foley::RejectMs && Peak(Reject)>500 && Peak(Reject)<16000);
    assert(Rms(Reject,0,49,89)>Rms(Reject,0,5,42)*2.);
    for (int Motor:{1,2})
    {
        Take V;V.Cut(Phase::Listen);V.Motor=Motor;
        const auto Both=Foley::Sound(V);
        V.Monitor=Motor;
        const auto Idle=Foley::Sound(V);
        V.Monitor=3-Motor;
        const auto Keys=Foley::Sound(V);
        const int Ch=Motor-1;
        assert(Rms(Idle,Ch,200,5000)>Rms(Idle,1-Ch,200,5000)*1.5);
        assert(Rms(Idle,Ch,2222,5000)>Rms(Keys,Ch,2222,5000)*4.);
        assert(std::equal(Idle.begin()+2222*96,Idle.end(),Both.begin()+2222*96));
        for (int At:Foley::Knocks)
        {
            assert(Rms(Keys,1-Ch,At,At+34)>Rms(Keys,Ch,At,At+34));
            assert(Rms(Keys,1-Ch,At,At+34)>Rms(Keys,1-Ch,At-45,At)*3.);
            assert(!Foley::Keys(At-1) && Foley::Keys(At) && Foley::Keys(At+169) && !Foley::Keys(At+170));
            assert(Foley::Keys(Foley::LoopMs+At));
        }
        for (int Hz:{30,60,120})
        {
            Take Run=V;
            Run.Advance(1./Hz,0,true);
            assert(Run.Warning>0. && Run.Gain()==1.f);
            Run.Advance(1./Hz,Motor,false);
            assert(Run.T==0. && Run.Monitor==Motor && Foley::Sound(Run)==Idle);
            for (int I=0;I<int(Hz*Take::Hold);++I)
            {
                const double Before=Run.Gain();
                Run.Advance(1./Hz,0,true);
                assert(Run.Gain()<Before);
            }
            assert(Run.Now==Phase::Quiet && Run.Gain()<.03 && Run.Say().Silent);
        }
    }
    Take V;V.Cut(Phase::After);V.Pick=2;
    const auto Cable=Foley::Sound(V);
    const int Cut=Foley::UnplugMs;
    assert(Rms(Cable,1,Cut,Cut+28)>Rms(Cable,1,Cut-55,Cut-10)*1.51);
    assert(Rms(Cable,0,Cut+608,Cut+1000)*4.<Rms(Cable,0,Cut-655,Cut-373));
    // Если проход к отцу открыт, у ворот глохнут три разные машины.
    V.Pick=3;V.LastCall=true;
    const auto Crowd=Foley::Sound(V);
    const auto Level=[&](int At)
    {
        return Rms(Crowd,0,3*Slot+At,3*Slot+At+140)+Rms(Crowd,1,3*Slot+At,3*Slot+At+140);
    };
    assert(Level(0)>Level(420) && Level(420)>Level(1170) && Level(1170)>Level(1900));
    V.Mechanic=V.Family=true;
    const auto Family=Foley::Sound(V);
    assert(Level(0)>Rms(Family,1,3*Slot,3*Slot+140)*4.);
}

// Вычитаем голосовой тестовый сигнал из полного микса. Проверяем
// приглушение шумов, точные границы и расположение голоса в стерео.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    Audio Solo(Bed.size());
    assert(Dialogue::Overlay(Solo,L,Data.data(),Data.size()));
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (A>B)==(L.Part.Actor==Voice::Tsarev));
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
    std::puts("phase,hurt,towed,last_call,mechanic,family,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    SilenceTakes([&](const char* Scene,const Take& V,const auto&)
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
        assert(High>90 && High<28000);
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
            std::printf("%s,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Hurt,V.Towed,V.LastCall,V.Mechanic,V.Family,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==30 && Silent==4 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Signals();
    Windows();
}
