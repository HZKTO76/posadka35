// №80. ./ReelSound > reel-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "ReelTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaReel;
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

// Два интерактивных окна. События по нажатию не перезапускают основную очередь.
void Windows()
{
    static_assert(Foley::SearchMs==3600 && Foley::FlashMs==3600 && Foley::SeatMs==1000 &&
                  Foley::SeatEndMs==1800 && Foley::RelayMs==800 && Foley::StampMs==1200 && Foley::StampEndMs==2000);
    for (Phase P:{Phase::Search,Phase::Flash})
    {
        Take V;V.Cut(P);
        const bool Find=P==Phase::Search;
        const auto Bed=Foley::Sound(V);
        const auto Hall=Foley::Detail::Hall(3600,int(P)*574061);
        const int Start=Find ? 1000:1200,End=Find ? 1800:2000;
        const int Event=Find ? 1000:800;
        assert(std::equal(Bed.begin(),Bed.begin()+Event*96,Hall.begin()));
        if (!Find)
            assert(std::equal(Bed.begin()+Start*96,Bed.begin()+End*96,Hall.begin()+Start*96));
        for (int Ch:{0,1})
        {
            assert(Rms(Bed,Ch,Event,Event+25)>4.*Rms(Hall,Ch,Event,Event+25));
            if (Find)
            {
                assert(Rms(Bed,Ch,1180,1570)>2.*Rms(Hall,Ch,1180,1570));
                assert(Rms(Bed,Ch,1800,1830)>4.*Rms(Hall,Ch,1800,1830));
            }
            else
            {
                const auto Quiet=Rms(Bed,Ch,1200,2000);
                assert(Quiet>40. && Rms(Bed,Ch,900,1100)>2.*Quiet && Rms(Bed,Ch,2100,2400)>1.45*Quiet);
            }
        }
        for (int Hz:{30,60,120})
        {
            const int On=Start*Hz/1000,Off=End*Hz/1000;
            for (int Press:{On-1,On,Off-1,Off})
            {
                Take Run=V;
                const bool Hit=Press>=On && Press<Off;
                for (int N=0;N<36*Hz/10;++N)
                {
                    assert(Run.Now==P && !Run.Audible());
                    assert(Run.Window()==(N>=On && N<Off && !(Hit && N>Press)));
                    Run.Advance(1./Hz,0,N==Press);
                    if (N==Press) assert(Bed==Foley::Sound(Run));
                }
                assert(Run.Now==(Find ? Phase::Choice:Phase::After));
                assert(Run.Caught==(Find && Hit) && Run.Shot==(!Find && Hit));
            }
        }
    }
}

void CameraAndCar()
{
    const auto Click=Foley::Click();
    assert(Click.size()==172*96 && Peak(Click)>2100 && Peak(Click)<12000);
    for (int Ch:{0,1})
    {
        const double Near=Rms(Click,Ch,0,3),Return=Rms(Click,Ch,39,42);
        assert(Near>900. && Return>450. && Near>Return && Return>2.*Rms(Click,Ch,73,76));
        assert(!Rms(Click,Ch,161,172));
    }
    Take V;V.Cut(Phase::Flash);
    auto Mix=Foley::Sound(V);
    for (size_t I=0;I<Click.size();++I)
    {
        auto& Sample=Mix.at(1400*96+I);
        Sample=Foley::Detail::MixPcm(Sample,Click[I]);
    }
    assert(Peak(Mix)<18000);
    V.Cut(Phase::After);
    auto Street=Foley::Sound(V);
    const auto Room=Foley::Detail::Hall(12000,int(V.Now)*574061);
    for (size_t I=0;I<Street.size();++I) Street[I]-=Room[I];
    assert(Rms(Street,0,4950,5400)>1.5*Rms(Street,1,4950,5400));
    assert(Rms(Street,1,7210,7680)>1.5*Rms(Street,0,7210,7680));
    for (int Ch:{0,1})
    {
        assert(!Rms(Street,Ch,0,3200) && !Rms(Street,Ch,9000,12000));
        assert(Rms(Street,Ch,5610,6410)>125.);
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

// Сравниваем с чистой речью напрямую из общего микшера без фильтра.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const bool Left=L.Part.Actor==Voice::Utug;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(L.Part.Actor),L.Part.Text,0,Slot,
        Left ? 65:55,Left ? 55:65};
    Audio Solo(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Solo,Mic,Data.data(),Data.size()));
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
    int Lines=0,Silent=0;
    const auto Data=Probe(Slot);
    std::puts("phase,stub,caught,shot,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    ReelTakes([&](const char* Scene,const Take& V,const auto&)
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
        assert(High>90 && High<13500);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[4]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Part=L.StartMs/Slot;
            assert(Part==N && L.StartMs%Slot==0 && Part<V.Parts() && std::string_view(L.Part.Id)==V.Say(Part).Id);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[Part]=CheckMix(Copy,Out,L,Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000 && N==V.Parts());
        const auto Log=[&](int Start,int End,Word W,double DuckDb)
        {
            std::printf("%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Stub,V.Caught,V.Shot,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                Start,End,High,HighMix,Rms(Track,0,Start,End),Rms(Track,1,Start,End),DuckDb);
        };
        if (V.Now==Phase::Search || V.Now==Phase::Flash)
        {
            assert(!N && Track==Bed);
            const bool Search=V.Now==Phase::Search;
            const int On=Search ? 1000:1200,Off=Search ? 1800:2000;
            Log(0,On,Quiet,0.);Log(On,Off,Quiet,0.);Log(Off,Span,Quiet,0.);
            ++Silent;
        }
        for (int I=0;I<N;++I)
        {
            assert(!V.Say(I).Silent);
            Log(I*Slot,(I+1)*Slot,V.Say(I),Duck[I]);
            ++Lines;
        }
    });
    assert(Lines==116 && Silent==12 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Windows();
    CameraAndCar();
    Slots();
}
