// №59. В отдельную тестовую копию Win64 переносится только поле journal.
// Из unreal/ при включённых проверках:
// c++ -std=c++20 -O1 -pipe -UNDEBUG -ISource/Posadka35 Tests/FundProfiles.cpp -o Saved/FundProfiles
// Saved/FundProfiles > Saved/fund-profiles.csv
#include "PosadkaFundRun.h"
#include "PosadkaEscape.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace PosadkaFund;
enum Loss { Bus=1,Bag=2,Anton=4 };
enum class Stop { Entry,Bench,Choose,Stadium,Rally,Answer };

struct Previous
{
    bool Load(std::string_view Bytes,Reading& B){return B.Decode(Bytes);}
};

Reading Route(int Yard,int Losses)
{
    Reading B;
    while (B.Page<59)
    {
        int Choice=1;
        if ((B.Page==36 || B.Page==56) && (Losses&Bag)) Choice=2;
        if ((B.Page==53 || B.Page==54) && !(Losses&Bus)) Choice=2;
        if (B.Page==57 && (Losses&Anton)) Choice=2;
        if (!B.Record(Choice,true)) std::abort();
    }
    if (Yard) B.ExitedFirst=1;
    B.ExchangeYard=static_cast<unsigned char>(Yard);
    return B;
}

// Доходим до границы между репликами теми же часами, что в игре.
void Listen(Take& V,int Hz)
{
    const auto Before=V.Now;
    for (int N=0;N<8*Hz && V.Now==Before && V.Audible();++N) V.Advance(1./Hz,0,false);
    assert(V.Now!=Before || !V.Audible());
}

void AnswerSignal(Order& O,Signal& S,int Hz)
{
    if (!S.Live) S.Step(O,1./Hz,0,true);
    const int Index=O.Signals;
    assert(S.Live && Index>=0 && Index<3);
    const int Frames=int(std::lround(Signal::Beat(Index)*Hz));
    for (int N=0;N<Frames;++N) S.Step(O,1./Hz,0,false);
    if (!S.Step(O,1./Hz,Signal::Button(Index),false)) std::abort();
}

// Включаем обе границы допуска. За пределом окна теряется только
// текущая попытка. Файл хранит точку входа, не недоигранное время.
void CheckSignals()
{
    for (int Hz:{30,60,120}) for (int Index:{0,1,2})
    for (int Side:{-1,1}) for (double Margin:{-.001,0.,.001})
    {
        Order O{3,1,0,false,true,Index};
        const auto Before=O;
        Signal S;
        const double Dt=1./Hz;
        const int Button=Signal::Button(Index);
        assert(!S.Step(O,Dt,Button,false) && !S.Live);
        assert(!S.Step(O,Dt,0,true) && S.Live);
        S.Time=Signal::Beat(Index)+Side*(Signal::Window+Margin);
        const auto Time=S.Time;
        for (double Invalid:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
            assert(!S.Step(O,Invalid,Button,false) && S.Time==Time && O==Before);
        const bool Shown=S.OnBeat(Index);
        const bool Hit=S.Step(O,Dt,Button,false);
        assert(Hit==Shown && Hit==(Margin<=0.) && S.Miss!=Hit);
        if (!Hit)
        {
            assert(!S.Live && O==Before);
            AnswerSignal(O,S,Hz);
        }
        assert(O.Rally==(Index==2) && O.Trip==(Index!=2) && O.Signals==(Index+1)%3);
        const auto After=O;
        assert(!S.Step(O,Dt,Button,false) && O==After);
    }
}

Order Reach(const Reading& B,Stop Target,int Pick,int Hz)
{
    Take V;
    V.Begin(B,{});
    if (Target==Stop::Entry) return V.Progress();
    Listen(V,Hz);
    for (int I:{1,2})
    {
        assert(V.Now==Phase::Bench && V.Item==I);
        V.Advance(1./Hz,0,true);
        Listen(V,Hz);
        if (Target==Stop::Bench) return V.Progress();
    }
    assert(V.Now==Phase::Choose);
    if (Target==Stop::Stadium || Target==Stop::Rally || Pick==3)
    {
        auto O=V.Progress();
        O.Trip=true;
        Signal S;
        AnswerSignal(O,S,Hz);
        AnswerSignal(O,S,Hz);
        assert(O.Trip && O.Signals==2 && !O.Rally);
        if (Target==Stop::Stadium) return O;
        AnswerSignal(O,S,Hz);
        V.Begin(B,O);
        assert(V.Now==Phase::Choose && V.Rally);
    }
    if (Target==Stop::Answer) V.Advance(1./Hz,Pick,false);
    return V.Progress();
}

void Snapshot(const char* Scene,int Yard,int Losses,int Keep,Stop Target=Stop::Entry,int Pick=0)
{
    const auto Book=Route(Yard,Losses);
    const auto Saved=Reach(Book,Target,Pick,60);
    const auto Text=Saved.Save(Book,Book.Encode());
    Reading B;
    Order O;
    PosadkaEscape::Order Escape;
    Previous Older;
    if (Text.size()>128 || !O.Load(Text,B,Escape,Older)) std::abort();
    assert(!Escape.Active() && O==Saved && B.Page==59 && B.Encode()==Book.Encode());
    assert(O.Save(B,B.Encode())==Text && O.Pick==Pick && B.ExchangeYard==Yard);
    assert(O.Trip==(Target==Stop::Stadium) && O.Rally==(Target==Stop::Rally || Pick==3));

    for (int Hz:{30,60,120})
    {
        assert(Reach(B,Target,Pick,Hz)==O);
        Take V;
        V.Begin(B,O);
        assert(V.Amount(1)==Keep && V.Amount(2)==Keep-600000 && V.Amount(3)==Keep-150000);
        assert(V.BusPaid==bool(Losses&Bus) && V.BagLost==bool(Losses&Bag) && V.LeftAnton==bool(Losses&Anton));
        if (O.Trip)
        {
            assert(!V.Active() && O.Signals==2);
            Signal S;
            Order Resume=O;
            AnswerSignal(Resume,S,Hz);
            V.Begin(B,Resume);
            assert(!Resume.Trip && Resume.Rally && V.Now==Phase::Choose);
        }
        else if (Pick)
        {
            assert(V.Now==Phase::Answer && V.Progress()==O);
            Listen(V,Hz);Listen(V,Hz);
            assert(V.Ready());
            auto Commit=B;
            if (!Commit.Record(Pick,O.Rally)) std::abort();
            assert(Commit.Page==60 && Commit.History().GarageDollars==V.Amount());
            V.Advance(1./Hz,1,false);
            assert(V.Now==Phase::Choose && !V.Pick && V.Rally==O.Rally && B.Page==59);
        }
        else if (Target==Stop::Entry) assert(V.Now==Phase::Entry && !O.Active());
        else if (Target==Stop::Bench) assert(V.Now==Phase::Bench && V.Item==2 && O.Seen==1);
        else assert(V.Now==Phase::Choose && O.Seen==3);
    }
    // Координаты для прибытия вручную. Журнал не перемещает машину.
    const auto Goal=O.Trip ? Stadium:Venue;
    std::printf("%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%s\n",Scene,O.Trip ? "Utug":"Tsarev",
        Yard,Keep,Keep-600000,Keep-150000,O.Seen,O.Signals,int(O.Rally),Pick,Goal.X,Goal.Y,Text.c_str());
}
}

int main()
{
    CheckSignals();
    std::puts("scene,lead,yard,keep_usd,club_usd,share_usd,seen,signals,rally,pick,x_m,y_m,journal");
    Snapshot("entry_1900",2,Bus|Bag|Anton,1900000);
    Snapshot("entry_2000",1,Anton,2000000);
    Snapshot("entry_2100",1,0,2100000);
    Snapshot("entry_legacy",0,0,2100000);
    Snapshot("entry_bus",1,Bus,2050000);
    Snapshot("entry_bag",2,Bag,2050000);
    Snapshot("bench_cash",1,0,2100000,Stop::Bench);
    Snapshot("choose",1,0,2100000,Stop::Choose);
    Snapshot("stadium_2",1,0,2100000,Stop::Stadium);
    Snapshot("rally_ready",1,0,2100000,Stop::Rally);
    Snapshot("resume_keep",1,Anton,2000000,Stop::Answer,1);
    Snapshot("resume_club",1,0,2100000,Stop::Answer,2);
    Snapshot("resume_share",1,0,2100000,Stop::Answer,3);
}
