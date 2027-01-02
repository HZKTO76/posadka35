// №79. ./HaltSound > halt-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaHaltProps.h"
#include "HaltTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaHalt;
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


// События в первой ветке проходят сквозь склейку. Проверяем обе
// очереди звука, отдельно от сквозняка, и отсутствие лишних шагов.
void Walk()
{
    static_assert(Exit::OutCount==12 && Exit::BackCount==23 && Exit::BackBeat==290);
    constexpr int Cut=3*Slot,End=15500;
    Take V;V.Pick=1;
    for (const bool Listening:{false,true})
    {
        const int Start=Listening ? Cut:0,Stop=Listening ? End:Cut;
        V.Cut(Listening ? Phase::Listen:Phase::Source);
        const auto Mix=Foley::Sound(V);
        assert(Foley::SpanMs(V)==Stop-Start);
        Audio Steps(Mix.size()),DoorTrack(Mix.size());
        Foley::Detail::Crossing(Steps,Start,Stop);
        Foley::Detail::Door(DoorTrack,Listening);
        int Edge=0;
        for (bool Back:{false,true})
            for (int I=1;I<=(Back ? Exit::BackCount:Exit::OutCount);++I)
            {
                const int At=Exit::Land(Back,I)-Start;
                if (At<0 || At>=Stop-Start) continue;
                for (int Ch:{0,1})
                {
                    assert(!Rms(Steps,Ch,Edge,At));
                    assert(Rms(Steps,Ch,At,At+50)>20.);
                }
                Edge=At+104;
            }
        for (int Ch:{0,1}) assert(!Rms(Steps,Ch,Edge,Stop-Start));
        if (!Listening)
        {
            assert(!Rms(DoorTrack,1,0,Exit::GripMs));
            V.T=8.22;
            assert(Pitch(V,Lever)<-15.99 && Rms(DoorTrack,1,8220,8240)>500.);
            V.T=8.54;
            assert(Turn(V,DoorLeaf)>0. && Rms(DoorTrack,1,8540,8560)>45.);
            continue;
        }
        V.T=.1;
        assert(Turn(V,DoorLeaf)>60. && Rms(DoorTrack,1,80,120)>25.);
        assert(!Rms(DoorTrack,1,220,2600));
        V.T=3.35;
        assert(Turn(V,DoorLeaf)<36. && Rms(DoorTrack,1,3340,3360)>32.);
        V.T=3.95;
        assert(Turn(V,DoorLeaf)<.01 && Rms(DoorTrack,1,3950,3980)>500.);
        assert(!Rms(DoorTrack,1,4250,6500));
        auto Expected=Foley::Detail::Room(Stop-Start,int(V.Now)*143729);
        for (size_t I=0;I<Expected.size();++I)
            assert(Mix[I]==Expected[I]+Steps[I]+DoorTrack[I]);
    }
}

// Во второй ветке остаётся сквозняк. Сравниваем с ним два слабых
// касания в третьей, в том числе нетронутые паузы.
void Palm()
{
    static_assert(Foley::FirstTapMs==1100 && Foley::SecondTapMs==1470 && Foley::ListenMs==3600);
    Take V;V.Cut(Phase::Listen);V.Pick=2;
    const auto Air=Foley::Sound(V);
    Take ExitCue=V;
    ExitCue.Cut(Phase::Source);
    const auto Silent=Foley::Sound(ExitCue);
    ExitCue.Pick=1;
    const auto Moving=Foley::Sound(ExitCue);
    const auto Changed=[&](int At)
    {
        return !std::equal(Silent.begin()+At*96,Silent.begin()+(At+31)*96,Moving.begin()+At*96);
    };
    for (int I=1;I<=Exit::OutCount;++I) assert(Changed(Exit::Land(false,I)));
    assert(Changed(Exit::GripMs) && Changed(Exit::ReleaseMs) && Changed(Exit::Land(true,1)));
    V.Pick=3;V.Called=true;
    const auto Hands=Foley::Sound(V);
    V.Caught=true;
    assert(Hands==Foley::Sound(V));
    assert(Hands.size()==3600*96 && Hands.size()==Air.size() && Peak(Hands)<2200);
    int Last=0;
    for (int At:{1100,1470})
    {
        assert(std::equal(Air.begin()+Last*96,Air.begin()+At*96,Hands.begin()+Last*96));
        V.T=At*.001;
        assert(Touch(V)>.99 && Visible(V,Knuckle));
        for (int Ch:{0,1})
        {
            const auto Level=Rms(Hands,Ch,At,At+15);
            assert(Level>3.*Rms(Air,Ch,At,At+15) && Level<550.);
            assert(Rms(Hands,Ch,At,At+2)>2.*Rms(Air,Ch,At,At+2));
            assert(Level>2.*Rms(Hands,Ch,At+32,At+47));
        }
        Last=At+84;
    }
    assert(std::equal(Air.begin()+Last*96,Air.end(),Hands.begin()+Last*96));
    assert(Rms(Hands,0,1100,1115)>Rms(Hands,0,1470,1485));
}

// Три движения пальцев, затем обивка. Проверяем и собственный
// шум билета, и его точное место в фонограмме с поездом и ветром.
void HandOver(const Audio& Bed)
{
    static_assert(Foley::PinchMs==1180 && Foley::HandOffMs==1420 &&
                  Foley::DropMs==2380 && Foley::TicketMs==2700);
    static_assert(Foley::DropMs==int(PaperRelease*1000+.5f) && Foley::TicketMs==int(PaperContact*1000+.5f));
    constexpr int Span=4*Slot;
    assert(Bed.size()==96*Span && Peak(Bed)<4000);
    Audio Paper(Bed.size());
    Foley::Detail::Ticket(Paper);
    auto Ambient=Foley::Detail::Room(Span,int(Phase::After)*143729);
    Foley::Detail::Train(Ambient,2*Slot,true);
    for (size_t I=0;I<Bed.size();++I) assert(Bed[I]==Ambient[I]+Paper[I]);
    constexpr int Starts[]={1180,1420,2380,2700},Ends[]={1299,1592,2525,3288};
    int Last=0;
    for (int I=0;I<4;++I)
    {
        const int A=Starts[I],B=Ends[I];
        for (int Ch:{0,1})
        {
            assert(!Rms(Paper,Ch,Last,A));
            const double Level=Rms(Paper,Ch,A,B);
            assert(Level>(I==3 ? 300.:80.) && Level<(I==0 ? 160.:I==3 ? 800.:300.));
        }
        if (I<3) assert((Rms(Paper,0,A,B)>Rms(Paper,1,A,B))==(I==1));
        Last=B;
    }
    for (int Ch:{0,1}) assert(!Rms(Paper,Ch,Last,Span));
    for (int Pick:{1,2,3})
    {
        Take V;V.Pick=Pick;V.Called=Pick==3;V.Done=V.Caught=true;V.Cut(Phase::After);
        assert(Foley::SpanMs(V)==Span && Foley::Sound(V)==Bed);
        for (int Hz:{30,60,120})
        {
            Take Run=V;
            int Next=0;
            for (int Frame=0;Frame<Span*Hz/1000;++Frame)
            {
                assert(Run.Now==Phase::After && Run.Audible());
                if (Next<4 && Run.T*1000.+1.e-6>=Starts[Next])
                {
                    const int At=Starts[Next++];
                    assert(Frame==(At*Hz+999)/1000 && Run.Part()==0);
                    for (int Ch:{0,1}) assert(Rms(Paper,Ch,At,At+1000/Hz)>8.);
                }
                Run.Advance(1./Hz,0,false);
            }
            assert(Next==4 && Run.Now==Phase::Review);
        }
    }
}

void Actions()
{
    static_assert(Foley::GripMs==1000 && Foley::ReleaseMs==1700 && Foley::LiftMs==3600);
    Take V;V.Cut(Phase::Entry);
    const auto Near=Foley::Sound(V);
    V.Cut(Phase::After);
    const auto Far=Foley::Sound(V);
    HandOver(Far);
    assert(Rms(Near,0,1300,2100)>1.3*Rms(Near,1,1300,2100));
    assert(Rms(Near,1,3700,4500)>1.3*Rms(Near,0,3700,4500));
    assert(Rms(Far,1,7300,8100)>1.3*Rms(Far,0,7300,8100));
    assert(Rms(Far,0,9700,10500)>1.3*Rms(Far,1,9700,10500));
    for (int Ch:{0,1})
        assert(Rms(Near,Ch,1800,2800)>1.5*Rms(Far,Ch,7800,8800));
    V.Cut(Phase::Lift);
    const auto Lift=Foley::Sound(V);
    for (int Ch:{0,1}) assert(Rms(Lift,Ch,1000,1700)>4.*Rms(Lift,Ch,300,999));
    for (int Hz:{30,60,120})
    {
        const int On=Hz,Off=17*Hz/10;
        for (int Press:{On-1,On,Off-1,Off})
        {
            Take Run=V;
            for (int I=0;I<36*Hz/10;++I)
            {
                assert(Run.Now==Phase::Lift && !Run.Audible());
                assert(Run.Window()==(I>=On && I<Off && !Run.Caught));
                Run.Advance(1./Hz,0,I==Press);
            }
            assert(Run.Caught==(Press==On || Press==Off-1) && Run.Now==Phase::Choice);
        }
    }
    V.Pick=2;V.Cut(Phase::Source);
    const auto Slip=Foley::Sound(V);
    V.Caught=true;
    const auto Grip=Foley::Sound(V);
    assert(Rms(Slip,0,130,485)>2.*Rms(Grip,0,130,485));
    assert(std::equal(Slip.begin()+727*96,Slip.end(),Grip.begin()+727*96));
}

// Вычитаем голосовой тестовый сигнал из полного микса. Проверяем
// приглушение шумов, точные границы и расположение голоса в стерео.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    Audio Solo(Bed.size());
    assert(Dialogue::Overlay(Solo,L,Data.data(),Data.size()));
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    const auto Role=L.Part.Actor;
    const bool Left=Role==Voice::Utug;
    assert(A>600. && B>600. && (A>B)==Left);
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,L.StartMs,Slot,
        Left ? 65:55,Left ? 55:65};
    Audio Direct(Bed.size());
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()) && Direct==Solo);
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        const double Y=double(Out[N])-Solo[N];
        Residual+=Y*Y;
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0;
    std::puts("phase,called,caught,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    HaltTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        if (V.Waiting())
        {
            auto Later=V;
            Later.T=Take::WashSeconds+.1;
            assert(!Later.Audible() && Later.WashCycle()==1 && Foley::Sound(Later)!=Bed);
        }
        const int High=Peak(Bed);
        assert(High>90 && High<8000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[4]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Part=L.StartMs/Slot;
            assert(L.StartMs%Slot==0 && Part<V.Parts() && std::string_view(L.Part.Id)==V.Say(Part).Id);
            const auto Data=Probe(Slot,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            const auto Original=Data;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[Part]=CheckMix(Copy,Out,L,Data);
            assert(Original==Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000);
        if (V.Now==Phase::Lift || V.Now==Phase::Listen)
        {
            assert(!N && Track==Bed);
            const bool Lift=V.Now==Phase::Lift;
            const int Edges[]={0,Lift ? 1000:1100,Lift ? 1700:1184,1470,1554,3600};
            const int Porch[]={0,220,2600,3950,6270,6500};
            const int Count=Lift ? 3:5;
            int Start=0;
            for (int I=1;I<=Count;++I)
            {
                const int End=I==Count ? Span:!Lift && V.Pick==1 ? Porch[I]:Edges[I];
                std::printf("%s,%d,%d,%d,,,%d,%d,%d,%d,%.2f,%.2f,0.000\n",
                    Scene,V.Called,V.Caught,V.Pick,Start,End,High,HighMix,
                    Rms(Bed,0,Start,End),Rms(Bed,1,Start,End));
                Start=End;
            }
            ++Silent;
        }
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=First+Slot;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            assert(!W.Silent);
            ++Lines;--N;
            std::printf("%s,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Called,V.Caught,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==36 && Silent==5 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--steps")
    {
        Take V;V.Done=V.Caught=true;V.Pick=1;
        for (auto P:{Phase::Source,Phase::Listen})
        {
            V.Cut(P);
            const auto Samples=Foley::Sound(V);
            if (std::fwrite(Samples.data(),sizeof(int16_t),Samples.size(),stdout)!=Samples.size()) return 1;
        }
        return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--ticket")
    {
        Take V;V.Done=V.Caught=true;V.Pick=1;V.Cut(Phase::After);
        const auto Samples=Foley::Sound(V);
        constexpr size_t Count=4*1000*96;
        if (Samples.size()<Count) return 1;
        return std::fwrite(Samples.data(),sizeof(int16_t),Count,stdout)==Count ? 0:1;
    }
    if (argc!=1) return 2;
    Walk();
    Palm();
    Actions();
    Windows();
}
