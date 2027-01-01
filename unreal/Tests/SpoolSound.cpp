// №78. ./SpoolSound > spool-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaSpoolProps.h"
#include "SpoolTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaSpool;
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

// Проверяем звук в тех же отсчётах, где контроллер принимает нажатие.
// Удалённый состав должен исчезать и из левого, и из правого канала.
void Signals()
{
    Audio First;
    for (bool Deck:{false,true})
    {
        Take V;V.Pick=1;V.Recorded=Deck;V.Cut(Phase::Listen);
        const auto Train=Foley::Sound(V),Room=Foley::Detail::Booth(4000,0,Deck);
        assert(Train.size()==4000*96 && Train!=First);
        First=Train;
        assert(std::equal(Room.begin()+96*1500,Room.begin()+96*2200,Train.begin()+96*1500));
        for (int Ch:{0,1})
        {
            const double Gap=Rms(Train,Ch,1500,2200);
            const double Left=Rms(Train,Ch,1200,1500),Right=Rms(Train,Ch,2200,2500);
            assert(Gap>10. && Left>4.*Gap && Right>4.*Gap);
        }
        for (int Hz:{30,60,120})
        {
            const int On=15*Hz/10,Off=22*Hz/10;
            for (int Press:{On-1,On,Off-1,Off})
            {
                Take Run=V;
                for (int I=0;I<4*Hz;++I)
                {
                    assert(Run.Now==Phase::Listen && !Run.Audible());
                    assert(Run.Window()==(I>=On && I<Off && !Run.Caught));
                    Run.Advance(1./Hz,0,I==Press);
                }
                assert(Run.Caught==(Press==On || Press==Off-1) && Run.Now==Phase::After);
            }
        }
        V.Cut(Phase::After);
        const auto Miss=Foley::Sound(V);
        V.Caught=true;
        const auto Hit=Foley::Sound(V);
        assert(std::equal(Hit.begin(),Hit.begin()+96*90,Miss.begin()));
        assert(std::equal(Hit.begin()+96*762,Hit.end(),Miss.begin()+96*762));
        for (int At:{90,460}) assert(Rms(Hit,1,At,At+44)>5.*Rms(Miss,1,At,At+44));
        // Тот же стук в другом месте очереди, включая её последние отсчёты.
        Audio Pair(96*672),Tail(96*12000);
        Foley::Answer(Pair,0);
        Foley::Answer(Tail,11888);
        assert(Peak(Pair)>2000 && std::equal(Tail.begin()+96*11888,Tail.end(),Pair.begin()));
    }
}

// №91. Подсказка совпадает с будкой, ответ без задержки. Эхо остаётся
// тише прямого сигнала и звучит только при успешном втором ударе.
void Replies()
{
    using Foley::Knock;
    for (int Bad:{-1,0,5}) assert(Knock(Bad).empty());
    const auto Wall=Knock(1),First=Knock(2),Second=Knock(3),Miss=Knock(4);
    Audio Pair(800*96);
    Foley::Answer(Pair);
    assert(Wall==Pair && First.size()==280*96 && Second.size()==600*96 && Miss.size()==First.size());
    for (int At:{90,460}) assert(Rms(Wall,1,At,At+36)>500.);
    assert(!Rms(Wall,1,0,90));
    for (const auto* TapePtr:{&First,&Second,&Miss})
    {
        assert(Rms(*TapePtr,0,0,4)>300. && Peak(*TapePtr)<22000);
        assert(!Rms(*TapePtr,0,int(TapePtr->size()/96)-5,int(TapePtr->size()/96)));
    }
    assert(First!=Miss && std::equal(Second.begin(),Second.begin()+157*96,First.begin()));
    const double Reflection=Rms(Second,1,157,201);
    assert(Reflection>Rms(First,1,157,201)*1.5 && Reflection<Rms(Second,1,0,44)*.6);
    assert(Reflection>Rms(Second,0,157,201));
    assert(!Rms(Second,1,420,600));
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
    const auto Role=L.Part.Actor;
    const bool Deck=Role==Voice::Anton,Call=Role==Voice::Engineer || Role==Voice::Dyusha;
    const bool Near=Role==Voice::Utug;
    assert(A>600. && B>600. && (A>B)==(Near || Deck));
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,L.StartMs,Slot,
        Deck ? 63:Call ? 53:Near ? 66:56,Deck ? 54:Call ? 62:Near ? 56:66};
    Audio Direct(Bed.size());
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert((Direct!=Solo)==(Call || Deck));
    if (Call || Deck)
    {
        using PosadkaOpenAir::Dialogue::Link;
        std::fill(Direct.begin(),Direct.end(),0);
        assert(PosadkaOpenAir::Dialogue::Transmit(Direct,Mic,Data.data(),Data.size(),Call ? Link::HandsFree:Link::Playback));
        assert(Direct==Solo);
    }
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
    std::puts("phase,recorded,engineer,caught,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    SpoolTakes([&](const char* Scene,const Take& V,const auto&)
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
        double Duck[5]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Part=L.StartMs/Slot;
            assert(L.StartMs%Slot==0 && Part<V.Parts() && std::string_view(L.Part.Id)==V.Say(Part).Id);
            const auto Data=Probe(Slot,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            const auto Original=Data;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[Part]=CheckMix(Copy,Out,L,Data);
            assert(Original==Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000);
        if (V.Now==Phase::Listen)
        {
            assert(!N && Track==Bed);
            for (int I:{0,1,2})
            {
                const int Edges[]={0,1500,2200,4000};
                const int Start=Edges[I],End=Edges[I+1];
                std::printf("%s,%d,%d,%d,%d,,,%d,%d,%d,%d,%.2f,%.2f,0.000\n",
                    Scene,V.Recorded,V.Engineer,V.Caught,V.Pick,Start,End,High,HighMix,
                    Rms(Bed,0,Start,End),Rms(Bed,1,Start,End));
            }
            ++Silent;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=First+Slot;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            assert(!W.Silent);
            ++Lines;--N;
            std::printf("%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Recorded,V.Engineer,V.Caught,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==54 && Silent==4 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Replies();
    Signals();
    Windows();
}
