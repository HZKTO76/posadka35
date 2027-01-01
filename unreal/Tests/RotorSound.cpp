// №88. ./RotorSound > rotor-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "RotorTakes.h"
#include <cassert>
#include <cstdio>
#include <complex>
#include <set>

namespace
{
using namespace PosadkaRotor;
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


// В центральных пяти секундах ровно 26 оборотов, или 78 проходов лопасти.
// Третья гармоника измеряется в PCM, сам проход — по огибающей мощности.
std::complex<double> Component(const Audio& A,double Hz,bool Power=false)
{
    using namespace PosadkaCafe::WindowSound;
    std::complex<double> Sum{};
    for (int I=Rate/2;I<Rate*11/2;++I)
    {
        const double V=A.at(2*I);
        const double PhaseRad=Tau*Hz*I/Rate;
        Sum+=std::complex<double>(std::cos(PhaseRad),-std::sin(PhaseRad))*(Power ? V*V:V);
    }
    return Sum*(2./(5.*Rate));
}

void Cues(bool Print)
{
    static_assert(Foley::BeatMs==3000 && Foley::WashMs==6000);
    static_assert(Foley::RevHz==5.2 && Foley::Blades==3.);
    const auto Report=[&](const char* Name,const Audio& A,int From,int Span)
    {
        int High=0;
        for (int I=96*From;I<96*(From+Span);++I) High=std::max(High,std::abs(int(A.at(I))));
        assert(High>150 && High<12500);
        if (!Print) return;
        std::printf("%s,%d,%d,%d,%.2f,%.2f",Name,From,Span,High,Rms(A,0,From,From+Span),Rms(A,1,From,From+Span));
        if (Span>=6000) std::printf(",%.2f,%.2f,%.2f\n",std::abs(Component(A,15.6,true)),
            std::abs(Component(A,46.8)),std::arg(Component(A,46.8)));
        else std::puts(",,,");
    };
    if (Print) std::puts("source,start_ms,span_ms,peak_pcm,rms_l,rms_r,power_15_6_hz,level_46_8_hz,phase_rad");
    Take V;
    V.Signal=3;
    V.Cut(Phase::Entry);
    const auto Field=Foley::Sound(V);
    Report("outside",Field,0,9000);
    V.Cut(Phase::Board);
    const auto Board=Foley::Sound(V);
    Report("harness",Board,5080,120);
    V.Cut(Phase::Cruise);
    const auto Cruise=Foley::Sound(V);
    Report("flight",Cruise,0,12000);
    Report("radio",Cruise,9009,149);
    const auto NoRadio=Foley::Detail::Bed(12000,0.,false,1.22);
    assert(std::equal(Cruise.begin(),Cruise.begin()+9009*96,NoRadio.begin()));
    assert(std::equal(Cruise.begin()+9159*96,Cruise.end(),NoRadio.begin()+9159*96));
    assert(Rms(Cruise,1,9009,9158)>Rms(NoRadio,1,9009,9158)*1.13);
    V.Cut(Phase::Hover);
    const auto Cabin=Foley::Sound(V);
    Report("hover",Cabin,0,6000);
    assert(Rms(Field,0,0,6000)>Rms(Cabin,0,0,6000)*1.4);
    assert(Rms(Cruise,0,0,6000)>Rms(Cabin,0,0,6000)*1.1);
    assert(std::abs(Component(Cabin,15.6,true))>5.*std::abs(Component(Cabin,14.6,true)));
    const auto Base=Component(Cabin,46.8);
    assert(std::abs(Base)>120. && std::abs(Base)>10.*std::abs(Component(Cabin,45.8)));
    for (int Hz:{30,60,120})
    {
        V={};V.Cut(Phase::Hover);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Hover && V.Hint>0.);
        for (int I=1;I<6*Hz;++I) V.Advance(1./Hz,0,false);
        // Проверка перехода через границу, включая первый кадр после неё.
        if (V.WashCycle()==0) V.Advance(1./Hz,0,false);
        assert(V.WashCycle()==1 && V.Now==Phase::Hover);
        const auto Next=Foley::Sound(V);
        assert(Next!=Cabin && Next.size()==6000*96);
        const double Delta=std::arg(Component(Next,46.8)/Base)-Foley::Detail::Tau*46.8*V.Clock;
        assert(std::abs(std::remainder(Delta,Foley::Detail::Tau))<.12);
        for (int Ch:{0,1}) assert(!Rms(Cabin,Ch,5997,6000) && !Rms(Next,Ch,0,2));
        if (Hz==120) Report("hover_next",Next,0,6000);
        V.Clock=25.;
        assert(Cabin==Foley::Sound(V));
        for (bool Smooth:{false,true})
        {
            V={};V.Signal=1;V.Cut(Phase::Hover);
            for (int I=0;I<15*Hz/10;++I) V.Advance(1./Hz,1,false);
            for (int I=0;I<(Smooth ? 2:7)*Hz;++I) V.Advance(1./Hz,0,false);
            assert(V.Locked());
            V.Advance(1./Hz,0,true);
            assert(V.Now==Phase::Call && V.Smooth==Smooth && V.Audible());
        }
    }
    const auto Clean=Foley::Response(true),Shake=Foley::Response(false);
    assert(Clean.size()==462*96 && Clean.size()==Shake.size());
    assert(std::equal(Clean.begin(),Clean.begin()+112*96,Shake.begin()));
    assert(Rms(Shake,1,112,230)>3.*Rms(Clean,1,112,230));
    Report("switch",Clean,6,130);
    Report("rattle",Shake,112,130);
    for (bool Smooth:{false,true})
    {
        V.Cut(Phase::Call);V.Smooth=Smooth;
        const auto Bed=Foley::Sound(V);
        auto Mixed=Bed;
        const auto& Cue=Smooth ? Clean:Shake;
        for (size_t I=0;I<Cue.size();++I) Mixed[I]=Foley::Detail::MixPcm(Bed[I],Cue[I]);
        assert(std::equal(Mixed.begin()+Cue.size(),Mixed.end(),Bed.begin()+Cue.size()));
        Report(Smooth ? "steady_call":"late_call",Mixed,0,462);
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

// Сравниваем с эталоном общего микшера, телефоном, гарнитурой и рацией.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto Role=L.Part.Actor;
    const bool Live=L.Scene==Phase::Entry && Role==Voice::Tsarev;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Role==Voice::Tsarev ? 65:Role==Voice::Utug ? 52:56,Role==Voice::Tsarev ? 57:Role==Voice::Utug ? 64:56};
    Audio Direct(Slot*96),Solo(Slot*96),Remote(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0,L.Scene},Data.data(),Data.size()));
    using Link=PosadkaOpenAir::Dialogue::Link;
    const auto Via=L.Scene==Phase::Entry ? Link::Phone:Role==Voice::Roma ? Link::HandsFree:Link::Monitor;
    assert(PosadkaOpenAir::Dialogue::Transmit(Remote,Mic,Data.data(),Data.size(),Via));
    assert((Solo==Remote)==!Live && (Solo==Direct)==Live);
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A>B)==(Role==Voice::Tsarev) && (A==B)==(Role==Voice::Roma));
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
    int Lines=0,Radio=0,Phone=0,Direct=0,Headset=0;
    const auto Data=Probe(Slot);
    std::puts("phase,signal87,smooth,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,source");
    RotorTakes([&](const char* Scene,const Take& V,const auto&)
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
            std::printf("%s,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%s\n",
                Scene,V.Signal,V.Smooth,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],Source);
            ++Lines;Radio+=Via=="radio";Phone+=Via=="phone";Direct+=Via=="direct";Headset+=Via=="headset";
        }
    });
    assert(Lines==96 && Direct==6 && Headset==60 && Phone==3 && Radio==27 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
