// c++ -std=c++20 -O1 -ISource/Posadka35 Tests/ChapterCues.cpp Source/Posadka35/PosadkaMaster.cpp -o ChapterCues
// Из unreal/. ./ChapterCues > cues.csv && python3 -B Tests/ChapterCues.py cues.csv
#include "ChapterCues.h"
#include "PosadkaDuetSound.h"
#include "PosadkaSpareSound.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>

namespace
{
using namespace PosadkaChapterCues;
using Text=std::string_view;
std::set<std::tuple<int,int,int,Text>> Seen;
int Events=0,Silent=0;

// Проверяем длину настоящего стереофона один раз на звуковое событие.
template<class Event>
int Duration(Event E)
{
    static std::map<Event,int> Cache;
    if (!Cache.contains(E))
    {
        const auto Bed=Sound(E);
        assert(!Bed.empty() && Bed.size()%96==0);
        Cache[E]=int(Bed.size()/96);
    }
    return Cache.at(E);
}

Text Cast(Text Title)
{
    if (Title=="УТЮГ") return "Utug";
    if (Title=="ЦАРЁВ") return "Tsarev";
    if (Title=="МАМА") return "Mama";
    if (Title=="ХАЛИФАКС" || Title=="ЗАПИСЬ") return "Halifax";
    if (Title=="КАССА") return "Cashier";
    if (Title=="ВАЙПЕР") return "Viper";
    if (Title=="ДЮША") return "Dyusha";
    if (Title=="СОСЕДКА") return "Neighbour";
    assert(Title.empty() || Title=="ПАУЗА");
    return {};
}

template<class Take,std::size_t N>
void Verify(Take V,int Chapter,int Length,const char* const (&Names)[N])
{
    using P=decltype(V.Now);
    static_assert(N==int(P::Review)+1);
    const int Offset=int(V.T*1000.);
    const auto Cues=Lines(V);
    ++Events;
    Silent+=Cues.empty();
    int Tail=0;
    for (const auto& C:Cues)
    {
        assert(C.Key && C.Speaker && C.Text && C.Text[0] && C.StartMs>=Tail && C.LimitMs>0);
        Tail=C.StartMs+C.LimitMs;
        assert(Tail<=Length);
        const auto Time=Offset+C.StartMs;
        for (int At:{Time,Time+C.LimitMs-1})
        {
            V.T=At*.001;
            assert(Cast(V.Who())==C.Speaker && Text(V.Line())==C.Text);
        }
        if (Time)
        {
            V.T=(Time-1)*.001;
            assert(Text(V.Line())!=C.Text);
        }
        if (Seen.emplace(Chapter,int(V.Now),Time,C.Key).second)
            std::printf("%d,%s,%d,%d,%d,%d,%s,%s,\"%s\"\n",Chapter,Names[int(V.Now)],
                Time,C.StartMs,C.LimitMs,C.Chapter,C.Key,C.Speaker,C.Text);
    }
    // Каждая фраза занимает целое окно титров с полями под паузы.
    // Сопоставляем каждый кадр с последней начавшейся репликой.
    for (int Hz:{30,60,120})
    {
        std::size_t I=0;
        for (int Frame=0;Frame*1000<Length*Hz;++Frame)
        {
            V.T=Offset*.001+double(Frame)/Hz;
            while (I<Cues.size() && Cues[I].StartMs*Hz<=Frame*1000) ++I;
            const auto Role=Cast(V.Who());
            if (Role.empty())
            {
                assert(!I || Frame*1000>=Hz*(Cues[I-1].StartMs+Cues[I-1].LimitMs));
                continue;
            }
            assert(I && Role==Cues[I-1].Speaker && Text(V.Line())==Cues[I-1].Text);
        }
    }
}

void Check(const PosadkaDuet::Take& V)
{
    const char* Names[]{"Idle","Arrival","Choose","Brief","Start","Miss","Play","Call","Close","Review"};
    Verify(V,41,Duration(V.Sound()),Names);
}
void Check(const PosadkaMothersYard::Take& V)
{
    const char* Names[]{"Idle","Arrival","Lift","Pin","Miss","Open","Ask","Choose","Talk","Key","Leave","Review"};
    Verify(V,42,Duration(V.Sound()),Names);
}
void Check(const PosadkaWall::Take& V)
{
    const char* Names[]{"Idle","Arrival","Select","Listen","Miss","Voices","Choose","Copy","Walk","Preview","Review"};
    Verify(V,43,Duration(V.Sound()),Names);
}
void Check(const PosadkaLatch::Take& V)
{
    using W=PosadkaWall::Event;
    const char* Names[]{"Idle","Arrival","Choose","Replay","Warn","Wait","First","Miss","Second",
        "Answer","Tray","Exit","Review"};
    const bool Replay=V.Now==PosadkaLatch::Phase::Replay;
    if (Replay) assert(Lines(V).size()==(V.Edited ? 1u:2u));
    Verify(V,44,Replay ? Duration(V.Edited ? W::Edit:W::Full):Duration(V.Sound()),Names);
}
void Check(const PosadkaSpare::Take& V)
{
    const char* Names[]{"Idle","Arrival","Table","Inspect","Return","Offer","Roll","Miss","Listen",
        "Choose","Hand","Exit","Review"};
    Verify(V,45,Duration(V.Sound()),Names);
}
void Check(const PosadkaSiding::Take& V)
{
    const char* Names[]{"Idle","Call","Hold","Choose","Preview","Play","Answer","Review"};
    const auto E=ChapterCueTests::Event(V);
    if (V.Tape()) assert(Lines(V).size()==(E==PosadkaSiding::Event::Gap ? 0u:1u));
    Verify(V,46,Duration(E),Names);
}

template<class Take>
void Menus(Take V)
{
    using P=decltype(V.Now);
    for (int I=int(P::Idle);I<=int(P::Review);++I)
    {
        V.Cut(P(I));
        if constexpr (requires { V.Audible(); })
        {
            if (V.Audible()) continue;
            if constexpr (requires { P::Replay; }) if (V.Now==P::Replay) continue;
        }
        else if (V.Now!=P::Idle && V.Now!=P::Choose && V.Now!=P::Review) continue;
        assert(Lines(V).empty());
    }
}
}

int main()
{
    Menus(PosadkaDuet::Take{});Menus(PosadkaMothersYard::Take{});Menus(PosadkaWall::Take{});
    Menus(PosadkaLatch::Take{});Menus(PosadkaSpare::Take{});Menus(PosadkaSiding::Take{});
    std::puts("scene,phase,phase_ms,start_ms,limit_ms,chapter,key,speaker,text");
    ChapterCueTests::Visit([](const auto& V){Check(V);});
    assert(Silent>0);
    std::fprintf(stderr,"ChapterCues: %d events, %d silent, %zu distinct windows\n",Events,Silent,Seen.size());
}
