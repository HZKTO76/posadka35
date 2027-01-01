// №85. ./GraceSound > grace-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "../Source/Posadka35/PosadkaGraceStage.h"
#include "GraceTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaGrace;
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


// При нажатии меняется только дорожка привода. Проверяем её замену
// с тем же затуханием, что у PlayChapterSignal.
void Cues(bool Print)
{
    Take V;
    V.Pick=1;V.Signal=3;V.Cut(Phase::Listen);
    const auto Bed=Foley::Sound(V);
    const auto Key=Foley::Click();
    const auto& Fast=Foley::Reels(1);
    const auto& Early=Foley::Reels(2);
    assert(Bed.size()==5400*96 && Bed==Foley::Sound(V));
    assert(Fast.size()==Bed.size() && Early.size()==Bed.size());
    assert(Fast!=Early);
    for (int Pick:{1,2})
    {
        Take Deck;
        Deck.Cut(Phase::Listen);Deck.Pick=Pick;
        const auto& Samples=Foley::Reels(Pick);
        Audio Plain(Samples.size());
        Foley::Detail::Drive(Plain,5400,true,Deck.First()+.25);
        const int At=Pick==1 ? 3550:3100;
        assert(std::equal(Samples.begin(),Samples.begin()+At*96,Plain.begin()));
        assert(std::equal(Samples.begin()+(At+326)*96,Samples.end(),Plain.begin()+(At+326)*96));
        for (int I:{Supply,Takeup}) for (int Stamp:{0,At,At+250,5100})
        {
            Deck.T=Stamp*.001;
            const double Length=(Deck.First()+.25-Deck.T)*19.05;
            const double Angle=Turn(Deck,I)*Foley::Detail::Tau/360.;
            assert(std::abs(Angle*(I==Supply ? SupplyRadius:TakeupRadius)-Length)<1.e-9);
        }
    }
    assert(Peak(Key)>1500 && Peak(Key)<16000 && Key.size()==96*490);
    assert(!Rms(Key,0,0,6) && !Rms(Key,1,481,490));
    auto On=Bed,Stop=Bed;
    for (int I=0;I<int(Bed.size());++I)
    {
        const int K=I-3800*96;
        On[I]=Foley::Detail::MixPcm(On[I],Fast[I]);
        Stop[I]=Foley::Detail::MixPcm(Stop[I],std::clamp((768-K)/768.,0.,1.)*Fast[I]);
        if (K>=0 && K<int(Key.size())) Stop[I]=Foley::Detail::MixPcm(Stop[I],Key[K]);
    }
    assert(Peak(Stop)<15000 && Stop!=On);
    assert(std::equal(On.begin(),On.begin()+3800*96,Stop.begin()));
    assert(std::equal(Bed.begin()+4290*96,Bed.end(),Stop.begin()+4290*96));
    if (Print) std::puts("source,phase,start_ms,span_ms,base_l,base_r,mix_l,mix_r");
    const auto Measure=[&](const char* Name,const char* PhaseName,int Start,int Span,
                           const Audio& Off,const Audio& Track)
    {
        const double A=Rms(Off,0,Start,Start+Span),B=Rms(Off,1,Start,Start+Span);
        const double L=Rms(Track,0,Start,Start+Span),R=Rms(Track,1,Start,Start+Span);
        if (Print) std::printf("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f\n",Name,PhaseName,Start,Span,A,B,L,R);
        assert(A!=L && B!=R);
    };
    Take Door;
    Door.Cut(Phase::Entry);
    const auto Arrival=Foley::Sound(Door);
    const auto Before=Foley::Detail::Penthouse(18000,85+31*int(Phase::Entry));
    const auto& Bell=PosadkaPenthouse::Chime::Bell();
    const int First=Foley::ChimeMs;
    for (int At:PosadkaPenthouse::Chime::Chimes)
    {
        Measure("clock","Entry",First+At,72,Before,Arrival);
        assert(Rms(Arrival,1,First+At,First+At+72)>1.6*Rms(Before,1,First+At,First+At+72));
    }
    for (size_t I=0;I<Bell.size();++I)
    {
        const auto Index=First*96+I;
        assert(Arrival.at(Index)==Foley::Detail::MixPcm(Before.at(Index),.41*Bell[I]));
    }
    Measure("splice_2","Listen",3100,88,Fast,Early);
    Measure("splice_1","Listen",3550,88,Early,Fast);
    assert(Rms(Early,1,3100,3188)>Rms(Fast,1,3100,3188)*1.15);
    assert(Rms(Fast,1,3550,3638)>Rms(Early,1,3550,3638)*1.15);
    Measure("key","Listen",3806,36,On,Stop);
    Measure("brake","Listen",3856,167,On,Stop);
    Measure("idle","Listen",4290,783,On,Stop);
    assert(Rms(On,1,4290,5073)>Rms(Stop,1,4290,5073)*1.5);

    for (int Hz:{30,60,120}) for (int Pick:{1,2})
    for (int Press:{2700,2900,3100,3400,3600,3800,4100,4200})
    {
        V.Pick=Pick;V.Matched=false;V.Cut(Phase::Listen);
        const bool Accepted=Press>=2900 && Press<4200;
        const bool Correct=Pick==1 ? Press>=3550 && Press<4050:Press>=3100 && Press<3600;
        for (int Tick=0;Tick<54*Hz/10;++Tick)
        {
            assert(!V.Audible() && V.Now==Phase::Listen);
            const bool E=Tick==Press*Hz/1000;
            V.Advance(1./Hz,0,E);
            if (E)
            {
                assert(Bed==Foley::Sound(V));
                assert((V.Hit>=0.)==Accepted && V.Matched==Correct);
                if (Accepted) assert(std::lround(V.Hit*48000.)==Press*48);
            }
        }
        assert(V.Now==Phase::After && V.Matched==Correct);
    }
    V.Matched=false;V.Cut(Phase::After);
    const auto Empty=Foley::Sound(V);
    V.Matched=true;
    const auto Replay=Foley::Sound(V);
    Measure("playback","After",18,2860,Empty,Replay);
    Measure("release","After",3083,130,Empty,Replay);
    assert(std::equal(Empty.begin()+3337*96,Empty.end(),Replay.begin()+3337*96));
    const auto Room=Foley::Detail::Penthouse(18000,85+31*int(Phase::After));
    Measure("ceiling","After",14721,72,Room,Replay);
    assert(Rms(Replay,0,14721,14793)>Rms(Room,0,14721,14793)*1.5);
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
    const bool Play=Dialogue::Recorded(L.Part);
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Role==Voice::Utug ? 66:Play ? 54:Role==Voice::Gosha ? 43:55,
        Role==Voice::Utug ? 54:Play ? 61:Role==Voice::Gosha ? 66:64};
    Audio Direct(Slot*96),Solo(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0},Data.data(),Data.size()));
    if (Role==Voice::Gosha)
    {
        Audio Speaker(Slot*96);
        assert(PosadkaOpenAir::Dialogue::Transmit(Speaker,Mic,Data.data(),Data.size(),PosadkaOpenAir::Dialogue::Link::Phone));
        assert(Solo!=Direct && Speaker!=Solo);
        if (Play) assert(Rms(Solo,1,0,Slot)<Rms(Direct,1,0,Slot));
    }
    else assert(Solo==Direct);
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600.);
    assert((A>B)==(Role==Voice::Utug));
    assert((B>1.45*A)==(Role==Voice::Gosha && !Play));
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
    int Lines=0,Host=0,Recorded=0;
    // Проверить знак резкого фронта после фильтра катушечника при пиковом уровне.
    for (int Sign:{-1,1})
    {
        auto Step=Probe(Slot);
        for (int I=0;I<4800;++I)
        {
            const auto Sample=uint16_t(Sign*(I<2400 ? -26000:26000));
            Step[2*I]=uint8_t(Sample);Step[2*I+1]=uint8_t(Sample>>8);
        }
        Audio Test(96*Slot);
        assert(Dialogue::Overlay(Test,{{Voice::Gosha,"m85_tape","edge"},0},Step.data(),Step.size()));
        for (int I=2405;I<2413;++I) assert(Sign*Test[4*I]>0);
    }
    const auto Data=Probe(Slot);
    std::puts("phase,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,tape");
    GraceTakes([&](const char* Scene,const Take& V,const auto&)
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
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],Dialogue::Recorded(W));
            ++Lines;Host+=W.Actor==Voice::Gosha;Recorded+=Dialogue::Recorded(W);
        }
    });
    assert(Lines==152 && Host==60 && Recorded==8 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
