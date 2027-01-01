// №86. ./RoofSound > roof-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "../Source/Posadka35/PosadkaRoofStage.h"
#include "RoofTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaRoof;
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


// На успешном E восьмимиллисекундное затухание очереди крышки
// оставляет ровно тот же ветер после короткого прижима.
void Cues(bool Print)
{
    Take V;
    V.Signal=1;V.Cut(Phase::Listen);
    const auto Bed=Foley::Sound(V);
    const auto Key=Foley::Click();
    const auto& Lid=Foley::Latch();
    assert(Bed.size()==5400*96 && Bed==Foley::Sound(V));
    assert(Lid.size()==Bed.size() && Key.size()==455*96);
    assert(Peak(Key)>900 && Peak(Key)<8000 && Peak(Lid)>3000 && Peak(Lid)<19000);
    assert(!Rms(Key,0,0,3) && !Rms(Key,1,394,455));
    assert(!Rms(Lid,0,0,3343) && !Rms(Lid,1,5011,5400));
    const auto Sky=Foley::Detail::Outside(5400,86+43*int(Phase::Listen));
    assert(std::equal(Bed.begin(),Bed.begin()+2450*96,Sky.begin()));
    assert(std::equal(Bed.begin()+4841*96,Bed.end(),Sky.begin()+4841*96));
    auto Miss=Bed,Hold=Bed;
    for (int I=0;I<int(Bed.size());++I)
    {
        const int K=I-3700*96;
        Miss[I]=Foley::Detail::MixPcm(Miss[I],Lid[I]);
        const double Gain=std::clamp((384-K/2)/384.,0.,1.);
        Hold[I]=Foley::Detail::MixPcm(Hold[I],Gain*Lid[I]);
        if (K>=0 && K<int(Key.size())) Hold[I]=Foley::Detail::MixPcm(Hold[I],Key[K]);
    }
    assert(Peak(Miss)<20000 && Peak(Hold)<18000);
    assert(std::equal(Miss.begin(),Miss.begin()+3700*96,Hold.begin()));
    assert(std::equal(Bed.begin()+4155*96,Bed.end(),Hold.begin()+4155*96));
    if (Print) std::puts("source,phase,start_ms,span_ms,base_l,base_r,mix_l,mix_r");
    const auto Measure=[&](const char* Name,const char* PhaseName,int Start,int Span,
                           const Audio& Off,const Audio& Track)
    {
        const double A=Rms(Off,0,Start,Start+Span),B=Rms(Off,1,Start,Start+Span);
        const double L=Rms(Track,0,Start,Start+Span),R=Rms(Track,1,Start,Start+Span);
        if (Print) std::printf("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f\n",Name,PhaseName,Start,Span,A,B,L,R);
        assert(A!=L && B!=R);
    };
    Measure("ramp","Listen",2780,500,Sky,Bed);
    Measure("flag","Listen",3300,125,Sky,Bed);
    Measure("hand","Listen",3745,55,Miss,Hold);
    Measure("seal","Listen",3840,39,Miss,Hold);
    Measure("strike","Listen",4250,84,Hold,Miss);
    Measure("rebound","Listen",4434,100,Hold,Miss);
    // Хлопок при промахе совпадает с закрытием и обратным ходом крышки.
    Take Check=V;
    Check.T=4.08;assert(Pitch(Check,PosadkaRoof::Lid)<-23.);
    Check.T=.001*Foley::StrikeMs;assert(std::abs(Pitch(Check,PosadkaRoof::Lid))<.001);
    Check.T=4.32;assert(Pitch(Check,PosadkaRoof::Lid)<-2.);
    Check.Hit=3.70;Check.Matched=true;
    Check.T=3.84;assert(KeyTravel(Check)>.99 && std::abs(Pitch(Check,PosadkaRoof::Lid))<.001);
    Check.T=4.32;assert(std::abs(Pitch(Check,PosadkaRoof::Lid))<.001);
    assert(Rms(Bed,1,3300,4100)>Rms(Sky,1,3300,4100)*2.);
    assert(Rms(Miss,1,4250,4334)>Rms(Hold,1,4250,4334)*3.);
    for (int Hz:{30,60,120}) for (int Press:{2400,2700,2800,3200,3300,3700,4000,4100,4200})
    {
        V.Matched=false;V.Cut(Phase::Listen);
        const bool Accepted=Press>=2800 && Press<4200;
        const bool Correct=Press>=3300 && Press<4100;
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
    V.Matched=false;
    const auto Close=Foley::Sound(V);
    V.Matched=true;
    const auto Far=Foley::Sound(V);
    Measure("step_1","After",891,80,Far,Close);
    Measure("step_2","After",1426,80,Far,Close);
    V.Cut(Phase::Source);V.Pick=2;
    const auto Keep=Foley::Sound(V);
    V.Pick=3;
    const auto Give=Foley::Sound(V);
    Measure("keys","Source",7032,128,Keep,Give);
    assert(std::equal(Keep.begin(),Keep.begin()+7032*96,Give.begin()));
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
        Role==Voice::Utug ? 66:Role==Voice::Tsarev ? 55:Role==Voice::Gosha ? 35:Role==Voice::LugMug ? 54:56,
        Role==Voice::Utug ? 54:Role==Voice::Tsarev ? 64:Role==Voice::Gosha ? 54:Role==Voice::LugMug ? 35:56};
    Audio Direct(Slot*96),Solo(Slot*96),Phone(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0},Data.data(),Data.size()));
    assert(PosadkaOpenAir::Dialogue::Transmit(Phone,Mic,Data.data(),Data.size(),PosadkaOpenAir::Dialogue::Link::Phone));
    assert((Solo==Phone)==(Role==Voice::Roma));
    assert((Solo==Direct)==(Role==Voice::Utug || Role==Voice::Tsarev));
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600.);
    assert((A==B)==(Role==Voice::Roma));
    assert((A>B)==(Role==Voice::Utug || Role==Voice::LugMug));
    assert((B>1.45*A)==(Role==Voice::Gosha));
    assert((A>1.45*B)==(Role==Voice::LugMug));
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
    int Lines=0,Distant=0,Phone=0;
    // Проверить знак резкого фронта после отражения от парапета при пиковом уровне.
    for (int Sign:{-1,1})
    {
        auto Step=Probe(Slot);
        for (int I=0;I<4800;++I)
        {
            const auto Sample=uint16_t(Sign*(I<2400 ? -26000:26000));
            Step[2*I]=uint8_t(Sample);Step[2*I+1]=uint8_t(Sample>>8);
        }
        Audio Test(96*Slot);
        assert(Dialogue::Overlay(Test,{{Voice::Gosha,"m86_guest","edge"},0},Step.data(),Step.size()));
        for (int I=2405;I<2413;++I) assert(Sign*Test[4*I]>0);
    }
    const auto Data=Probe(Slot);
    std::puts("phase,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,phone");
    RoofTakes([&](const char* Scene,const Take& V,const auto&)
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
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],W.Actor==Voice::Roma);
            ++Lines;Distant+=Dialogue::Distant(W.Actor);Phone+=W.Actor==Voice::Roma;
        }
    });
    assert(Lines==156 && Distant==32 && Phone==40 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
