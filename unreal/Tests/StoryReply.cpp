// The station camera belongs to the passenger. Check the exchange through
// HandoffTalk, with the exact QTE outcome and saved driver for this take.
#include "../Source/Posadka35/PosadkaHandoff.h"
#include "../Source/Posadka35/PosadkaProofLines.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;
enum Action { Clear,Early,Silent,Rolling };
void Caption(Text S)
{
    assert(!S.empty() && S.find_first_of("\n\r\"")==Text::npos);
    assert(std::count_if(S.begin(),S.end(),[](unsigned char C){ return (C&0xc0)!=0x80; })<=42);
}

void Watch(int Hz,Hero Lead,bool Second,bool Film,bool Together,Action Move)
{
    Campaign C;
    C.Lead=Lead;
    C.Film=Film;
    C.Together=Together;
    C.Place=Stop::Station;
    C.SecondPass=Second;
    const double Dt=1./Hz;
    HandoffTalk Talk;
    Input In{.Metres=40.,.SpeedKmh=18.,.Plate=NumberView::Front};
    assert(!C.Advance(Dt,In));
    assert(C.Mode==Phase::Brake);
    const auto Line=Handoff(C);
    assert(!Line.First);
    Talk.Tick(C,Dt,true,false);
    double Last=1.;
    bool Late=false;
    for (int Step=0;Step<6*Hz && C.Mode==Phase::Brake;++Step)
    {
        if (C.Brake.Open())
        {
            assert(C.Brake.WindowLeft()<=Last);
            Last=C.Brake.WindowLeft();
            Late|=C.Brake.TooLate();
        }
        if (Move==Clear && Step>=Hz*6/5) In.SpeedKmh=0.;
        In.Handbrake=Move==Early || ((Move==Clear || Move==Rolling) && Step>=Hz);
        const bool Save=C.Advance(Dt,In);
        assert(Save==(C.Mode==Phase::Travel));
        Talk.Tick(C,Dt,true,false);
        if (!Save) assert(!Talk.Words());
    }
    assert(Late==(Move==Silent || Move==Early));
    assert(C.Caught==(Move==Clear) && C.StationDriver==Lead && C.Mode==Phase::Travel);
    auto Reply=AfterShot(C,Second,Move==Rolling,Move==Early);
    const auto Bytes=C.Encode();
    for (int I=0;I<7*Hz;++I)
    {
        const bool Answer=I*2>=7*Hz;
        assert(Talk.Speaker()==(Answer ? Lead:C.Partner()) && Talk.Words());
        assert(Text(Talk.Words())==(Answer ? Reply.Answer:Reply.First));
        Talk.Tick(C,Dt,true,false);
    }
    assert(!Talk.Words() && C.Encode()==Bytes);
    Caption(Reply.First);
    Caption(Reply.Answer);
    if (Hz==60)
        std::printf("%s,%d,%d,%d,%s,%s,\"%s\",\"%s\"\n",Name(Lead),Second,Film,Together,
            Move==Clear ? "sharp":Move==Early ? "early":Move==Silent ? "timeout":"rolling",
            Name(C.Partner()),Reply.First,Reply.Answer);
    // An interrupted shot cannot leak a reaction into a resumed checkpoint.
    C.Place=Stop::Station;
    C.Mode=Phase::Brake;
    Talk.Tick(C,Dt,true,false);
    Talk.StopTalking();
    C.Place=Stop::Paint;
    C.Mode=Phase::Travel;
    Talk.Tick(C,Dt,true,false);
    assert(!Talk.Words());
}
}

int main()
{
    std::puts("driver,second_pass,film,together,action,photographer,first,reply");
    for (int Hz:{30,60,120}) for (Hero H:{Hero::Tsarev,Hero::Utyug})
    for (bool Again:{false,true}) for (bool Film:{false,true}) for (bool Together:{false,true})
    for (Action Move:{Clear,Early,Silent,Rolling}) Watch(Hz,H,Again,Film,Together,Move);
    for (bool Together:{false,true}) for (Hero Driver:{Hero::Tsarev,Hero::Utyug})
    {
        Campaign C;
        C.Together=Together;
        C.Place=Stop::Paint;
        C.StationDriver=C.Lead=Driver;
        Proof P;
        Sighting S;
        S.Driver={-264.,98.,89.};
        S.Camera={-545.,-45.,89.};
        S.FirstPerson=S.Still=S.Clear=true;
        S.Aim=1.;
        auto Check=[&]()
        {
            auto D=Direct(C,P);
            Caption(D.Goal);
            Caption(D.Key);
            if (D.Voice) Caption(D.Words);
            return D;
        };
        Check();
        S.Down=true;
        assert(!P.Tick(C,S,.05) && P.Marked() && Text(Check().Voice)==Name(Driver));
        assert(C.Swap(0.,true,true));
        S.Down=false;
        assert(!P.Tick(C,S,.05));
        Check();
        S.Down=true;
        for (int I=1;I<=14;++I) assert(P.Tick(C,S,.05)==(I==14));
        const Hero Photographed=C.Lead;
        assert(Text(Check().Voice)==Name(Photographed));
        assert(C.Swap(0.,true,true) && !P.Tick(C,S,.05));
        assert(Text(Check().Voice)==Name(Photographed));
        for (int I=0;I<70;++I) assert(!P.Tick(C,S,.05));
        assert(Text(Check().Voice)==(Together ? "Каспер":"Маляр"));
        const auto Retry=Handoff(C);
        Caption(Retry.First);
        Caption(Retry.Answer);
    }
}
