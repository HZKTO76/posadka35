// №89. ./LandingSound > landing-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "LandingTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaLanding;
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


// Отдельно проверяем разницу с той же водой без разовых событий.
// Панорама спасательного круга меняется вместе с целью броска.
Audio Delta(const Audio& A,const Audio& B)
{
    assert(A.size()==B.size());
    auto D=A;
    for (size_t I=0;I<A.size();++I) D[I]=int16_t(A[I]-B[I]);
    return D;
}

void Cues(bool Print)
{
    static_assert(Foley::BeatMs==3000 && Foley::WashMs==6000);
    const auto Report=[&](const char* Name,const Audio& A,int From,int Span)
    {
        int High=0;
        for (int I=96*From;I<96*(From+Span);++I) High=std::max(High,std::abs(int(A.at(I))));
        assert(High>150 && High<19000);
        if (Print) std::printf("%s,%d,%d,%d,%.2f,%.2f\n",Name,From,Span,High,
            Rms(A,0,From,From+Span),Rms(A,1,From,From+Span));
    };
    if (Print) std::puts("source,start_ms,span_ms,peak_pcm,rms_l,rms_r");
    Take V;
    V.Signal=3;
    V.Cut(Phase::Trail);
    const auto River=Foley::Sound(V);
    Report("river",River,0,6000);
    V.Cut(Phase::Found);
    const auto Deck=Delta(Foley::Sound(V),Foley::Detail::River(12000,0.,false));
    Report("load",Deck,2470,153);
    Report("break",Deck,5440,256);
    Report("fall",Deck,5900,688);
    assert(Rms(Deck,1,5440,5510)>2.*Rms(Deck,1,5130,5200));
    assert(Rms(Deck,1,5900,6060)>Rms(Deck,0,5900,6060));
    V.Cut(Phase::Distress);
    const auto Call=Foley::Sound(V);
    const auto Radio=Delta(Call,Foley::Detail::River(9000,0.,false));
    Report("radio",Radio,3006,151);
    V.Crew=true;
    const auto Boat=Delta(Foley::Sound(V),Call);
    Report("boat",Boat,0,6000);
    assert(Rms(Boat,1,0,6000)>Rms(Boat,0,0,6000)*1.32);
    V.Crew=false;
    V.Cut(Phase::Aim);
    V.Pick=3;
    const auto Aim=Delta(Foley::Sound(V),River);
    Report("aim_1",Aim,1180,640);
    Report("aim_2",Aim,4180,640);
    for (int Ch:{0,1}) assert(!Rms(Aim,Ch,0,1180) && !Rms(Aim,Ch,1820,4180) && !Rms(Aim,Ch,4820,6000));
    V.Cut(Phase::Pull);
    const auto Current=Foley::Detail::River(15000,0.,false);
    const auto Both=Delta(Foley::Sound(V),Current);
    V.Signal=1;
    const auto Plain=Delta(Foley::Sound(V),Current);
    const auto Whistle=Delta(Both,Plain);
    V.Pick=1;
    const auto Man=Delta(Foley::Sound(V),Current);
    V.Pick=2;
    const auto Dog=Delta(Foley::Sound(V),Current);
    Report("release",Man,480,220);
    Report("ring_skipper",Man,1360,268);
    Report("ring_rocco",Dog,1360,268);
    Report("catch",Plain,2180,198);
    Report("line",Plain,2550,5050);
    Report("whistle_1",Whistle,1720,275);
    Report("whistle_2",Whistle,2220,275);
    Report("ladder",Man,8200,251);
    Report("paws_first",Dog,8650,139);
    Report("paws_last",Dog,10439,139);
    Report("deck",Man,10800,182);
    Audio Pair(Whistle.size());
    for (int Index:{1,2})
    {
        const auto W=PosadkaRocco::Foley::Response(3,Index);
        std::copy(W.begin(),W.end(),Pair.begin()+(Index==1 ? 1720:2220)*96);
    }
    assert(Whistle==Pair);
    assert(Rms(Man,0,1360,1628)>Rms(Man,1,1360,1628)*1.24);
    assert(Rms(Dog,1,1360,1628)>Rms(Dog,0,1360,1628)*1.30);
    for (int I=8000*96;I<int(Plain.size());++I) assert(Plain[I]==Man[I]+Dog[I]);
    for (int Ch:{0,1})
    {
        assert(!Rms(Dog,Ch,7600,8650) && !Rms(Dog,Ch,10780,15000));
        assert(!Rms(Man,Ch,7600,8200) && !Rms(Man,Ch,11100,15000));
    }
    V.Crew=true;
    V.Cut(Phase::Review);
    assert(Foley::Sound(V)==River);
    for (int Hz:{30,60,120})
    {
        V={};V.Signal=3;V.Pick=3;V.Cut(Phase::Aim);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Aim && V.Hint>0.);
        for (int I=1;I<6*Hz;++I) V.Advance(1./Hz,0,false);
        assert(V.WashCycle()==1 && V.Now==Phase::Aim);
        const auto Next=Foley::Sound(V);
        assert(Next.size()==River.size() && Next!=River);
        for (int Ch:{0,1}) assert(!Rms(Next,Ch,0,3) && !Rms(Next,Ch,5997,6000));
        for (int I=0;I<Hz*3/2;++I) V.Advance(1./Hz,0,false);
        assert(V.Window());
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Pull && V.Audible());
        assert(Delta(Foley::Sound(V),Foley::Detail::River(15000,V.Clock,false))==Both);
    }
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
        assert(!Dialogue::Overlay(Out,{L.Part,Start,L.Scene},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0,L.Scene},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0,L.Scene},Data.data(),Data.size()));
    assert(Out==Bed);
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Сравниваем с эталоном общего микшера, прямым звуком и рацией.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto Role=L.Part.Actor;
    const bool Live=L.Scene!=Phase::Distress || Role!=Voice::Utug;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Role==Voice::Tsarev ? 65:52,Role==Voice::Tsarev ? 57:64};
    Audio Direct(Slot*96),Solo(Slot*96),Remote(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0,L.Scene},Data.data(),Data.size()));
    using Link=PosadkaOpenAir::Dialogue::Link;
    const auto Via=Link::HandsFree;
    assert(PosadkaOpenAir::Dialogue::Transmit(Remote,Mic,Data.data(),Data.size(),Via));
    assert((Solo==Remote)==!Live && (Solo==Direct)==Live);
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A>B)==(Role==Voice::Tsarev));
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
    int Lines=0,Radio=0,Direct=0;
    const auto Data=Probe(Slot);
    std::puts("phase,witness84,signal87,crew88,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,source");
    LandingTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) return;
        const int High=Peak(Bed);
        assert(High>90 && High<13500);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[5]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int SlotIndex=L.StartMs/Slot;
            assert(L.Scene==V.Now && SlotIndex==N && L.StartMs%Slot==0 && N<V.Parts());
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
            const auto Source=Dialogue::Source(V.Now,W.Actor);
            const std::string_view Via=Source;
            std::printf("%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%s\n",
                Scene,V.Witness,V.Signal,V.Crew,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],Source);
            ++Lines;Radio+=Via=="radio";Direct+=Via=="direct";
        }
    });
    assert(Lines==295 && Direct==272 && Radio==23 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
