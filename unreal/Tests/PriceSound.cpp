// №84. ./PriceSound > price-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "PriceTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaPrice;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
constexpr int Slot=Dialogue::Limit;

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


// Управляющий канал не переигрывает вызов. Сверяем базовые отсчёты,
// а затем добавляем только то, что приходит с отдельного нажатия E.
void Cues(bool Print)
{
    Take V;
    V.Pick=1;V.Signal=2;V.Cut(Phase::Listen);
    const auto Bed=Foley::Sound(V);
    const auto Line=Foley::Click();
    assert(Bed.size()==5400*96 && Bed==Foley::Sound(V));
    assert(Peak(Line)>1500 && Peak(Line)<16000 && Line.size()==96*1040);
    assert(!Rms(Line,0,0,6) && !Rms(Line,1,1031,1040));
    const auto Room=Foley::Detail::Room(5400,83+19*int(V.Now),true);
    const auto& Bell=Foley::Detail::Buzzer();
    for (int I=0;I<5400*96;++I)
    {
        const int Local=I-(I<3450*96 ? 1050:3450)*96;
        assert(Bed[I]-Room[I]==(Local>=0 && Local<int(Bell.size()) ? Bell[Local]:0));
    }
    auto Track=Bed;
    for (size_t I=0;I<Line.size();++I)
    {
        auto& S=Track.at(3600*96+I);
        S=Foley::Detail::MixPcm(S,Line[I]);
    }
    assert(Peak(Track)<15000 && Track!=Bed);
    assert(std::equal(Bed.begin(),Bed.begin()+3600*96,Track.begin()));
    assert(std::equal(Bed.begin()+4640*96,Bed.end(),Track.begin()+4640*96));
    if (Print) std::puts("source,phase,start_ms,span_ms,bed_l,bed_r,mix_l,mix_r");
    const auto Measure=[&](const char* Name,const char* PhaseName,int Start,int Span,
                           const Audio& Off,const Audio& On)
    {
        const double A=Rms(Off,0,Start,Start+Span),B=Rms(Off,1,Start,Start+Span);
        const double L=Rms(On,0,Start,Start+Span),R=Rms(On,1,Start,Start+Span);
        if (Print) std::printf("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f\n",Name,PhaseName,Start,Span,A,B,L,R);
        if (Off==On) assert(B>A && B>500.);
        else assert(A!=L && B!=R);
    };
    Measure("buzzer_1","Listen",1050,156,Bed,Bed);
    Measure("buzzer_2","Listen",3450,156,Bed,Bed);
    Measure("key","Listen",3606,43,Bed,Track);
    Measure("relay","Listen",3661,71,Bed,Track);
    Measure("wire","Listen",4036,441,Bed,Track);
    assert(Rms(Track,1,4036,4477)>Rms(Bed,1,4036,4477)*1.22);
    for (int Hz:{30,60,120})
    for (int Press:{1000,3200,3600,4100})
    {
        V.Matched=false;V.Cut(Phase::Listen);
        for (int Tick=0;Tick<54*Hz/10;++Tick)
        {
            assert(!V.Audible() && V.Now==Phase::Listen);
            const bool E=Tick==Press*Hz/1000;
            V.Advance(1./Hz,0,E);
            if (E) assert(Bed==Foley::Sound(V));
            if (E && Press==3600) assert(V.Matched && std::lround(V.Hit*48000.)==3600*48);
        }
        assert(V.Now==Phase::After && V.Matched==(Press==3600));
    }
    V.Cut(Phase::Source);
    const auto Record=Foley::Sound(V);
    V.Pick=2;
    const auto Away=Foley::Sound(V);
    Measure("record_on","Source",474,71,Away,Record);
    Measure("exit","Source",8728,78,Away,Record);
    assert(Rms(Away,0,8728,8806)>Rms(Record,0,8728,8806)*2.);
    V.Cut(Phase::After);
    const auto QuietRoom=Foley::Sound(V);
    V.Matched=true;
    const auto Open=Foley::Sound(V);
    V.Pick=1;
    const auto Stop=Foley::Sound(V);
    Measure("promise","After",12000,3000,QuietRoom,Open);
    Measure("record_off","After",17640,71,Open,Stop);
    assert(Rms(Open,1,12000,15000)>Rms(QuietRoom,1,12000,15000)*1.2);
    assert(Rms(Stop,0,17640,17711)>Rms(Open,0,17640,17711)*2.);
}
Tape Probe(int Length)
{
    Tape Data(48*Length);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Y=uint16_t(std::lround(11900.*std::sin(PosadkaCafe::WindowSound::Tau*701.*double(I)/48000.)));
        Data[I]=uint8_t(Y);Data[I+1]=uint8_t(Y>>8);
    }
    return Data;
}

void Invalid(const Audio& Bed,const Dialogue::Line& L)
{
    auto Out=Bed;
    const auto Check=[&](const Tape& Data)
    {
        assert(!Dialogue::Overlay(Out,L,Data.data(),Data.size()) && Out==Bed);
    };
    Check({});Check(Probe(99));Check(Probe(Slot+1));Check(Tape(4800));
    auto Data=Probe(100);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Slot+1,int(Bed.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0},Data.data(),Data.size()));
    assert(Out==Bed);
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Сравниваем с эталоном общего микшера и отдельным телефонным каналом.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto Role=L.Part.Actor;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Role==Voice::Utug ? 66:Role==Voice::Batya ? 58:Role==Voice::Gosha ? 43:55,
        Role==Voice::Utug ? 54:Role==Voice::Batya ? 58:Role==Voice::Gosha ? 66:64};
    Audio Direct(Slot*96),Solo(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0},Data.data(),Data.size()));
    if (Role==Voice::Gosha || Role==Voice::Batya)
    {
        Audio Speaker(Slot*96);
        assert(PosadkaOpenAir::Dialogue::Transmit(Speaker,Mic,Data.data(),Data.size(),PosadkaOpenAir::Dialogue::Link::Phone));
        assert(Solo!=Direct && Speaker!=Solo);
        if (Role==Voice::Batya) assert(Rms(Solo,1,0,Slot)<Rms(Direct,1,0,Slot));
    }
    else assert(Solo==Direct);
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600.);
    assert((A>B)==(Role==Voice::Utug) && (A==B)==(Role==Voice::Batya));
    assert((B>1.45*A)==(Role==Voice::Gosha));
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        const double Y=double(Out[N])-Solo[N-I];
        Residual+=Y*Y;
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Slots()
{
    std::set<std::string_view> Seen;
    int Lines=0,Door=0;
    // Проверить знак резкого фронта после фильтра стекла при пиковом уровне.
    for (int Sign:{-1,1})
    {
        auto Step=Probe(Slot);
        for (int I=0;I<4800;++I)
        {
            const auto Sample=uint16_t(Sign*(I<2400 ? -26000:26000));
            Step[2*I]=uint8_t(Sample);Step[2*I+1]=uint8_t(Sample>>8);
        }
        Audio Test(96*Slot);
        assert(Dialogue::Overlay(Test,{{Voice::Batya,"edge","edge"},0},Step.data(),Step.size()));
        for (int I=2405;I<2413;++I) assert(Sign*Test[4*I]>0);
    }
    const auto Data=Probe(Slot);
    std::puts("phase,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,door");
    PriceTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) return;
        const int High=Peak(Bed);
        assert(High>90 && High<13500);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[6]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int SlotIndex=L.StartMs/Slot;
            assert(SlotIndex==N && L.StartMs%Slot==0 && N<V.Parts());
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[SlotIndex]=CheckMix(Copy,Out,L,Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000 && N==V.Parts());
        for (int I=0;I<N;++I)
        {
            const auto W=V.Say(I);
            const int Start=I*Slot,End=Start+Slot;
            assert(!W.Silent);
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%d\n",
                Scene,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],W.Actor==Voice::Gosha);
            ++Lines;Door+=W.Actor==Voice::Gosha;
        }
    });
    assert(Lines==114 && Door==24 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
