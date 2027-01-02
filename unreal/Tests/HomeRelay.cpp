// №34. Из unreal/ собрать с Source/Posadka35/PosadkaMaster.cpp.
// Проверяем путь из №32 через решения №33 к стойкам Данка в №35.
#include "../Source/Posadka35/PosadkaHomeRun.h"
#include "../Source/Posadka35/PosadkaHomeSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaHome;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int At,int Ch)
{
    double Sum=0.;
    for (int I=0;I<48*40;++I)
    {
        const int X=Clip.at(2*(48*At+I)+Ch);
        Sum+=double(X)*X;
    }
    return std::sqrt(Sum/(48*40));
}

void CheckExchange()
{
    const auto Plain=Foley::Sound(Event::Keys);
    const auto Duet=Foley::Sound(Event::Keys,nullptr,true);
    assert(Plain.size()==2100*96 && Duet.size()==Plain.size());
    assert(Plain==Foley::Sound(Event::Keys,nullptr,false));
    assert(std::equal(Plain.begin(),Plain.begin()+397*96,Duet.begin()));
    assert(std::equal(Plain.begin()+1604*96,Plain.end(),Duet.begin()+1604*96));
    int Peak=0;
    for (int A:Duet) Peak=std::max(Peak,std::abs(A));
    assert(Peak<30000);
    for (int I=0;I<3;++I)
    {
        const int At=397+480*I,Near=I==2 ? 1:0;
        const double Level=Rms(Duet,At,Near);
        std::printf("Keys %d ms: L %.0f, R %.0f, prior %.0f -> %.0f\n",
            At,Rms(Duet,At,0),Rms(Duet,At,1),Rms(Plain,At,Near),Level);
        assert(Level>1000. && Level>1.2*Rms(Duet,At,1-Near));
        assert(Level>1.6*Rms(Plain,At,Near) && Level>2.*Rms(Duet,At-40,Near));
    }
    std::printf("Keys peak %d\n",Peak);
}

void Path(int Hz,bool Relay,int Route,int Fired)
{
    Reading Book;
    while (Book.Page<32) assert(Book.Record(1,true));
    Book.FairKey=true;
    assert(Book.Record(1,true));
    Book.Relay32=Relay;
    assert(Book.Record(Route,true));
    Reading Save;
    assert(Save.Decode(Book.Encode()));
    const bool Pair=Relay && Route==3;
    Scene V;
    V.Begin(Save,Fired);
    const auto Wait=[&](int N){for (int I=0;I<N;++I) V.Step(1.f/Hz,0,false);};
    Wait(5*Hz);
    assert(V.Pair==Pair && V.Now==Phase::Keys && V.Speaker()==Role::Tsarev);
    assert(V.Audible() && V.Cue()==Event::Keys);
    assert(std::string_view(V.Line()).ends_with("стучал?")==Pair);
    Wait(21*Hz/10);
    assert(V.Now==Phase::Plan && V.Speaker()==Role::Utug && !V.Audible());
    const std::string_view First=V.Line();
    assert(First.ends_with("стойки.")==Pair);
    V.Step(1.f/Hz,1,false);
    V.Step(1.f/Hz,0,true);
    assert(V.Now==Phase::Miss && V.Cue()==Event::Miss);
    V.Step(1.f/Hz,1,false);
    assert(V.Now==Phase::Plan && V.Speaker()==Role::Utug && V.Rethink && V.Line()!=First);
    V.Begin(Save,Fired);
    Wait(71*Hz/10);
    assert(!V.Rethink && V.Line()==First);
    V.Step(1.f/Hz,1,false);
    Wait(15*Hz/10);
    V.Step(1.f/Hz,0,true);
    Wait(66*Hz/10);
    assert(V.Confirm() && Save.Record(V.Choice,true) && Save.Page==35);
    assert((Save.OptionsNow().Count()==3)==Pair);
}
}

int main()
{
    CheckExchange();
    int Count=0;
    for (int Hz:{30,60,120}) for (bool Relay:{false,true}) for (int Route:{1,2,3}) for (int Fired:{1,2})
    {
        Path(Hz,Relay,Route,Fired);
        ++Count;
    }
    std::printf("HomeRelay: %d paths, 30/60/120 Hz, missed cue and restart OK\n",Count);
}
