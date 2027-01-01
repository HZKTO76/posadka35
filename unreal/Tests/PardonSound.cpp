// №90. ./PardonSound > pardon-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "PardonTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaPardon;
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


// Отдельно проверяем разницу с тем же фоном без разовых событий.
Audio Delta(const Audio& A,const Audio& B)
{
    assert(A.size()==B.size());
    auto D=A;
    for (size_t I=0;I<A.size();++I) D[I]=int16_t(A[I]-B[I]);
    return D;
}

// Проекция на частоту чаши в правом канале. Окно Ханна отделяет
// её от 701 Гц в тестовом дубле и от короткого удара молотка.
double BellLevel(const Audio& A,int At)
{
    constexpr int N=140*48;
    constexpr double Tau=PosadkaCafe::WindowSound::Tau;
    double X=0.,Y=0.;
    for (int I=0;I<N;++I)
    {
        const double V=A.at(2*(At*48+I)+1)*(.5-.5*std::cos(Tau*I/N));
        const double Angle=Tau*842.*I/48000.;
        X+=V*std::cos(Angle);Y+=V*std::sin(Angle);
    }
    return 4.*std::hypot(X,Y)/N;
}

Tape Probe(int Length);
void Cues(bool Print)
{
    static_assert(Foley::BeatMs==3000 && Foley::WashMs==6000 && Foley::ScanMs==3000);
    const auto Report=[&](const char* Name,const Audio& A,int From,int Span)
    {
        int High=0;
        for (int I=96*From;I<96*(From+Span);++I) High=std::max(High,std::abs(int(A.at(I))));
        assert(High>100 && High<17500 && Span>=140);
        if (Print) std::printf("%s,%d,%d,%d,%.2f,%.2f,%.2f\n",Name,From,Span,High,
            Rms(A,0,From,From+Span),Rms(A,1,From,From+Span),BellLevel(A,From));
    };
    if (Print) std::puts("source,start_ms,span_ms,peak_pcm,rms_l,rms_r,bell_842_hz");
    Take V;
    V.Rescue=4;V.Cut(Phase::Call);
    const auto Call=Foley::Sound(V);
    const auto D=Probe(Slot);
    const auto Mixed=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
    {
        return Dialogue::Overlay(Out,L,D.data(),D.size());
    });
    V.Cut(Phase::Scan);
    const auto Car=Foley::Sound(V);
    V.Sample=1;
    const auto Chime=Foley::Sound(V);
    V.Sample=2;
    const auto Station=Foley::Sound(V);
    Report("motor",Car,0,3000);
    Report("platform",Station,825,700);
    const auto Plain=Foley::Detail::RoomTone(3000,90331,true);
    const auto Recorded=Delta(Chime,Plain);
    assert(Recorded==Foley::Detail::Bell());
    for (int Ch:{0,1}) assert(Rms(Recorded,Ch,0,300)==0. && Rms(Recorded,Ch,2881,3000)==0.);
    for (int At:{300,750,1650})
    {
        Report("call",Call,10000+At,140);
        Report("with_probe",Mixed,10000+At,140);
        Report("scan",Chime,At,140);
        const double Level=BellLevel(Chime,At);
        assert(Level>950. && Level>9.*BellLevel(Car,At) && Level>9.*BellLevel(Station,At));
        assert(Level>2.*BellLevel(Chime,At-160));
        assert(std::abs(Level-BellLevel(Call,10000+At))<80.);
        assert(BellLevel(Mixed,10000+At)>.2*Level);
    }
    assert(BellLevel(Chime,1200)<.31*BellLevel(Chime,1650));
    V.Cut(Phase::Message);V.Pick=2;
    Report("phone_away",Foley::Sound(V),7745,759);
    V.Cut(Phase::Trap);
    const auto Isolate=[&]
    {
        return Delta(Foley::Sound(V),Foley::Detail::RoomTone(Foley::SpanMs(V),7919*int(V.Now),V.WantsFriend()));
    };
    const auto Trap=Isolate();
    Report("disc",Trap,807,202);
    Report("police_car",Trap,6000,790);
    Report("cuffs",Trap,9270,320);
    V.Cut(Phase::Raid);
    const auto Door=Isolate();
    Report("knock",Door,2500,480);
    Report("door",Door,6000,760);
    Report("boots",Door,7022,1080);
    for (int Ch:{0,1})
    {
        assert(!Rms(Trap,Ch,1061,6000) && !Rms(Door,Ch,0,2500) && !Rms(Door,Ch,3105,6000));
        assert(Rms(Door,Ch,2500,2980)>450.);
    }
    V.Cut(Phase::Review);
    const auto QuietRoom=Foley::Sound(V);
    Report("review",QuietRoom,300,140);
    for (int Hz:{30,60,120})
    {
        V={};V.Rescue=1;V.Cut(Phase::Scan);
        for (int I=0;I<Hz*3;++I) V.Advance(1./Hz,0,false);
        assert(V.WashCycle()==1 && Foley::Sound(V)==Car);
        V.Advance(1./Hz,1,false);
        assert(!V.T && Foley::Sound(V)==Station);
        V.Advance(1./Hz,1,false);
        assert(!V.T && Foley::Sound(V)==Chime);
        for (int I=0;I<Hz*3/2;++I) V.Advance(1./Hz,0,false);
        V.Advance(1./Hz,0,true);
        assert(V.Hint>0. && !V.Heard && V.Now==Phase::Scan);
        for (int I=0;I<Hz/5;++I) V.Advance(1./Hz,0,false);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Clue && V.Heard && V.Audible());
        V.Cut(Phase::Review);
        for (int I=0;I<Hz*6;++I) V.Advance(1./Hz,0,false);
        assert(V.WashCycle()==1 && BellLevel(Foley::Sound(V),300)<60.);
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
        assert(!Dialogue::Overlay(Out,{L.Part,Start,L.Via},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0,L.Via},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0,L.Via},Data.data(),Data.size()));
    assert(Out==Bed);
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Сравниваем с эталоном общего микшера, прямым звуком и телефоном.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto Role=L.Part.Actor;
    using C=Dialogue::Channel;
    const bool Live=L.Via==C::Direct;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,0,Slot,
        Role==Voice::Tsarev ? 65:Role==Voice::Officer ? 63:52,Role==Voice::Tsarev ? 57:Role==Voice::Officer ? 63:64};
    Audio Direct(Slot*96),Solo(Slot*96),Remote(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,0,L.Via},Data.data(),Data.size()));
    using Link=PosadkaOpenAir::Dialogue::Link;
    const auto Via=L.Via==C::Phone ? Link::Phone:Link::Playback;
    assert(PosadkaOpenAir::Dialogue::Transmit(Remote,Mic,Data.data(),Data.size(),Via));
    assert((Solo==Remote)==(L.Via==C::Phone || L.Via==C::Playback));
    assert((Solo==Direct)==Live);
    if (L.Via==C::Door) assert(Rms(Solo,1,0,Slot)<.78*Rms(Direct,1,0,Slot));
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A>B)==(Role==Voice::Tsarev) && (A==B)==(Role==Voice::Officer));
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
    int Lines=0,Phone=0,Playback=0,Door=0,Direct=0;
    const auto Data=Probe(Slot);
    std::puts("phase,roma86,rescue89,sample,heard,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,source");
    PardonTakes([&](const char* Scene,const Take& V,const auto&)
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
            assert(L.Via==Dialogue::Path(V.Now,L.Part.Actor,V.Pick,SlotIndex) && SlotIndex==N && L.StartMs%Slot==0 && N<V.Parts());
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
            const auto Source=PardonSource(Dialogue::Path(V.Now,W.Actor,V.Pick,I));
            const std::string_view Via=Source;
            std::printf("%s,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%s\n",
                Scene,V.Roma,V.Rescue,V.Sample,V.Heard,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],Source);
            ++Lines;Phone+=Via=="phone";Playback+=Via=="playback";Door+=Via=="door";Direct+=Via=="direct";
        }
    });
    assert(Lines==416 && Direct==288 && Phone==48 && Playback==48 && Door==32 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
