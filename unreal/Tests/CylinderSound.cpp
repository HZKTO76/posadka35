// №61. Шумы, панорама голосов и защита очереди от повреждённых дублей.
#include "../Source/Posadka35/PosadkaCylinderLines.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaCylinder;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;

Tape Probe(int Ms,int Hz)
{
    Tape Bytes(48*Ms);
    for (size_t I=0;I<Bytes.size();I+=2)
    {
        const auto Bits=uint16_t(std::lround(12700.*std::sin(PosadkaCafe::WindowSound::Tau*Hz*double(I)/48000.)));
        Bytes[I]=uint8_t(Bits);
        Bytes[I+1]=uint8_t(Bits>>8);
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
    assert(!Dialogue::Overlay(Out,{Part(Event::None)},Bytes.data(),Bytes.size()));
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
    const auto C=Part(E);
    const auto Bed=Foley::Sound(E);
    assert(Bed.size()==size_t(Foley::SpanMs(E))*96 && Bed==Foley::Sound(E));
    assert(Bed[0]==0 && Bed[1]==0 && Bed.back()==0 && Bed[Bed.size()-2]==0);
    const int Top=Peak(Bed);
    assert(Top>400 && Top<25000);
    int Loads=0;
    assert(Render(E,[&](Audio&,const Slot&){++Loads;return false;})==Bed);
    assert(Loads==int(C.Role!=Voice::None));
    if (!Loads)
    {
        assert(Bed.size()==400*96);
        assert(Rms(Bed,1,0,399)>Rms(Bed,0,0,399));
        auto Copy=Bed;
        const auto Data=Probe(100,480);
        assert(!Overlay(Copy,{C},Data.data(),Data.size()) && Copy==Bed);
        std::printf("%s,,400,%d,%.2f,%.2f,0,0\n",E==Event::Kept ? "Kept":"Missed",
            Top,Rms(Bed,0,0,400),Rms(Bed,1,0,400));
        return;
    }
    assert(Rms(Bed,0)>5. && Rms(Bed,1)>5.);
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
    if (C.Role==Voice::Tsarev) assert(Left>1.16*Right);
    else assert(Right>1.16*Left);
    if (E==Event::Song)
    {
        // Проверяем тот же ритм и уровень двух ударов в гостинице.
        PosadkaSuite::Take Room;
        Room.Pick=1;Room.Helped=true;Room.Cut(PosadkaSuite::Phase::Support);
        const auto Hotel=PosadkaSuite::Foley::Sound(Room);
        const auto Ambience=PosadkaSuite::Foley::Detail::Ambience(Room);
        for (size_t I=0;I<Bed.size();++I)
            assert(std::abs(int(Hotel[I])-Ambience[I]-Bed[I])<=1 || I>=2504*96);
        assert(Rms(Bed,0,0,50)>Rms(Bed,0,800,850) && Rms(Bed,0,800,850)>1100.);
        assert(!Rms(Bed,0,320,800));
    }
    std::printf("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f\n",C.Key,Actor(C.Role),DurationMs,
        Top,Rms(Bed,0),Rms(Bed,1),Left,Right);
}
}

int main()
{
    using namespace PosadkaCylinder;
    for (const auto E:{Event::None,Event(-1),Event(99)})
    {
        const auto Out=Dialogue::Render(E,[](Audio&,const Dialogue::Slot&){assert(false);return false;});
        assert(Out.empty());
    }
    std::puts("key,speaker,duration_ms,foley_peak,foley_l,foley_r,probe_l,probe_r");
    for (int I=1;I<=int(Event::Bad);++I) Check(Event(I));
    assert(Peak(Foley::Sound(Event::Kept))>Peak(Foley::Sound(Event::Missed)));
}
