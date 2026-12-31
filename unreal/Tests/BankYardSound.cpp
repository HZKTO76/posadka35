// №53. Шумы, панорама голосов и защита очереди от повреждённых дублей.
#include "../Source/Posadka35/PosadkaBankYardLines.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaBankYard;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;

Tape Probe(int Ms,int Hz)
{
    Tape Bytes(48*Ms);
    for (size_t I=0;I<Bytes.size();I+=2)
    {
        const auto Word=uint16_t(std::lround(12700.*std::sin(PosadkaCafe::WindowSound::Tau*Hz*double(I)/48000.)));
        Bytes[I]=uint8_t(Word);
        Bytes[I+1]=uint8_t(Word>>8);
    }
    return Bytes;
}

double Rms(const Audio& A,int Channel,int Start=0,int End=DurationMs)
{
    assert(Start>=0 && End>Start && End<=DurationMs);
    double Sum=0.;
    for (int I=48*Start;I<48*End;++I)
    {
        const int V=A.at(2*I+Channel);
        Sum+=double(V)*V;
    }
    return std::sqrt(Sum/(48*(End-Start)));
}

int Peak(const Audio& A)
{
    int P=0;
    for (int V:A) P=std::max(P,std::abs(V));
    return P;
}

void Bad(const Audio& Base,const Dialogue::Slot& L)
{
    Audio Out=Base;
    const auto Reject=[&](const Tape& Bytes)
    {
        assert(!Dialogue::Overlay(Out,L,Bytes.data(),Bytes.size()) && Out==Base);
    };
    Reject({});
    Reject(Probe(99,540));
    Reject(Probe(DurationMs+1,540));
    Reject(Tape(4800));
    auto Bytes=Probe(100,540);
    assert(!Dialogue::Overlay(Out,L,nullptr,Bytes.size()));
    assert(!Dialogue::Overlay(Out,{L.Part,-1},Bytes.data(),Bytes.size()));
    assert(!Dialogue::Overlay(Out,{L.Part,1},Bytes.data(),Bytes.size()));
    assert(!Dialogue::Overlay(Out,{Say(Event::None)},Bytes.data(),Bytes.size()));
    assert(Out==Base);
    Bytes[1]=128;Bytes[0]=0;Reject(Bytes);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Bytes.begin());Reject(Bytes);
    }
    Bytes.pop_back();Reject(Bytes);
}

void Check(Event E)
{
    using namespace Dialogue;
    const auto C=Say(E);
    const auto Bed=Foley::Sound(E);
    assert(Bed.size()==DurationMs*96 && Bed==Foley::Sound(E));
    assert(Bed[0]==0 && Bed[1]==0 && Bed.back()==0 && Bed[Bed.size()-2]==0);
    const int Top=Peak(Bed);
    assert(Top>400 && Top<25000 && Rms(Bed,0)>90. && Rms(Bed,1)>90.);
    assert(Render(E,[](Audio&,const Slot&){return false;})==Bed);
    Bad(Bed,{C});
    const auto PlayTone=[&](int Hz,int Time)
    {
        const auto Bytes=Probe(Time,Hz);
        int Loaded=0;
        const auto Track=Render(E,[&](Audio& Out,const Slot& L)
        {
            assert(std::string_view(L.Part.Key)==C.Key && L.Part.Role==C.Role && L.StartMs==0);
            ++Loaded;
            const bool Ok=Overlay(Out,L,Bytes.data(),Bytes.size());
            assert(Ok);
            return Ok;
        });
        assert(Loaded==1 && Track.size()==Bed.size() && Peak(Track)<32767);
        assert(std::equal(Track.begin()+Time*96,Track.end(),Bed.begin()+Time*96));
        assert(!std::equal(Track.begin(),Track.begin()+96*10,Bed.begin()));
        assert(!std::equal(Track.begin()+(Time-10)*96,Track.begin()+Time*96,Bed.begin()+(Time-10)*96));
        return Track;
    };
    PlayTone(1000,100);
    const auto Full=PlayTone(1000,DurationMs);
    const double Left=Rms(Full,0),Right=Rms(Full,1);
    if (C.Role==Voice::Utug) assert(Left>1.16*Right);
    else assert(Right>1.12*Left);
    if (E==Event::Call)
    {
        assert(Rms(Bed,1,30,110)>4.*Rms(Bed,1,510,590));
        assert(Right>2.*Rms(PlayTone(50,DurationMs),1));
        assert(Right>1.4*Rms(PlayTone(9100,DurationMs),1));
    }
    if (E==Event::Bypass)
        for (int I=0;I<4;++I)
        {
            const int At=111+I*343;
            assert(Rms(Bed,0,At,At+16)>2.*Rms(Bed,0,At+175,At+191));
        }
    if (E==Event::Live || E==Event::MissingSub)
        assert(Rms(Bed,0,383,420)>2.*Rms(Bed,0,871,908));
    if (E==Event::MissingKit) assert(Rms(Bed,0,383,420)<480.);
    std::printf("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f\n",C.Key,Actor(C.Role),DurationMs,
        Top,Rms(Bed,0),Rms(Bed,1),Left,Right);
}
}

int main()
{
    using namespace PosadkaBankYard;
    for (const auto E:{Event::None,Event(-1),Event(99)})
    {
        const auto Out=Dialogue::Render(E,[](Audio&,const Dialogue::Slot&){assert(false);return false;});
        assert(Out.empty());
    }
    std::puts("key,speaker,duration_ms,foley_peak,foley_l,foley_r,probe_l,probe_r");
    for (int I=1;I<=int(Event::Arrive);++I) Check(Event(I));
}
