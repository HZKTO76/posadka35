// №73. ./ApronSound [r02.mp3] > apron-sound.csv. Собирать с PosadkaMaster.cpp.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaApronProps.h"
#include "ApronTakes.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaApron;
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

// После сигнала и при прерывании сеанса не включаем запись повторно.
// Оператор может исправить неверный поворот и выбрать другой ответ.
void Resume()
{
    struct Prior {bool Load(std::string_view,Reading&) const {return false;}};
    for (int Hz:{30,60,120}) for (bool Press:{false,true})
    {
        Reading B;
        while (B.Page<73) assert(B.Record(1,true));
        Take V;V.Begin(B,{});
        const auto ResumeAt=[&](Phase Next)
        {
            const auto Disk=V.Progress().Save(B,B.Encode());
            Prior Older;Order O;Reading R;
            assert(Disk.starts_with("A73/") && O.Load(Disk,R,Older) && O==V.Progress());
            Take Replay;Replay.Begin(R,O);
            assert(Replay.Now==Next && Replay.T==0.);
            assert(Foley::Sound(Replay)==Foley::Sound(V));
            V=Replay;
        };
        const auto Wait=[&](int Frames){while (Frames-->0) V.Advance(1./Hz,0,false);};
        Wait(3*Slot*Hz/1000);
        ResumeAt(Phase::Standby);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Signal && !V.Audible());
        Wait(Hz);
        if (Press) V.Advance(1./Hz,0,true); else Wait(14*Hz/10);
        assert(V.Mute==(Press ? 1:2) && Foley::Runout(V)==Press);
        ResumeAt(Phase::Cut);
        assert(!Foley::Runout(V) && V.RunoutSeconds==0.);
        Wait(3*Slot*Hz/1000);
        assert(V.Now==Phase::Guide);
        V.Advance(1./Hz,3-V.Exit(),false);
        Wait(12*Hz/10);
        assert(V.Now==Phase::Guide);
        V.Advance(1./Hz,V.Exit(),false);
        assert(V.WasWrong);
        Wait(12*Hz/10);
        assert(V.Now==Phase::Call && V.Right());
        Wait(3*Hz);
        assert(!V.Audible());
        ResumeAt(Phase::Call);
        Wait(4*Slot*Hz/1000);
        ResumeAt(Phase::Choose);
        V.Advance(1./Hz,1,false);
        Wait(8*Hz);
        assert(!V.Audible());
        ResumeAt(Phase::After);
        Wait(5*Slot*Hz/1000);
        assert(V.Ready() && Foley::Sound(V).empty());
        V.Advance(1./Hz,0,false,true);
        assert(V.Now==Phase::Choose && V.Mute==(Press ? 1:2));
    }
}

void Signals(const PosadkaSound::Master* Master)
{
    Take V;
    V.Cut(Phase::Signal);
    const auto Base=Foley::Sound(V);
    assert(Base.size()==2400*96 && Rms(Base,1,800,848)>3.*Rms(Base,1,706,754));
    if (Master)
    {
        const auto Signal=Foley::Sound(V,Master);
        assert(Signal.size()==Base.size());
        Audio Source(Base.size());
        Master->OnTheBet(Source.data(),2400*48,9.54-.8);
        for (int I=0;I<2400*48;++I)
        {
            using PosadkaCafe::WindowSound::Soft;
            const double Dip=Soft(I-735*48,62*48)*Soft(1027*48-I,173*48);
            const double Gain=.86*(1.-.71*Dip)*Soft(I-4*48,21*48)*Soft(2396*48-I,40*48);
            for (int Ear:{0,1})
            {
                const int K=2*I+Ear;
                assert(Signal[K]==Base[K]+std::lround(Gain*Source[K]));
            }
        }
    }
    if (Master)
    {
        // Последний отсчёт сигнала и первый отсчёт после E относятся к
        // одной непрерывной записи. Проверяем и ранний вход на приглушении.
        Take ButtonTake;ButtonTake.Cut(Phase::Cut);ButtonTake.Mute=1;
        const auto Bare=Foley::Sound(ButtonTake);
        const auto Signal=Foley::Sound(V,Master);
        assert(Foley::Sound(ButtonTake,Master)==Bare);
        for (double At:{.8,25./30.,1.2,1.85})
        {
            ButtonTake.RunoutSeconds=At;
            const auto Tail=Foley::Sound(ButtonTake,Master);
            const int Offset=int(std::lround(At*48000.));
            for (int I=0;I<228*48-1;++I) for (int Ear:{0,1})
            {
                const int K=2*I+Ear;
                assert(Tail[K]-Bare[K]==Signal[K+2*Offset]-Base[K+2*Offset]);
            }
            assert(std::equal(Tail.begin()+250*96-2,Tail.end(),Bare.begin()+250*96-2));
            Audio Source(250*96);
            Master->OnTheBet(Source.data(),250*48,9.54-.8+At);
            for (int I=228*48-1;I<250*48;++I) for (int Ear:{0,1})
            {
                const int K=2*I+Ear;
                const double Fade=PosadkaCafe::WindowSound::Soft(250*48-I-1,22*48);
                assert(Tail[K]-Bare[K]==std::lround(.86*Fade*Source[K]));
            }
        }
        ButtonTake.Mute=2;
        assert(Foley::Sound(ButtonTake,Master)==Foley::Sound(ButtonTake));
    }
    for (int Hz:{30,60,120}) for (int I=0;I*10<24*Hz;++I)
    {
        V.T=double(I)/Hz;
        assert(!V.Audible() && Visible(V,Lamp)==(I*100>=80*Hz && I*100<185*Hz));
    }
    V.Mute=1;V.Cut(Phase::Cut);
    const auto Console=Foley::Sound(V,Master);
    V.T=.25;
    assert(!V.Audible() && Place(V,Button).Z<104.);
    assert(Rms(Console,1,250,294)>3.*Rms(Console,1,153,197));
    for (int Side:{1,2}) for (bool Right:{false,true})
    {
        V.Side=Side;V.Mechanic=(Side==1)==Right;V.Cut(Phase::Turn);
        const auto TurnSound=Foley::Sound(V,Master);
        assert(TurnSound.size()==1200*96);
        assert(Rms(TurnSound,0,980,1025)>2.*Rms(TurnSound,0,920,965));
        V.T=.98;
        assert(Visible(V,GuideLamp)==Right && Pitch(V,Pointer)==(Side==1 ? -180.:0.));
    }
    V.Cut(Phase::Call);
    const auto Burst=Foley::Sound(V,Master);
    const auto Room=Foley::Detail::ApronNoise(V.Now,Foley::SpanMs(V));
    for (int At:{2720,2870,3020})
    {
        assert(Rms(Burst,0,At,At+20)>Rms(Burst,1,At,At+20));
        assert(Rms(Burst,0,At,At+20)>3.*Rms(Burst,0,At-49,At-29));
        for (int Hz:{30,60,120})
        {
            V.T=std::ceil(At*.001*Hz)/Hz;
            assert(Flash(V)>.77f && V.Say().Silent);
        }
    }
    assert(Rms(Burst,0,3530,3700)<Rms(Room,0,3530,3700));
    assert(Rms(Burst,0,3710,3880)<.65*Rms(Room,0,3710,3880));
    assert(std::equal(Burst.begin()+4520*96,Burst.begin()+4800*96,Room.begin()+4520*96));
    V.Pick=1;V.Cut(Phase::After);
    const auto Fence=Foley::Sound(V,Master);
    assert(Rms(Fence,0,7870,8210)>Rms(Fence,1,7870,8210));
}

// Сверяем радиосвязь и панораму по исходному моно, вычитаем голос из
// результата для измерения приглушения фона в речевом окне.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const auto& W=L.Part;
    const bool ViaRadio=W.Actor==Voice::Bpanchik || W.Actor==Voice::Utug;
    Audio Solo(Bed.size()),WithRoom=Bed;
    const PosadkaConvoy::Dialogue::Line Mic{{},W.Id,Dialogue::Actor(W.Actor),
        W.Text,L.StartMs,Slot,ViaRadio ? 52:62,ViaRadio ? 63:59};
    for (auto* Track:{&Solo,&WithRoom})
    {
        if (ViaRadio)
        {
            using namespace PosadkaOpenAir::Dialogue;
            assert(Transmit(*Track,Mic,Data.data(),Data.size(),Link::Phone));
        }
        else assert(PosadkaConvoy::Dialogue::Mix(*Track,Mic,Data.data(),Data.size()));
    }
    if (ViaRadio)
    {
        auto Direct=Bed;
        assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()) && Direct!=Out);
    }
    assert(WithRoom==Out);
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    assert(A>600. && B>600. && (B>A)==ViaRadio);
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
    int Lines=0,Silent=0,Counts=0;
    std::puts("phase,city,tape,warned,notice,mechanic,mute,wrong,side,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,music");
    ApronTakes([&](const char* Scene,const Take& V)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V,Master);
        const bool Tail=V.Now==Phase::Cut && V.Mute==1 && V.RunoutSeconds>0.;
        const bool Music=(V.Now==Phase::Signal || Tail) && Master;
        assert((Bed!=Foley::Sound(V))==Music);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,Master,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(((Tail && Master) || !Rms(Bed,Ch,0,2)) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[6]{};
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
            const int First=I*Slot,End=V.Parts() ? First+Slot:Span;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
                if (!V.Parts()) ++Counts; else ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%d\n",
                Scene,V.City,V.Tape,V.Warned,V.Notice,V.Mechanic,V.Mute,V.WasWrong,V.Side,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I],int(Music && !I));
        }
        assert(!N);
    });
    assert(Lines==58 && Silent==14 && Counts==7 && Seen.size()==std::size(Sheet));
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
    Resume();
    Signals(argc==2 ? &Master:nullptr);
    Windows(argc==2 ? &Master:nullptr);
}
