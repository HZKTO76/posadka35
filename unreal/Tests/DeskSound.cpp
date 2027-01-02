// №91. ./DeskSound > desk-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "DeskTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaDesk;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
constexpr int Slot=Foley::BeatMs;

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

void Cues(bool Print)
{
    static_assert(Foley::BeatMs==3000 && Foley::WashMs==6000 && Foley::CopyMs==9000);
    const auto Report=[&](const char* Name,const Audio& A,int From,int Span)
    {
        int High=0;
        for (int I=96*From;I<96*(From+Span);++I) High=std::max(High,std::abs(int(A.at(I))));
        assert(High>100 && High<17500);
        if (Print) std::printf("%s,%d,%d,%d,%.2f,%.2f\n",Name,From,Span,High,
            Rms(A,0,From,From+Span),Rms(A,1,From,From+Span));
    };
    if (Print) std::puts("source,start_ms,span_ms,peak_pcm,rms_l,rms_r");
    Take V;
    V.Cut(Phase::Entry);
    const auto Isolate=[&]
    {
        return Delta(Foley::Sound(V),Foley::Detail::Office(Foley::SpanMs(V),47*int(V.Now)));
    };
    const auto Entry=Isolate();
    Report("wall_first",Entry,2400,253);
    Report("wall_second",Entry,2770,253);
    Report("page_1",Entry,5000,611);
    Report("page_2",Entry,14000,827);
    assert(!Rms(Entry,0,0,2400) && !Rms(Entry,1,0,2400));
    assert(Rms(Entry,1,2400,2653)>Rms(Entry,0,2400,2653));
    V.Cut(Phase::Choice);
    const auto Bed=Foley::Sound(V);
    Report("room",Bed,0,6000);
    for (int N:{1,2,3,4})
    {
        auto Track=Bed;
        const auto Knock=PosadkaSpool::Foley::Knock(N);
        Foley::Detail::AddAt(Track,0,Knock);
        const auto Actual=Delta(Track,Bed);
        assert(std::equal(Knock.begin(),Knock.end(),Actual.begin()));
        Report(N==1 ? "example":N==2 ? "reply":N==3 ? "echo":"miss",Actual,0,int(Knock.size()/96));
    }
    V.CopyHeld=V.Called=true;V.Cut(Phase::Copy);
    const auto Replay=Dialogue::Render(V,[](Audio&,const auto&){assert(false);return false;});
    assert(Replay.size()==9*48000*2);
    for (int Rescue:{1,2,3,4})
    {
        PosadkaPardon::Take Call;
        Call.Rescue=Rescue;Call.Cut(PosadkaPardon::Phase::Call);
        const auto All=PosadkaPardon::Foley::Sound(Call);
        assert(std::equal(Replay.begin(),Replay.end(),All.begin()+9*48000*2,All.end()));
    }
    for (int At:{1300,1750,2650}) Report("replay90",Replay,At,140);
    V.Pick=1;V.Cut(Phase::Answer);
    V.Matched=true;
    assert(!Peak(Isolate()));
    V.Matched=false;
    const auto Pair=Isolate();
    for (int At:{150,520})
    {
        const auto W=PosadkaSpool::Foley::Knock(2);
        assert(std::equal(W.begin(),W.end(),Pair.begin()+At*96));
        assert(Rms(Pair,0,At,At+180)>Rms(Pair,1,At,At+180));
        Report("together",Pair,At,180);
    }
    V.Pick=2;
    assert(!Peak(Isolate()));
    V.Pick=3;
    const auto Ink=Isolate();
    Report("pen",Ink,6100,1810);
    Report("stamp",Ink,8600,286);
    V.Cut(Phase::Exit);
    const auto Exit=Isolate();
    Report("paper",Exit,12,526);
    Report("lock",Exit,6100,342);
    Report("steps",Exit,6600,1255);
    Report("door",Exit,8600,342);
    for (int Hz:{30,60,120})
    {
        V={};V.Rhythm=V.Called=V.CopyHeld=true;V.Cut(Phase::Choice);
        const auto Tick=[&](bool E=false,bool Enter=false){V.Advance(1./Hz,0,E,false,Enter);return V.SoundCue;};
        Tick(false,true);
        assert(V.Now==Phase::Copy);
        for (int N=0;N<9*Hz;++N) assert(!Tick());
        assert(V.Now==Phase::Choice);
        assert(Tick(true)==1);
        for (int N=0;N<Hz;++N) assert(!Tick());
        assert(Tick(true)==2);
        assert(Tick(true)==4);
        assert(Tick(true)==1);
        for (int N=0;N<Hz;++N) assert(!Tick());
        assert(Tick(true)==2);
        for (int N=1;N<11*Hz/30;++N) assert(!Tick());
        assert(Tick(true)==3 && V.Matched);
        V.Advance(1./Hz,1,false);
        assert(V.PendingPick==1 && V.Now==Phase::Choice);
        int Contacts=0;
        for (int N=0;N<Hz && V.Now==Phase::Choice;++N)
        {
            assert(!Tick());
            if (V.ImpactCue==3) ++Contacts;
        }
        assert(Contacts==1 && V.Now==Phase::Answer && V.Matched && !Peak(Isolate()));
        V.Cut(Phase::Paper);
        for (int N=0;N<6*Hz;++N) assert(!Tick());
        assert(V.WashCycle()==1);
        for (int N=0;N<Hz;++N) assert(!Tick(true));
        assert(V.Now==Phase::Exit && V.Turn==1.);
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
    Check({});Check(Probe(99));Check(Probe(Dialogue::Limit(L.Part.Id)+1));Check(Tape(4800));
    auto Data=Probe(100);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Slot+1,int(Bed.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Ilya,"m90_offer",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Tsarev,"m90_names",""},0},Data.data(),Data.size()));
    assert(Out==Bed);
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Сравниваем с эталоном общего микшера, прямым звуком и голосом за стеной.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto Role=L.Part.Actor;
    const int Offset=Dialogue::Delay(L.Part.Id);
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,Offset,Dialogue::Limit(L.Part.Id),
        Role==Voice::Utug ? 66:Role==Voice::Tsarev ? 48:56,Role==Voice::Utug ? 54:Role==Voice::Tsarev ? 68:63};
    Audio Direct(Slot*96),Solo(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert(Dialogue::Overlay(Solo,{L.Part,Offset},Data.data(),Data.size()));
    assert((Solo==Direct)==(Role!=Voice::Tsarev));
    if (Role==Voice::Tsarev) assert(Rms(Solo,1,0,Slot)<.91*Rms(Direct,1,0,Slot));
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A>B)==(Role==Voice::Utug));
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        const double Y=double(Out[N])-Solo[N-I+Offset*96];
        Residual+=Y*Y;
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Slots()
{
    std::set<std::string_view> Seen;
    int Lines=0,Wall=0,Direct=0;
    const auto Full=Probe(Slot),Short=Probe(2300);
    std::puts("phase,starlet29,roma86,called90,copy90,matched,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,source");
    DeskTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) return;
        if (V.Now==Phase::Copy)
        {
            assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){assert(false);return false;}));
            return;
        }
        const int High=Peak(Bed);
        assert(High>90 && High<13500);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[6]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int SlotIndex=L.StartMs/Slot;
            assert(SlotIndex==N && L.StartMs%Slot==Dialogue::Delay(L.Part.Id) && N<V.Parts());
            const auto& Data=Dialogue::Limit(L.Part.Id)==2300 ? Short:Full;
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
            const int Start=I*Slot+Dialogue::Delay(W.Id),End=Start+Dialogue::Limit(W.Id);
            assert(!W.Silent);
            const auto Source=W.Actor==Voice::Tsarev ? "wall":"direct";
            const std::string_view Via=Source;
            std::printf("%s,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%s\n",
                Scene,V.Starlet,V.Roma,V.Called,V.CopyHeld,V.Matched,V.Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],Source);
            ++Lines;Wall+=Via=="wall";Direct+=Via=="direct";
        }
    });
    assert(Lines==352 && Direct==276 && Wall==76 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    const bool Peaks=argc==2 && std::string_view(argv[1])=="--peaks";
    if (!Peaks && argc!=1) return 2;
    Cues(Peaks);
    if (!Peaks) Slots();
}
