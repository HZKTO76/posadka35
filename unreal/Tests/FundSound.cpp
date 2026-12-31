// №59. Стерео из проекта. В речевых окнах только искусственный сигнал для проверки.
#include "FundTakes.h"
#include "../Source/Posadka35/PosadkaFundHorn.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaFund;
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

// Измеряем прохождение через динамик Ромы без вклада гаражного фона.
double Level(Voice Role,int Freq)
{
    Audio Out(96*Limit);
    const auto Data=Probe(350,Freq);
    assert(Dialogue::Overlay(Out,{{Role,"probe",""},0},Data.data(),Data.size()));
    return Rms(Out,0,40,290);
}

void Signals()
{
    using Foley::Horn;
    assert(Horn(-1).empty() && Horn(4).empty());
    const auto Miss=Horn(0),First=Horn(1),Long=Horn(2),Pair=Horn(3);
    assert(Miss.size()==74*48 && First.size()==139*48 && Long.size()==204*48 && Pair.size()==409*48);
    for (const auto* V:{&Miss,&First,&Long,&Pair})
        assert(!V->front() && !V->back() && Peak(*V)>2000 && Peak(*V)<16000);
    assert(Peak(Miss)<Peak(First));
    assert(std::equal(First.begin(),First.end(),Pair.begin()));
    assert(std::all_of(Pair.begin()+139*48,Pair.begin()+205*48,[](int X){return X==0;}));
    assert(std::equal(Long.begin(),Long.end(),Pair.begin()+205*48));
}

void Contacts()
{
    Take V;
    V.Pick=1;
    V.Cut(Phase::Answer);
    const auto Keep=Foley::Sound(V);
    V.Pick=2;
    const auto Club=Foley::Sound(V);
    V.Pick=3;
    assert(Club==Foley::Sound(V));
    // Клавиша калькулятора, печать, скольжение договора, отпускание ключа.
    for (int At:{680,950,2400,3594,3680})
        assert(Rms(Club,1,At,At+16)>Rms(Club,1,At-58,At-42)*1.15);
    assert(std::equal(Club.begin(),Club.begin()+2400*96,Keep.begin()));
    assert(!std::equal(Club.begin()+2400*96,Club.begin()+3900*96,Keep.begin()+2400*96));
    assert(std::equal(Club.begin()+3900*96,Club.end(),Keep.begin()+3900*96));
    V.Cut(Phase::Inspect);V.Item=1;
    const auto Cash=Foley::Sound(V);
    V.Item=2;
    const auto Key=Foley::Sound(V);
    assert(Rms(Cash,0,700,765)>Rms(Cash,1,700,765));
    assert(Rms(Key,1,1640,1710)>Rms(Key,0,1640,1710));
    assert(Level(Voice::Roma,900)>2.*Level(Voice::Roma,60));
    assert(Level(Voice::Roma,900)>1.5*Level(Voice::Roma,9500));
    assert(Level(Voice::Tsarev,9500)>Level(Voice::Roma,9500));
}
}

int main()
{
    std::set<std::string_view> Seen;
    std::puts("phase,pick,key,actor,start_ms,end_ms,fx_peak,mix_peak,test_l,test_r");
    FundTakes([&](const char* Scene,const Take& V)
    {
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(V.Parts())*96*Limit);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!V.Parts()) return;
        const int High=Peak(Bed);
        assert(High>600 && High<23000);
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
            assert(Role==Voice::Utug ? A>B:B>A);
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f\n",
                        Scene,V.Pick,L.Part.Id,Dialogue::Actor(Role),First,End,High,Peak(Out),A,B);
            ++N;
            return true;
        });
        assert(N==V.Parts() && Peak(Track)<30000);
    });
    assert(Seen.size()==std::size(Sheet));
    Contacts();
    Signals();
}
