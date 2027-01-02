// Дополнительная съёмка №37. Вместо дублей берём метки PCM16 LE, моно 24 кГц.
// Проверяются игровые очереди, не наличие записей и не качество озвучки.
#include "PosadkaWarmLines.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaWarm;
using namespace PosadkaWarm::Dialogue;
using Raw=std::vector<uint8_t>;
using P=Phase;
using V=Voice;
struct Expected
{
    P Scene;
    int Draft,Slot;
    const char* Key;
    V Role;
    int Start,Length;
};
constexpr Expected Cues[]={
    {P::Greeting,0,0,"m37_reel_hello",V::Tsarev,80,3120},
    {P::Unbox,0,0,"m37_reel_oven",V::Tsarev,80,2400},
    {P::Unbox,0,1,"m37_reel_crust",V::Utug,2600,2400},
    {P::Ponder,0,0,"m37_reel_think",V::Tsarev,550,3120},
    {P::Vow,0,0,"m37_reel_club",V::Utug,80,3000},
    {P::Call,0,0,"m37_reel_daisies",V::Utug,1100,1980},
    {P::TakeOne,1,0,"m37_reel_tea",V::Tsarev,80,3520},
    {P::TakeOne,2,0,"m37_reel_basket",V::Tsarev,80,3520},
    {P::TakeOne,3,0,"m37_reel_beat",V::Tsarev,80,3520}
};
static_assert(std::size(Cues)==std::size(Lines));

// Условный дубль с паузой. Разный знак у актёров позволяет обнаружить
// перестановку реплик даже при одновременном микшировании в одной очереди.
Raw Mark(const Line& L)
{
    Raw Bytes(size_t(L.LimitMs)*48);
    const uint16_t Bits=L.Role==V::Tsarev ? 10000:uint16_t(-10000);
    for (size_t I=200*48;I<Bytes.size();I+=2)
    {
        Bytes[I]=uint8_t(Bits);
        Bytes[I+1]=uint8_t(Bits>>8);
    }
    return Bytes;
}

void Check(const Expected& C)
{
    const auto* L=Select(C.Scene,C.Draft,C.Slot);
    assert(L && C.Key==std::string_view(L->Key) && L->Role==C.Role);
    assert(C.Start==L->StartMs && C.Length==L->LimitMs);
    assert(C.Start+C.Length<=std::lround(1000.*Take::Duration(C.Scene)));
    Take Run;
    Run.Cut(C.Scene);
    Run.Draft=C.Draft;
    Run.T=C.Start*.001;
    assert(Run.Speech()==L && Run.Caption() && Run.Speaker()==C.Role);
    assert(std::string_view(Run.Line())==L->Text && std::abs(Run.SpeechTime())<1.e-6f);
    assert(std::lround(1000.*Run.SpeechLength())==C.Length);
    Run.T=(C.Start+C.Length)*.001;
    assert(!Run.Caption());
    Run.T=0.;
    const auto Cue=Run.Sound();
    // Все остальные дубли отсутствуют, включая второго актёра при распаковке.
    const auto Bed=Foley::Sound(Cue);
    int Loads=0;
    const auto Absent=Render(Run,Cue,nullptr,[&](auto&,const Line& Item)
    {
        assert(&Item==Select(C.Scene,C.Draft,Loads));
        ++Loads;
        return false;
    });
    assert(Absent==Bed && Loads==(C.Scene==P::Unbox ? 2:1));
    assert(Absent.empty()==(C.Scene==P::Ponder));
    const auto Bytes=Mark(*L);
    int Found=0;
    const auto Mix=Render(Run,Cue,nullptr,[&](auto& Out,const Line& Item)
    {
        if (L!=&Item) return false;
        ++Found;
        return Overlay(Out,Item,Bytes.data(),Bytes.size());
    });
    assert(Found==1 && Mix.size()==size_t(std::lround(96000.*Take::Duration(C.Scene))));
    const auto At=[&](size_t I){return Bed.empty() ? 0:int(Bed.at(I));};
    // До первой ненулевой метки и после последней фон совпадает до отсчёта.
    const size_t Start=96*(C.Start+200),End=96*(C.Start+C.Length);
    for (size_t I=0;I<Start;++I) assert(Mix[I]==At(I));
    for (size_t I=End;I<Mix.size();++I) assert(Mix[I]==At(I));
    for (size_t I=Start+96*100;I<End-96*100;++I)
    {
        const int VoiceMark=C.Role==V::Tsarev ? (I%2 ? 5300:5800) : (I%2 ? -5800:-5300);
        assert(Mix[I]==At(I)/4+VoiceMark);
    }
    std::printf("%s,%d,%d,%d,%zu\n",C.Key,C.Start,C.Length,Loads,Mix.size()/2);
}

void Both()
{
    Take Run;
    Run.Cut(P::Unbox);
    int Calls=0;
    const auto Full=Render(Run,Run.Sound(),nullptr,[&](auto& Out,const Line& L)
    {
        assert(&L==Select(Run.Now,0,Calls));
        ++Calls;
        const auto Bytes=Mark(L);
        return Overlay(Out,L,Bytes.data(),Bytes.size());
    });
    assert(Calls==2);
    const auto Bed=Foley::Sound(Run.Sound());
    assert(Full[900*96]==Bed[900*96]/4+5800 && Full[3100*96+1]==Bed[3100*96+1]/4-5800);
    // Защёлка и пауза между актёрами остаются вне обеих реплик.
    assert(std::equal(Full.begin()+2480*96,Full.begin()+2600*96,Bed.begin()+2480*96));
}

void Rejections()
{
    assert(!Select(P::Unbox,0,-1) && !Select(P::Unbox,0,2));
    for (int Draft:{-1,0,4}) assert(!Select(P::TakeOne,Draft));
    const auto L=*Select(P::Greeting,0);
    auto Data=Mark(L);
    const Stereo Bed(3600*96,738);
    auto Mix=Bed;
    auto Invalid=L;
    Invalid.Role=V::Kasper;
    assert(!Overlay(Mix,Invalid,Data.data(),Data.size()));
    Invalid=L;Invalid.StartMs=481;
    assert(!Overlay(Mix,Invalid,Data.data(),Data.size()));
    assert(!Overlay(Mix,L,nullptr,Data.size()));
    Data.resize(Data.size()+2);
    for (size_t Bytes:{size_t(4798),Data.size()-3,Data.size()})
        assert(!Overlay(Mix,L,Data.data(),Bytes));
    Data.resize(Data.size()-2);
    Data[0]=255;Data[1]=127;
    assert(!Overlay(Mix,L,Data.data(),Data.size()));
    std::copy_n("RIFF",4,Data.begin());
    assert(!Overlay(Mix,L,Data.data(),Data.size()));
    std::fill(Data.begin(),Data.end(),0);
    assert(!Overlay(Mix,L,Data.data(),Data.size()) && Bed==Mix);
    for (P Scene:{P::Edit,P::Watch,P::Squint,P::Wait})
    {
        Take Run;
        Run.Cut(Scene);
        assert(!Run.Speech());
        const auto Track=Render(Run,Run.Sound(),nullptr,[](auto&,const Line&){assert(false);return false;});
        assert(Scene==P::Edit ? Track.empty():Track==Foley::Sound(Run.Sound()));
    }
}
}

int main()
{
    std::puts("key,start_ms,limit_ms,requests,frames");
    for (const auto& C:Cues) Check(C);
    Both();
    Rejections();
}
