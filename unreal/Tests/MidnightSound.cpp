// №70. ./MidnightSound > midnight-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaMidnightProps.h"
#include "MidnightTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaMidnight;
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

// Входной звонок и осмотр телефона. Сохранение создаётся только после
// последнего окна. При загрузке на столе звук не перезапускается.
void Resume()
{
    struct Prior {bool Load(std::string_view,Reading&) const {return false;}};
    for (int Hz:{30,60,120})
    {
        Reading B;
        while (B.Page<70) assert(B.Record(1,true));
        Take V;V.Begin(B,{});
        const auto Start=B.Encode();
        const auto Finish=[&](Phase P)
        {
            assert(V.Now==P);
            const int Frames=V.Parts()*Slot*Hz/1000;
            for (int I=0;I<Frames;++I)
            {
                assert(V.Now==P && V.Progress().Save(B,Start)==Start);
                V.Advance(1./Hz,0,false);
            }
            assert(V.Now==Phase::Desk && !V.Audible());
        };
        assert(V.Say(3).Actor==Voice::Bpanchik && std::string_view(V.Say(3).Id)=="m70_loud");
        Finish(Phase::Entry);
        V.Advance(1./Hz,1,false);
        assert(V.Item==1);
        const auto Original=Foley::Sound(V);
        Finish(Phase::Inspect);
        const auto Saved=V.Progress().Save(B,Start);
        assert(Saved.starts_with("M70/") && V.Seen==1);
        Prior Older;Order Restore;Reading Next;
        assert(Restore.Load(Saved,Next,Older) && Restore==V.Progress());
        Take Replay;Replay.Begin(Next,Restore);
        assert(Replay.Told && Replay.Warned && Replay.Now==Phase::Desk);
        assert(Dialogue::Render(Replay,[](Audio&,const auto&){assert(false);return false;}).empty());
        Replay.Advance(1./Hz,1,false);
        int Parts=0;
        const auto Again=Dialogue::Render(Replay,[&](Audio&,const Dialogue::Line& L)
        {
            assert(L.Part.Actor!=Voice::Bpanchik && L.StartMs==Slot*Parts);
            ++Parts;
            return false;
        });
        assert(Original==Again && Parts==3);
    }
}

void Signals()
{
    Take V;
    V.Cut(Phase::Entry);
    const auto Entry=Foley::Sound(V);
    const auto Garage=PosadkaAdvance::Foley::Detail::Garage(PosadkaAdvance::Phase::Entry,4*Slot);
    assert(Rms(Entry,0,1130,1800)>Rms(Garage,0,1130,1800));
    V.Cut(Phase::Inspect);
    V.Item=1;const auto Phone=Foley::Sound(V);
    V.Item=2;const auto Book=Foley::Sound(V);
    assert(Rms(Phone,0,1400,1450)>Rms(Phone,1,1400,1450));
    assert(Rms(Book,1,1600,1640)>2.*Rms(Phone,1,1600,1640));
    V.Cut(Phase::Count);
    V.Pick=1;V.Tsarev=true;
    const auto Count=Foley::Sound(V);
    assert(Count.size()==3000*96);
    for (int Hit:{500,1000,1500})
        assert(Rms(Count,1,Hit,Hit+55)>4.*Rms(Count,1,Hit-151,Hit-96));
    assert(Rms(Count,1,1500,1555)>1.55*Rms(Count,1,1000,1055));
    for (int Hz:{30,60,120}) for (int Result:{1,2,3})
    {
        V={};V.Seen=3;V.Pick=1;V.Tsarev=true;V.Cut(Phase::Count);
        if (Result==2)
        {
            V.Advance(1./Hz,0,true);
            assert(V.Now==Phase::Miss && V.Missed);
            for (int I=0;I*1000<Hz*Slot;++I) V.Advance(1./Hz,0,false);
            assert(!V.Audible());
            V.Advance(1./Hz,3,false);
            assert(V.Now==Phase::Count && V.Auto && Count==Foley::Sound(V));
        }
        if (Result==3) V.Advance(1./Hz,0,false,true);
        else
        {
            for (int I=0;I<3*Hz/2;++I)
            {
                assert(V.Now==Phase::Count && !V.Audible());
                if (I==Hz/2 || I==Hz) assert(!LampOn(V) && Dimmer(V,5)>.44);
                V.Advance(1./Hz,0,false);
            }
            if (Result==1) {assert(V.Window() && LampOn(V));V.Advance(1./Hz,0,true);}
        }
        assert(V.Now==Phase::Broadcast && V.Sent==Result && !V.Audible());
        for (int I=0;I<Hz/2;++I)
        {
            const bool Engaged=1000*I>=Foley::ButtonMs*Hz;
            assert(Open(V)==Engaged && !V.Audible());
            assert(LampOn(V)==(Engaged && Result!=3));
            assert(Visible(V,RecordLamp)==(Engaged && Result==3));
            V.Advance(1./Hz,0,false);
        }
    }
    const auto Memo=Foley::Sound(V);
    V.Sent=1;const auto Live=Foley::Sound(V);
    V.Sent=2;const auto Assisted=Foley::Sound(V);
    assert(Rms(Live,0,350,415)>3.*Rms(Live,0,255,321));
    assert(Rms(Memo,1,350,415)>Rms(Memo,0,350,415));
    assert(Rms(Live,1,117,230)>Rms(Live,0,117,230));
    assert(Rms(Assisted,0,117,230)>Rms(Assisted,1,117,230));
    assert(!std::equal(Memo.begin()+350*96,Memo.begin()+600*96,Live.begin()+350*96));
}

// Сверяем громкую связь и панораму по исходному моно, вычитаем голос из
// результата для измерения приглушения фона в речевом окне.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto& W=L.Part;
    const bool Left=W.Actor!=Voice::Tsarev,Call=W.Actor==Voice::Bpanchik;
    Audio Solo(Bed.size()),WithRoom=Bed;
    const PosadkaConvoy::Dialogue::Line Mic{{},W.Id,Dialogue::Actor(W.Actor),
        W.Text,L.StartMs,Slot,Call ? 63:Left ? 64:53,Call ? 52:Left ? 53:64};
    for (auto* Track:{&Solo,&WithRoom})
    {
        if (Call)
        {
            using namespace PosadkaOpenAir::Dialogue;
            assert(Transmit(*Track,Mic,Data.data(),Data.size(),Link::HandsFree));
        }
        else assert(PosadkaConvoy::Dialogue::Mix(*Track,Mic,Data.data(),Data.size()));
    }
    if (Call)
    {
        auto Direct=Bed;
        assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()) && Direct!=Out);
    }
    assert(WithRoom==Out);
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (A>B)==Left);
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        Residual+=std::pow(double(Out[N])-Solo[N],2);
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0,Counts=0;
    std::puts("phase,club,told,warned,stub,item,pick,sent,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    MidnightTakes([&](const char* Scene,const Take& V)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[5]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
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
            const int First=I*Slot,End=V.Parts() ? First+Slot:Span;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
                if (V.Now==Phase::Count) ++Counts; else ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Club,V.Told,V.Warned,V.Stub,V.Item,V.Pick,V.Sent,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==123 && Silent==18 && Counts==1 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Resume();
    Signals();
    Windows();
}
