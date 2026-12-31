// №60. Стерео из проекта. В речевых окнах только искусственный сигнал для проверки.
#include "SuiteTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaSuite;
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

// Измеряем прохождение через динамик Вики без вклада гостиничного фона.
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
    V.Cut(Phase::Card);
    const auto Right=Foley::Sound(V);
    V.Utug=true;
    const auto Left=Foley::Sound(V);
    for (int At:{740,1220,1800})
    {
        assert(Rms(Left,0,At,At+40)>Rms(Left,1,At,At+40));
        assert(Rms(Right,1,At,At+40)>Rms(Right,0,At,At+40));
    }
    V.Cut(Phase::Wrong);
    const auto Denied=Foley::Sound(V);
    V.Pick=1;
    V.Cut(Phase::Answer);
    const auto Valid=Foley::Sound(V);
    for (const auto* Bed:{&Valid,&Denied})
        assert(Rms(*Bed,0,318,370)>4.*Rms(*Bed,0,209,265));
    assert(Rms(Denied,0,460,495)>3.*Rms(Valid,0,460,495));
    V.Cut(Phase::Support);
    for (int Pick:{1,2})
    {
        V.Pick=Pick;V.Helped=false;
        const auto Wait=Foley::Sound(V);
        V.Helped=true;
        const auto Help=Foley::Sound(V);
        for (int At:{0,800})
        {
            assert(Rms(Help,0,At,At+40)>Rms(Help,1,At,At+40));
            assert(Rms(Help,0,At,At+40)>3.*Rms(Wait,0,At,At+40));
            const int I=At+163,J=At+213;
            // Вибрация телефона длиннее удара костяшками.
            if (Pick==2) assert(Rms(Help,0,I,J)>4.*Rms(Wait,0,I,J));
            else assert(Rms(Help,0,I,J)<2.*Rms(Wait,0,I,J));
        }
        assert(std::equal(Help.begin()+400*96,Help.begin()+800*96,Wait.begin()+400*96));
        assert(std::equal(Help.begin()+1200*96,Help.begin()+2400*96,Wait.begin()+1200*96));
    }
    assert(Level(Voice::Vika,900)>2.*Level(Voice::Vika,60));
    assert(Level(Voice::Vika,900)>1.5*Level(Voice::Vika,9500));
    assert(Level(Voice::Tsarev,9500)>Level(Voice::Vika,9500));
}
}

int main()
{
    std::set<std::string_view> Seen,Messages;
    int Lines=0,Texts=0;
    std::puts("phase,pick,key,actor,start_ms,end_ms,fx_peak,mix_peak,test_l,test_r");
    SuiteTakes([&](const char* Scene,const Take& V)
    {
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(V.Parts())*96*Limit);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!V.Parts()) return;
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
            assert(Role==Voice::Utug ? A>B:B>A);
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f\n",
                        Scene,V.Pick,L.Part.Id,Dialogue::Actor(Role),First,End,High,Peak(Out),A,B);
            ++N;
            return true;
        });
        assert(Peak(Track)<30000);
        if (V.Pick!=2 || !V.InRoom())
        {
            Lines+=N;
            assert(N==V.Parts());
            return;
        }
        assert(N==0 && Track==Bed);
        const auto Data=Probe(460,710);
        auto Copy=Bed;
        for (int I=0;I<V.Parts();++I)
        {
            const auto Part=V.Say(I);
            const int Start=I*Limit;
            assert(Part.Silent && !Dialogue::Overlay(Copy,{Part,Start},Data.data(),Data.size()) && Copy==Bed);
            Messages.insert(Part.Id);
            ++Texts;
            if (I || V.Now!=Phase::Support)
                assert(Rms(Bed,0,Start+780,Start+838)>4.*Rms(Bed,0,Start+392,Start+458));
            std::printf("%s,%d,%s,text,%d,%d,%d,%d,0,0\n",
                        Scene,V.Pick,Part.Id,Start,Start+Limit,High,High);
        }
    });
    assert(Lines==39 && Seen.size()==33 && Texts==16 && Messages.size()==14);
    assert(Seen.size()+Messages.size()==std::size(Sheet));
    Contacts();
}
