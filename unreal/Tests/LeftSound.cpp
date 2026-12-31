// №68. ./LeftSound [r02.mp3] > left-sound.csv. Собирать с PosadkaMaster.cpp.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
#include "LeftTakes.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaLeft;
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
    Take V;V.Pick=1;V.Cut(Phase::Reply);
    const auto RoofTrack=Foley::Sound(V);
    assert(V.Say().Silent && std::string_view(V.Say().Text)==Roof.Text);
    assert(Rms(RoofTrack,0,9,61)>2.*Rms(RoofTrack,0,248,300));
    // Два удара точно в первом немом окне. Резонанс крыши не переходит в речь.
    for (int At:{400,1200})
    {
        const double Hit=Rms(RoofTrack,0,At,At+52);
        assert(Hit>Rms(RoofTrack,1,At,At+52));
        assert(Hit>4.*Rms(RoofTrack,0,At-91,At));
        assert(Hit>4.*Rms(RoofTrack,0,At+264,At+338));
    }
    V.Pick=2;
    const auto Phone=Foley::Sound(V);
    assert(!V.Say().Silent && V.Say().Actor==Voice::Utug);
    assert(Rms(Phone,0,1200,1252)<.2*Rms(RoofTrack,0,1200,1252));
    V.Pick=3;V.Cut(Phase::Verse);V.Bell=true;
    const auto Chimes=Foley::Sound(V);
    V.Bell=false;V.Gate=true;
    const auto Gate=Foley::Sound(V);
    assert(std::equal(Chimes.begin(),Chimes.begin()+2*Slot*96,Gate.begin()));
    for (const auto* TakeAudio:{&Chimes,&Gate})
        assert(Rms(*TakeAudio,0,5200,5480)>Rms(*TakeAudio,1,5200,5480));
    assert(Rms(Gate,0,6000,6050)>4.*Rms(Chimes,0,6000,6050));
    V.Cut(Phase::Beat);
    auto Cue=Foley::Sound(V);
    assert(Cue.size()==Slot*96 && Rms(Cue,0,1600,1650)>6.*Rms(Cue,0,1500,1550));
    for (int Hz:{30,60,120})
    {
        V.Cut(Phase::Beat);
        for (int I=0;I<Slot*Hz/1000;++I)
        {
            if (I*1000==1600*Hz) assert(V.Window());
            V.Advance(1./Hz,0,false);
        }
        assert(V.Missed && V.T==0. && V.Now==Phase::Beat && Cue==Foley::Sound(V));
    }
}

// Сверяем тип связи и панораму по исходному моно, вычитаем голос из
// результата для измерения приглушения шума и мастера в речевом окне.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    using namespace PosadkaOpenAir::Dialogue;
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto& W=L.Part;
    const bool Local=W.Actor==PosadkaLeft::Voice::Tsarev;
    const bool Feed=std::string_view(W.Id).starts_with("m67_");
    Audio Solo(Bed.size()),WithRoom=Bed;
    const PosadkaConvoy::Dialogue::Line Mic{{},W.Id,PosadkaLeft::Dialogue::Actor(W.Actor),
        W.Text,L.StartMs,Slot,Local ? 61:Feed ? 66:48,Local ? 59:Feed ? 42:64};
    for (auto* Track:{&Solo,&WithRoom})
    {
        if (Local) assert(PosadkaConvoy::Dialogue::Mix(*Track,Mic,Data.data(),Data.size()));
        else assert(Transmit(*Track,Mic,Data.data(),Data.size(),Feed ? Link::Monitor:Link::Phone));
    }
    assert(WithRoom==Out);
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (A>B)==(Local || Feed));
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        Residual+=std::pow(double(Out[N])-Solo[N],2);
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Windows(const PosadkaSound::Master* Master)
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0,Music=0;
    std::puts("phase,result,input,pick,bell,gate,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,music");
    LeftTakes([&](const char* Scene,const Take& V)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V,Master);
        const bool HasMusic=Master && V.Pick!=2 && (V.Now==Phase::Beat || V.Now==Phase::Verse);
        if (HasMusic) ++Music;
        assert((Foley::Sound(V)!=Bed)==HasMusic);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,Master,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[4]{};
        int N=0;
        const auto Track=Dialogue::Render(V,Master,[&](Audio& Out,const Dialogue::Line& L)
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
            const int First=I*Slot,End=First+Slot;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
                if (V.Now!=Phase::Beat) ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%d\n",
                Scene,V.Result,V.Playing,V.Pick,V.Bell,V.Gate,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I],HasMusic);
        }
        assert(!N);
    });
    assert(Lines==51 && Silent==5 && Seen.size()==std::size(Sheet)+5 && Music==(Master ? 6:0));
}
}
int main(int argc,char** argv)
{
    if (argc!=1 && argc!=2) return 2;
    PosadkaSound::Master Master;
    if (argc==2)
    {
        std::ifstream File(argv[1],std::ios::binary);
        const Tape Bytes{std::istreambuf_iterator<char>(File),{}};
        assert(File && Bytes.size()==PosadkaSound::Master::Bytes &&
               Master.Load(Bytes.data(),int(Bytes.size())) && Master.Ready());
    }
    Signals();
    Windows(argc==2 ? &Master:nullptr);
}
