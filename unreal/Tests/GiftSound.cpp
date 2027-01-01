// №82. ./GiftSound > gift-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "GiftTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaGift;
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


// За дверью играет тот же ключ, что на пленке №77. Сверяем оригинал с
// обеими слышимыми в финальном миксе атаками и их отскоками.
double Match(const Audio& Ref,const Audio& Track,int RefMs,int AtMs,int Span)
{
    double AA=0.,AB=0.,BB=0.;
    for (int I=0;I<Span*48;++I)
    {
        const double A=Ref.at(RefMs*96+I*2+1),B=Track.at(AtMs*96+I*2+1);
        AA+=A*A;AB+=A*B;BB+=B*B;
    }
    return AB/std::sqrt(AA*BB);
}

void Cues(bool Print)
{
    Take V;
    V.Tape=true;V.Pick=3;V.Cut(Phase::Listen);
    const auto Bed=Foley::Sound(V);
    const auto Button=Foley::Click();
    assert(Peak(Button)>1400 && Peak(Button)<8000 && Button.size()==96*145);
    assert(Bed.size()==5400*96 && Bed==Foley::Sound(V));
    Audio Key(96*512);
    PosadkaLot::Foley::Key(Key,0);
    Audio Laugh(96*PosadkaCinema::Foley::PlayMs);
    PosadkaCinema::Foley::Detail::Chuckle(Laugh);
    const auto Wind=Foley::Detail::Outside(5400,int(V.Now)*574061);
    Audio Loop(Bed.size());
    for (size_t I=0;I<Bed.size();++I) Loop[I]=int16_t(Bed[I]-Wind[I]);
    assert(std::equal(Loop.begin()+300*96,Loop.begin()+2300*96,Loop.begin()+2700*96));
    assert(!std::equal(Bed.begin()+300*96,Bed.begin()+2300*96,Bed.begin()+2700*96));
    if (Print) std::puts("source,listen_ms,span_ms,correlation_right,rms_reference,rms_right");
    for (int At:{1400,3800})
    {
        const auto Compare=[&](const char* Name,const Audio& Ref,int RefMs,int Start,int Span)
        {
            const auto Score=Match(Ref,Bed,RefMs,Start,Span);
            if (Print) std::printf("%s,%d,%d,%.4f,%.2f,%.2f\n",Name,Start,Span,Score,
                Rms(Ref,1,RefMs,RefMs+Span),Rms(Bed,1,Start,Start+Span));
            assert(Score>.75 && Score>Match(Ref,Bed,RefMs,Start+1,Span));
        };
        Compare("m64_breath",Laugh,PosadkaCinema::Foley::LaughMs,At-590,578);
        Compare("m77_key",Key,0,At,68);
        Compare("m77_rebound",Key,173,At+173,94);
        assert(Rms(Bed,1,At-1030,At-796)>460.);
    }
    for (int Hz:{30,60,120})
    {
        V.Matched=false;V.Cut(Phase::Listen);
        for (int Tick=0;Tick<54*Hz/10;++Tick)
        {
            assert(!V.Audible() && V.Now==Phase::Listen);
            const bool E=Tick==38*Hz/10;
            V.Advance(1./Hz,0,E);
            if (E) assert(V.Matched && std::lround(V.Hit*48000.)==3800*48 && Bed==Foley::Sound(V));
        }
        assert(V.Now==Phase::After && V.Matched);
    }
    V.Cut(Phase::Review);
    const auto Air=Foley::Sound(V);
    V.Advance(6.,0,false);
    assert(V.WashCycle()==1 && Air!=Foley::Sound(V));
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
    const bool Left=Role==Voice::Utug || Role==Voice::Roma;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Left ? 66:Role==Voice::Batya ? 44:55,Left ? 54:64};
    Audio Direct(Slot*96),Solo(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0},Data.data(),Data.size()));
    if (Role==Voice::Roma || Role==Voice::Batya)
    {
        Audio Speaker(Slot*96);
        assert(PosadkaOpenAir::Dialogue::Transmit(Speaker,Mic,Data.data(),Data.size(),PosadkaOpenAir::Dialogue::Link::Phone));
        assert(Solo!=Direct && (Speaker==Solo)==(Role==Voice::Roma));
        if (Role==Voice::Batya) assert(Rms(Solo,1,0,Slot)<Rms(Direct,1,0,Slot));
    }
    else assert(Solo==Direct);
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A>B)==Left);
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
    int Lines=0,Phone=0;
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
    std::puts("phase,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,phone");
    GiftTakes([&](const char* Scene,const Take& V,const auto&)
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
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%d\n",
                Scene,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],W.Actor==Voice::Roma);
            ++Lines;Phone+=W.Actor==Voice::Roma;
        }
    });
    assert(Lines==68 && Phone==9 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
