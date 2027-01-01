// №87. ./RoccoSound > rocco-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "RoccoTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaRocco;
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


// Шум стадиона между залпами не меняется. Слышимы только те сигналы,
// для которых игра действительно зарегистрировала нажатие.
void Cues(bool Print)
{
    Take V;
    V.Signal=7;V.Pick=3;V.Cut(Phase::Listen);
    const auto Bed=Foley::Sound(V);
    const auto Sky=PosadkaOpenAir::Foley::Detail::Rows(PosadkaOpenAir::Phase::Entrance,6000);
    assert(Bed.size()==6000*96 && Bed==Foley::Sound(V));
    assert(Peak(Bed)>4000 && Peak(Bed)<18000);
    assert(std::equal(Bed.begin()+2100*96,Bed.begin()+4800*96,Sky.begin()+2100*96));
    assert(Foley::Response(1,2).empty() && Foley::Response(2,2).empty());
    assert(Foley::Response(0,1).empty() && Foley::Response(3,0).empty() && Foley::Response(3,3).empty());
    if (Print) std::puts("source,phase,start_ms,span_ms,base_l,base_r,mix_l,mix_r");
    const auto Measure=[&](const char* Name,const char* PhaseName,int Start,int Span,
                           const Audio& Off,const Audio& Track)
    {
        const double A=Rms(Off,0,Start,Start+Span),B=Rms(Off,1,Start,Start+Span);
        const double L=Rms(Track,0,Start,Start+Span),R=Rms(Track,1,Start,Start+Span);
        if (Print) std::printf("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f\n",Name,PhaseName,Start,Span,A,B,L,R);
        assert(A!=L && B!=R);
    };
    int I=0;
    for (int Start:{200,1280,4800})
    {
        assert(Foley::BurstMs[I]==Start);
        Measure(I==0 ? "burst_1":I==1 ? "burst_2":"burst_3","Listen",Start,84,Sky,Bed);
        assert(Rms(Bed,0,Start,Start+84)>Rms(Sky,0,Start,Start+84)*3.);
        ++I;
    }
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        Audio Out=Bed;
        for (int N=1;N<=(Pick==3 ? 2:1);++N)
        {
            const auto Key=Foley::Response(Pick,N);
            const int Start=N==1 ? 2600:3700;
            assert(Peak(Key)>950 && Peak(Key)<9000);
            assert(Key.size()==size_t(Pick==3 ? 275:534)*96);
            assert(!Rms(Key,0,0,3) && !Rms(Key,1,int(Key.size()/96)-10,int(Key.size()/96)));
            for (size_t J=0;J<Key.size();++J)
            {
                auto& S=Out[Start*96+J];
                S=Foley::Detail::MixPcm(S,Key[J]);
            }
            Measure(Pick==1 ? "tape":Pick==2 ? "clip":N==1 ? "whistle_1":"whistle_2",
                "Listen",Start,168,Bed,Out);
            assert(Rms(Out,1,Start,Start+168)>Rms(Bed,1,Start,Start+168)*1.6);
        }
        assert(Peak(Out)<18000);
        assert(std::equal(Out.begin(),Out.begin()+2600*96,Bed.begin()));
        assert(std::equal(Out.begin()+4100*96,Out.end(),Bed.begin()+4100*96));
        for (int Hz:{30,60,120}) for (int Press:{2100,2200,2600,2900,3000})
        for (int Second:{3200,3300,3700,4000,4100})
        {
            V.Cut(Phase::Listen);
            const bool First=Press>=2200 && Press<3000;
            const bool Pair=First && Pick==3 && Second>=3300 && Second<4100;
            for (int Tick=0;Tick<6*Hz;++Tick)
            {
                assert(!V.Audible() && V.Now==Phase::Listen);
                const bool E=Tick==Press*Hz/1000 || (Pick==3 && Tick==Second*Hz/1000);
                V.Advance(1./Hz,0,E);
                if (Tick==Press*Hz/1000)
                {
                    assert((V.Hit>=0.)==First && V.Again()==(Pick==3 && First));
                    if (First) assert(std::lround(V.Hit*48000.)==Press*48);
                }
                if (Tick==Second*Hz/1000)
                {
                    assert((V.Second>=0.)==Pair);
                    if (Pair) assert(std::lround(V.Second*48000.)==Second*48);
                }
            }
            assert(V.Now==Phase::After && V.Matched==(Pick==3 ? Pair:First));
        }
    }
    V.Cut(Phase::Listen);
    assert(Bed==Foley::Sound(V));
    V.Advance(.01,0,false);
    V.T=2.6;V.Advance(.01,0,true);
    V.T=4.1;V.Advance(.01,0,false,true);
    assert(V.Retried && V.Hit<0. && V.Second<0. && Bed==Foley::Sound(V));
    V.Cut(Phase::After);
    const auto Miss=Foley::Sound(V);
    V.Matched=true;
    const auto Won=Foley::Sound(V);
    Measure("seat","After",4157,122,Miss,Won);
    Measure("steps","After",904,290,Won,Miss);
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
    const bool Live=Role==Voice::Utug,Demo=std::string_view(L.Part.Id)=="m87_demo";
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Live ? 66:Demo ? 62:50,Live ? 54:Demo ? 51:61};
    Audio Direct(Slot*96),Solo(Slot*96),Remote(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0},Data.data(),Data.size()));
    using Link=PosadkaOpenAir::Dialogue::Link;
    const auto Via=Demo ? Link::Playback:Role==Voice::Roma ? Link::HandsFree:Link::Phone;
    assert(PosadkaOpenAir::Dialogue::Transmit(Remote,Mic,Data.data(),Data.size(),Via));
    assert((Solo==Remote)==!Live && (Solo==Direct)==Live);
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A>B)==(Live || Demo));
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
    int Lines=0,Demo=0,Phone=0,HandsFree=0;
    const auto Data=Probe(Slot);
    std::puts("phase,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,source");
    RoccoTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) return;
        const int High=Peak(Bed);
        assert(High>90 && High<13500);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[4]{};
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
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%s\n",
                Scene,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],Dialogue::Demo(W) ? "playback":
                W.Actor==Voice::Roma ? "handsfree":W.Actor==Voice::Tsarev ? "phone":"direct");
            ++Lines;Demo+=Dialogue::Demo(W);HandsFree+=W.Actor==Voice::Roma;
            Phone+=W.Actor==Voice::Tsarev && !Dialogue::Demo(W);
        }
    });
    assert(Lines==189 && Demo==6 && Phone==81 && HandsFree==6 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
