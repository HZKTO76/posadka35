// Полный путь от звонка до титров. Тот же ввод, что получает TickStory.
#include "../Source/Posadka35/PosadkaFinale.h"
#include "../Source/Posadka35/PosadkaDraft.h"
#include "../Source/Posadka35/PosadkaPhoneClose.h"
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include "../Source/Posadka35/PosadkaProjector.h"
#include "../Source/Posadka35/PosadkaWaybill.h"
#include "../Source/Posadka35/PosadkaSideJob.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Record=std::array<uint8_t,8>;
std::set<Record> Saves;

void Reload(Campaign& C)
{
    const auto B=C.Encode();
    Campaign Next;
    assert(Next.Decode(B.data(),B.size()) && Next.Encode()==B);
    assert(Next.Receipt==C.Receipt && Next.WitnessStopsLive()==C.WitnessStopsLive());
    if (C.Receipt) assert(B[3]==2 && (B[6]&32) && !C.Film && C.Place>=Stop::Shop);
    assert(Next.Lead==C.Lead && Next.Compared==C.Compared && Next.Keys==C.Keys && Next.Mix==C.Mix);
    assert(Next.StationDriver==C.StationDriver && Next.Live==C.Live && Next.Final==C.Final && !Next.Legacy);
    assert(Next.Mode==(C.Place==Stop::End ? Phase::Finished:Phase::Travel));
    const auto Notes=Draft(Next);
    auto Other=Next;
    assert(Other.Swap(0,true,true));
    const auto Mate=Draft(Other);
    const auto Original=Draft(C);
    for (int I=0;I<4;++I)
    {
        const std::string_view Text=Notes[I];
        assert(!Text.empty() && Text==Mate[I] && Text==Original[I]);
        assert(std::count_if(Text.begin(),Text.end(),[](unsigned char X){return (X&192)!=128;})<=57);
    }
    Saves.insert(B);
    C=Next;
}

void Compatibility()
{
    // Ранний v2. При отсутствии снимка прямой эфир привёл к трагедии.
    // Те же решения с накладной дают премьеру. Смена одного лишь
    // исхода недопустима, даже если у записи верная контрольная сумма.
    constexpr Record Before{'P','3','5',2,40,2,18,81},After{'P','3','5',2,40,2,49,18};
    Campaign C;
    assert(C.Decode(Before.data(),8) && C.Tragedy() && !C.Receipt && !C.WitnessStopsLive());
    assert(C.Encode()==Before && C.Final==Ending::TsarevAlone);
    assert(C.Decode(After.data(),8) && C.Receipt && C.WitnessStopsLive());
    assert(C.Encode()==After && C.Final==Ending::Premiere);
    const auto Reject=[&](const Campaign& Bad)
    {
        const auto Data=Bad.Encode();
        assert(!C.Decode(Data.data(),8) && C.Encode()==After);
    };
    Campaign Bad=C;
    Bad.Receipt=false;
    Reject(Bad);
    Bad=C;
    Bad.Final=Ending::TsarevAlone;
    Reject(Bad);
    for (auto Where:{Stop::Start,Stop::Projector,Stop::Parts,Stop::Shop,Stop::Station,Stop::Paint,Stop::Square})
    {
        Bad={};
        Bad.Place=Where;
        Bad.Receipt=true;
        Bad.Film=Where==Stop::Projector || Where>=Stop::Shop;
        Reject(Bad);
    }
}

void Read(const Campaign& C)
{
    const auto L=CurrentLine(C);
    const std::string_view Text=L.Words;
    if (Text.empty() || std::count_if(Text.begin(),Text.end(),[](unsigned char X){return (X&192)!=128;})>48)
    {
        std::fprintf(stderr,"Неверная длина: %s\n",L.Words);
        std::abort();
    }
    assert(L.Speaker && *L.Speaker);
    if (L.Camera==Shot::Witness)
        assert(PhoneTake::Seated(C) && std::string_view(L.Speaker)==Name(C.Partner()));
    if (L.Camera==Shot::Driver) assert(std::string_view(L.Speaker)==Name(C.Lead));
    const auto View=FinalCamera(C,L.Camera);
    assert(View.Fov>=25 && View.Fov<=55 && std::isfinite(View.X+View.Y+View.Z));
    assert(Blackout(C)>=0 && Blackout(C)<=1);
}

struct Trip
{
    Campaign C;
    int Hz;
    double Dt;
    explicit Trip(int Rate):Hz(Rate),Dt(float(1./Rate)) {}
    void Change(Hero H)
    {
        if (H!=C.Lead) assert(C.Transfer(0,true,true,[]{return true;}));
        Reload(C);
    }
    void StopHere(bool Choice)
    {
        assert(!C.Advance(Dt,{.GarageMetres=999,.Press=true}) && C.Mode==Phase::Scene);
        assert(C.Advance(Dt,{.Skip=true})!=Choice);
        if (!Choice) Reload(C);
    }
    void Pick(int I)
    {
        assert(C.Mode==Phase::Choice && C.Advance(Dt,{.Pick=I}));
        Reload(C);
    }
    void Extra(Job Action,Hero H)
    {
        if (Action==Job::Missed) return;
        Change(H);
        SideJob Card;
        assert(Card.Start(C,20,0));
        assert(!Card.Tick(C,Dt,int(Action),false,false,false));
        for (int I=0;I<3*Hz && Card.Waiting();++I)
            assert(!Card.Tick(C,Dt,0,false,false,false));
        for (int I=0;I<2*Hz && Card.Open();++I)
        {
            const bool Done=Card.Tick(C,Dt,0,I==0,true,false);
            assert(Done==!Card.Open());
        }
        assert(!Card.Open() && (H==Hero::Tsarev ? C.Mix:C.Keys)==Action);
        Reload(C);
    }
    void Film()
    {
        Projector P;
        P.Start();
        const auto Play=[&](int Dir,bool E,bool Hold,bool Tab)
        {
            return P.Tick(Dt,Dir,Dir!=0,E,Hold,Tab,false,false,[&](){
                if (!C.Swap(0,true,true)) return false;
                Reload(C);
                return true;
            });
        };
        for (int I=0;I<2;++I)
        {
            if (I) assert(!Play(0,false,false,true));
            assert(!Play(1,false,false,false) && !Play(1,false,false,false));
            assert(!Play(0,true,true,false));
        }
        for (int I=0;I<Hz;++I) assert(!Play(-1,false,false,false));
        for (int I=0;I<Hz/2;++I) assert(!Play(0,!I,true,false));
        assert(Play(0,true,true,false) && P.Solved);
        C.Compared=P.Solved;
        C.Mode=Phase::Scene;
        Campaign Abort=C;
        Abort.Interrupt();
        assert(!Abort.Compared);
        Reload(Abort);
        assert(C.Advance(Dt,{.Skip=true}) && C.Place==Stop::Shop);
        Reload(C);
    }
    void Copy()
    {
        assert(C.Place==Stop::Parts && C.Lead==Hero::Utyug && !C.Receipt);
        Waybill Order;
        Order.Start();
        const auto Play=[&](int Dir,bool E,bool Hold,bool Tab=false)
        {
            return Order.Tick(Dt,Dir,Dir!=0,E,Hold,Tab,false,false,[&](){
                if (!C.Swap(0,true,true)) return false;
                Reload(C);
                return true;
            });
        };
        assert(!Play(1,false,false) && !Play(1,false,false) && !Play(0,true,true));
        assert(!Play(0,false,false,true) && C.Lead==Hero::Tsarev && !C.Receipt);
        for (int Dir:{-1,1})
        {
            for (int I=0;I<(Dir<0 ? Hz:2*Hz);++I) assert(!Play(Dir,false,false));
            for (int I=0;I<Hz/2;++I) assert(!Play(0,!I,true));
            assert(!Play(0,false,false));
        }
        assert(Play(0,true,true) && Order.Copied && !C.Receipt);
        C.Mode=Phase::Scene;
        assert(C.Advance(Dt,{.Skip=true}) && C.Place==Stop::Shop && !C.Film);
        C.Receipt=Order.Copied;
        Reload(C);
    }
    void Station(bool Hit)
    {
        if (Hit)
        {
            Input In{.Metres=40,.SpeedKmh=16,.Plate=NumberView::Front};
            assert(!C.Advance(Dt,In) && C.Mode==Phase::Brake);
            for (int I=0;I<2*Hz && C.Mode==Phase::Brake;++I)
            {
                In.Handbrake=I>=Hz*7/10;
                if (I>=Hz*13/10) In.SpeedKmh=0;
                const bool Write=C.Advance(Dt,In);
                assert(Write==C.Caught);
            }
        }
        else
        {
            assert(C.Advance(Dt,{.Press=true}) && C.Place==Stop::Paint);
            Reload(C);
            StopHere(false);
        }
        assert(C.Place==Stop::Square && C.Caught==Hit);
        Reload(C);
    }
    Ending Finish(bool Box,int Last)
    {
        if (Box)
        {
            assert(C.Clue() && !C.Advance(Dt,{.Metres=400,.Press=true}) && C.Place==Stop::Garage);
            assert(C.Advance(Dt,{.Skip=true}) && C.Negative);
            Reload(C);
        }
        assert(!C.Advance(Dt,{.GarageMetres=999,.Press=true}));
        const bool Insert=C.Caught && C.Lead==C.StationDriver;
        assert(PosadkaPassenger::PhoneInsert(C)==Insert);
        assert(!C.Advance(1.9,{}) && !PosadkaPassenger::PhoneInsert(C));
        assert(!C.Advance(Dt,{.Skip=true}) && C.Choices()==2);
        for (int N:{0,3,4}) assert(!C.Advance(Dt,{.Pick=N}) && C.Mode==Phase::Choice);
        assert(C.Advance(Dt,{.Pick=Last}) && C.Mode==Phase::Scene && C.Duration()==32.);
        const auto Original=C.Encode();
        Campaign Replay=C;
        Reload(Replay);
        assert(!Replay.Advance(Dt,{.Press=true}) && Replay.Mode==Phase::Scene);
        for (int I=0;I<32*Hz;++I)
        {
            assert(C.Mode==Phase::Scene && C.Time==Replay.Time);
            if (I%Hz==0)
            {
                Read(C);
                assert(std::string_view(CurrentLine(C).Words)==CurrentLine(Replay).Words);
            }
            assert(!C.Advance(Dt,{}) && !Replay.Advance(Dt,{}));
        }
        assert(C.Mode==Phase::Finished && C.Encode()==Original && C.Encode()==Replay.Encode());
        Change(C.Partner());
        assert(!C.Advance(Dt,{.Press=true}));
        for (int I=0;I<8;++I)
        {
            Read(C);
            assert(!C.Advance(4,{}));
        }
        assert(C.Mode==Phase::Finished);
        return C.Final;
    }
};
}

int main()
{
    using namespace PosadkaStory;
    Compatibility();
    std::puts("hz,routes,bpan,tsarev_alone,utyug_alone,secret,records,bit_errors_rejected,receipts,rescues");
    for (int Hz:{30,60,120})
    {
        Saves.clear();
        int Routes=0,Receipts=0,Rescues=0;
        std::array<int,5> Totals{},Original{};
        for (int Path=0;Path<3;++Path) for (bool Receipt:{false,true})
        for (auto Mix:{Job::Missed,Job::Kept,Job::Broken})
        for (auto Keys:{Job::Missed,Job::Kept,Job::Broken}) for (bool Friend:{false,true})
        for (bool Hit:{false,true}) for (Hero Driver:{Hero::Tsarev,Hero::Utyug})
        {
            if (Receipt && Path!=0) continue;
            Trip T(Hz);
            T.StopHere(true);
            T.Pick(Path ? 1:2);
            T.Change(Path ? Hero::Tsarev:Hero::Utyug);
            if (Path==2) T.Film();
            else if (Receipt) T.Copy();
            else T.StopHere(false);
            T.Extra(Mix,Hero::Tsarev);
            T.StopHere(true);
            T.Pick(Friend ? 1:2);
            T.Extra(Keys,Hero::Utyug);
            T.Change(Driver);
            T.Station(Hit);
            for (int Box=0;Box<=int(T.C.Clue());++Box)
            for (int Last:{1,2}) for (Hero Who:{Hero::Tsarev,Hero::Utyug})
            {
                Trip A=T;
                A.Change(Who);
                const auto Result=A.Finish(Box!=0,Last);
                ++Routes;
                ++Totals.at(int(Result));
                if (!Receipt) ++Original.at(int(Result));
                const bool Rescue=Receipt && Last==2 && Friend && !Hit &&
                    ((Mix==Job::Broken && Keys==Job::Missed) || (Keys==Job::Broken && Mix==Job::Missed));
                assert(A.C.Receipt==Receipt && A.C.WitnessStopsLive()==Rescue);
                Campaign Without=A.C;
                Without.Receipt=false;
                const auto Prior=Without.Resolve(Last);
                if (Rescue) assert(Result==Ending::Premiere &&
                    Prior==(Mix==Job::Broken ? Ending::TsarevAlone:Ending::UtyugAlone));
                else assert(Result==Prior);
                Receipts+=Receipt;
                Rescues+=Rescue;
                const bool Secret=Box && Path==2 && Mix==Job::Kept && Keys==Job::Kept && Last==1;
                assert(Secret==(Result==Ending::SecondTake));
                if (Mix==Job::Kept || Keys==Job::Kept || (Friend && Hit)) assert(!A.C.Tragedy());
                if (Result==Ending::TsarevAlone) assert(Mix==Job::Broken);
                if (Result==Ending::UtyugAlone) assert(Keys==Job::Broken);
                if (!Friend && !Hit && Mix==Job::Broken && Keys==Job::Broken)
                    assert(Result==(Path ? Ending::TsarevAlone:Ending::UtyugAlone));
            }
        }
        assert((Original==std::array<int,5>{0,884,68,52,4}));
        assert(Receipts==288 && Rescues==8);
        assert((Totals==std::array<int,5>{0,1140,76,76,4}));
        for (const auto& Saved:Saves)
        {
            Campaign Copy;
            assert(Copy.Decode(Saved.data(),Saved.size()));
            for (int Bit=0;Bit<64;++Bit)
            {
                auto Bad=Saved;
                Bad[Bit/8]^=uint8_t(1<<(Bit%8));
                assert(!Copy.Decode(Bad.data(),Bad.size()) && Copy.Encode()==Saved);
            }
        }
        std::printf("%d,%d,%d,%d,%d,%d,%zu,%zu,%d,%d\n",Hz,Routes,Totals[1],Totals[2],Totals[3],
                    Totals[4],Saves.size(),Saves.size()*64,Receipts,Rescues);
    }
}
