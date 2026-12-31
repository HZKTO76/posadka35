// №62. Стерео из проекта. В речевых окнах только искусственный сигнал для проверки.
#include "TourTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaTour;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
using Dialogue::Limit;

Tape Probe(int Ms,int Freq)
{
    Tape Data(48*Ms);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Value=uint16_t(std::lround(11900.*std::sin(PosadkaCafe::WindowSound::Tau*Freq*double(I)/48000.)));
        Data[I]=uint8_t(Value);Data[I+1]=uint8_t(Value>>8);
    }
    return Data;
}

int Peak(const Audio& P)
{
    int High=0;
    for (int V:P) High=std::max(High,std::abs(V));
    return High;
}

double Rms(const Audio& A,int Ch,int First,int End)
{
    double Sum=0;
    for (int I=First*48;I<End*48;++I)
    {
        const double V=A.at(I*2+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48*(End-First)));
}

void Bad(const Audio& Base,const Dialogue::Line& L)
{
    auto Out=Base;
    const auto Check=[&](const Tape& Data)
    {
        assert(!Dialogue::Overlay(Out,L,Data.data(),Data.size()) && Out==Base);
    };
    Check({});
    Check(Probe(99,1200));
    Check(Probe(Limit+1,400));
    Check(Tape(4800));
    auto Data=Probe(100,400);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Limit+1,int(Base.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()) && Out==Base);
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Измеряем прохождение через динамик Вики без вклада ресторанного фона.
double Level(Voice Role,int Freq)
{
    Audio Out(96*Limit);
    const auto Data=Probe(350,Freq);
    assert(Dialogue::Overlay(Out,{{Role,"probe",""},0},Data.data(),Data.size()));
    return Rms(Out,0,40,290);
}

void Contacts()
{
    Take V;
    V.Cut(Phase::Entry);
    const auto Tea=Foley::Sound(V);
    assert(Rms(Tea,0,151,981)>2.*Rms(Tea,0,1220,1380));
    assert(Rms(Tea,0,1460,1490)>Rms(Tea,1,1460,1490));
    for (auto P:{Phase::Poster,Phase::Ledger,Phase::Phone})
    {
        V.Cut(P);
        const auto Touch=Foley::Sound(V);
        const int Near=P==Phase::Phone ? 0:1;
        assert(Rms(Touch,Near,740,766)>3.*Rms(Touch,Near,674,700));
        assert(Rms(Touch,Near,740,766)>Rms(Touch,1-Near,740,766));
        if (P==Phase::Ledger) assert(Rms(Touch,1,1350,1500)>2.*Rms(Touch,1,1660,1810));
    }
    V.Cut(Phase::Reveal);
    const auto Call=Foley::Sound(V);
    assert(Rms(Call,0,1050,1370)>3.*Rms(Call,0,1860,2140));
    V.Cut(Phase::Stamp);
    const auto Press=Foley::Sound(V);
    assert(Press.size()==1400*96 && Foley::StampMs==900);
    assert(Rms(Press,1,900,929)>2.*Rms(Press,1,855,884));
    assert(Rms(Press,1,900,929)>Rms(Press,0,900,929));
    V.Slip=1;V.Cut(Phase::Torn);
    const auto Stamp=Foley::Sound(V);
    V.Slip=2;V.Cut(Phase::Lost);
    const auto Smear=Foley::Sound(V);
    assert(Rms(Smear,1,445,530)>2.*Rms(Stamp,1,445,530));
    V.Pick=3;V.Cut(Phase::Review);
    auto Base=Foley::Sound(V);
    V.Knock=true;
    auto Echo=Foley::Sound(V);
    assert(std::equal(Base.begin(),Base.begin()+Limit*96,Echo.begin()));
    for (int At:{2400,3200})
        assert(Rms(Echo,0,At,At+45)>2.*Rms(Base,0,At,At+45));
    V.Pick=1;
    Echo=Foley::Sound(V);
    V.Knock=false;
    assert(Echo==Foley::Sound(V));
    assert(Level(Voice::Vika,900)>2.*Level(Voice::Vika,60));
    assert(Level(Voice::Vika,900)>1.5*Level(Voice::Vika,9500));
    assert(Level(Voice::Tsarev,9500)>Level(Voice::Vika,9500));
}
}

int main()
{
    std::set<std::string_view> Seen;
    int Lines=0,Stamps=0;
    std::puts("phase,pick,key,actor,start_ms,end_ms,fx_peak,mix_peak,test_l,test_r");
    TourTakes([&](const char* Scene,const Take& V)
    {
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Foley::SpanMs(V))*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (Bed.empty()) {assert(!V.Parts() && V.Now!=Phase::Stamp);return;}
        const int High=Peak(Bed);
        assert(High>300 && High<23000);
        assert(!Bed[0] && !Bed[1] && !Bed.back() && !Bed[Bed.size()-2]);
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const auto Role=L.Part.Actor;
            assert(L.StartMs==N*Limit && std::string_view(L.Part.Id)==V.Say(N).Id);
            const auto Data=Probe(Limit,487+N*457);
            if (Seen.insert(L.Part.Id).second) Bad(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            const int I=L.StartMs*96,J=I+int(Data.size())*2;
            assert(std::equal(Copy.begin(),Copy.begin()+I,Out.begin()));
            assert(std::equal(Copy.begin()+J,Copy.end(),Out.begin()+J));
            assert(!std::equal(Copy.begin()+I,Copy.begin()+J,Out.begin()+I));
            const int First=L.StartMs,End=First+Limit;
            const double A=Rms(Out,0,First,End),B=Rms(Out,1,First,End);
            assert(A>1800. && B>1800.);
            assert(Role==Voice::Tsarev ? B>A:A>B);
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f\n",
                        Scene,V.Pick,L.Part.Id,Dialogue::Actor(Role),First,End,High,Peak(Out),A,B);
            ++N;
            return true;
        });
        assert(Peak(Track)<30000);
        assert(N==V.Parts());
        Lines+=N;
        if (V.Now==Phase::Stamp)
        {
            assert(!N && Track==Bed);
            std::printf("%s,%d,,fx,0,%d,%d,%d,0,0\n",Scene,V.Pick,Foley::SpanMs(V),High,High);
            ++Stamps;
        }
    });
    assert(Lines==52 && Stamps==3 && Seen.size()==std::size(Sheet));
    Contacts();
}
