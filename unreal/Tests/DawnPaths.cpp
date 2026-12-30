// №28–33. Сравниваем одну и ту же историю до и после двух ударов.
// Путь к медсестре, кассиру, автобусу и кухне проверяем независимо от доверия.
#include "../Source/Posadka35/PosadkaDawn.h"
#include "../Source/Posadka35/PosadkaSmoke.h"
#include "../Source/Posadka35/PosadkaWestDrive.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using PosadkaDawn::Take;
using PosadkaDawn::Phase;
int Loads=0,Rejected=0,Stops=0,Routes=0,Endings=0;

// Та же цепочка загрузчиков, что в BeginChapters. В том числе W22/ до
// «Старлета». Ошибка в новом формате не должна портить старые поля.
struct Slot
{
    Reading Book;
    Take Trip;
    PosadkaWest::Memory West;
    PosadkaSmoke::Yard Yard;
    PosadkaBeat::Drive Beat;
    PosadkaGate::Visit Gate;
    PosadkaDitch::Search Ditch;
    PosadkaFreight::Trip Freight;
    PosadkaCafe::Trip Cafe;

    bool Read(std::string_view Text)
    {
        return Trip.Load(Text,Book,West,Yard,Beat,Gate,Ditch,Freight,Cafe);
    }
    std::string Save() const
    {
        return Trip.Save(Book,West.Save(Book,Yard.Save(Book,Beat.Save(Book,Gate.Save(Book,Ditch,Freight,Cafe)))));
    }
    void Reject(std::string_view Text)
    {
        const auto Old=Save();
        const auto State=Trip.Now;
        assert(!Read(Text) && Save()==Old && State==Trip.Now);
        ++Rejected;
    }
};

void Reload(Reading& R)
{
    Slot S;
    const auto Text=R.Encode();
    assert(Text.size()<=128 && S.Read(Text) && S.Save()==Text && !S.Trip.Active());
    assert(S.Book.Choice==R.Choice && S.Book.Page==R.Page && S.Book.DawnEcho==R.DawnEcho);
    assert(S.Book.ShiftHelp==R.ShiftHelp && S.Book.WestPass==R.WestPass && S.Book.DemoDamaged==R.DemoDamaged);
    R=S.Book;
    ++Loads;
}

struct History
{
    int Pass,Item,News,Help,Door,Crew;
    bool Damaged;
    Reading Begin() const
    {
        Reading R;
        R.DemoDamaged=Damaged;
        while (R.Page<23)
        {
            const int P=R.Page;
            const bool Dispute=Item!=2 && P==12;
            assert(R.Record(News==3 && (P==4 || P==5) ? 3:Dispute ? 2:1,true));
        }
        R.WestPass=Pass;
        assert(R.Record(2,true) && R.Record(Item,true) && R.Record(News,true));
        assert(R.Record(Help ? Help:1,true));
        R.ShiftHelp=Help!=0;
        assert(R.Record(Door,true) && R.Friendship()==2 && R.Page==28);
        assert(R.OptionsNow().Count()==2+int(Crew!=0) && Take::Crew(R)==Crew);
        Reload(R);
        return R;
    }
};

Take Resume(const Reading& R,int Pick,int Route)
{
    Reading Past=R;
    while (Past.Page>22) assert(Past.Undo());
    const auto West="W22/101/"+Past.Encode();
    Slot S;
    assert(S.Read(West) && S.Save()==West && S.West.Pick==1);
    const auto Base=R.Encode();
    S.Reject("D28/"+Base);
    S.Reject("N28/11/"+West);
    assert(S.West.Pick==1 && S.Read(Base) && !S.West.Pick && !S.Trip.Active());
    assert(S.Trip.Choose(S.Book,Pick) && S.Trip.Route==Route && S.Trip.Choice()==Pick);
    const auto Id=std::string("N28/")+char('0'+Route);
    const auto Home=Id+"1/"+Base;
    if (Route!=2)
    {
        const auto Going=Id+"0/"+Base;
        S.Trip.Cut(Phase::Collect);
        assert(S.Save()==Going && S.Read(Going) && S.Trip.Now==Phase::Outbound);
        assert(S.Trip.Destination()==Route && S.Trip.Route==Route);
        ++Stops;
    }
    S.Trip.Cut(Phase::Home);
    assert(S.Save()==Home);
    for (size_t N=0;N<Home.size();++N) S.Reject(std::string_view(Home).substr(0,N));
    for (char Code:std::string_view("0123456789x"))
        if (Code!='1' && Code!='2' && (!Take::Crew(R) || Code!='0'+Take::Crew(R)))
            S.Reject(std::string("N28/")+Code+"1/"+Base);
    if (Route==3 || Route==4)
    {
        auto Changed=Home;
        if (Route==3) Changed[Changed.size()-2]='1'; // №27, больше нет адреса от медсестры.
        else Changed[Changed.size()-7]='2'; // №22, отказ от помощи со сходки.
        S.Reject(Changed);
    }
    S.Reject("N28/20/"+Base);
    S.Reject(Id+"2/"+Base);
    S.Reject(Id+"1:"+Base);
    S.Reject(Id+"1/"+Home);
    S.Reject(Home+".");
    S.Reject(Home+std::string(1,'\0'));
    assert(S.Read(West) && !S.Trip.Active() && S.West.Pick==1);
    assert(S.Read(Home) && S.Save()==Home && S.Trip.Now==Phase::Home && S.Trip.Destination()==2);
    assert(!S.West.Pick && S.Trip.Route==Route && S.Book.Encode()==Base && !S.Book.DawnEcho);
    assert(S.Trip.Hidden==(R.Choice[24]==2) && S.Trip.Voice==R.Extra(24));
    ++Stops;
    // Нет завершения разговора до подтверждения. После прерывания
    // загружаются лекарства, но не предыдущая попытка отбить доли.
    S.Trip.Room();
    S.Trip.Cut(Phase::Count);
    S.Trip.T=.45;
    S.Trip.Advance(1./60.,0,true);
    assert(S.Trip.Notes==1 && S.Save()==Home);
    assert(S.Read(Home) && S.Trip.Now==Phase::Home && !S.Trip.Notes);
    const auto Return=S.Trip;
    S.Trip={};
    assert(S.Save()==Base && S.Read(Base) && !S.Trip.Active());
    return Return;
}

Reading Deliver(Reading R,Take V,int Beats)
{
    V.Room();
    for (int I=0;I<260 && !V.Ready();++I)
    {
        const bool Act=V.Window() && V.Notes<Beats;
        V.Advance(.1,Beats<0 ? 2:1,Act);
    }
    assert(V.Ready() && V.Duet()==(Beats==2) && V.Silent==(Beats<0));
    assert(V.Missed==(Beats==0 || Beats==1) && V.Notes==std::max(0,Beats));
    const auto Base=R.Encode();
    assert(R.Record(V.Choice(),true));
    R.DawnEcho=V.Duet();
    const auto Saved=R.Encode();
    assert(Saved.starts_with("D28/")==V.Duet() && V.Save(R,Saved)==Saved);
    Reload(R);
    assert(R.OptionsNow().Count()==2+int(V.Duet()) && R.Friendship()==2);
    auto Undo=R;
    assert(Undo.Undo() && Undo.Encode()==Base && !Undo.DawnEcho);
    assert(Undo.Record(V.Choice(),true) && !Undo.Record(3,true));
    Slot S;
    assert(S.Read(Saved));
    S.Reject("N28/11/"+Saved);
    S.Reject("D28/D28/"+Undo.Encode());
    if (R.ShiftHelp) S.Reject("S26/D28/"+Undo.Encode().substr(4));
    return R;
}

void Finish(Reading R,int Id)
{
    while (R.Page<92)
    {
        const int P=R.Page;
        const bool Lost=Id>=8 && (P==45 || P==49 || P==66 || P==76 || P==90 || P==91);
        assert(R.Record(P==59 ? (Id==6 ? 2:3):Lost || (P==44 && Id==5) ? 2:1,true));
    }
    Reload(R);
    assert(R.Friendship()==(Id>=8 ? -4:8)+(R.Extra(29) ? (Id>=8 ? 1:2):0));
    assert((R.History().GarageDollars>=GarageTarget)==(Id!=6));
    assert(R.Record(Id<=3 ? 1:2,true));
    assert(R.Record(Id<=3 ? Id:Id>=8 ? Id-7:Id==4 ? 1:2,true));
    Reload(R);
    assert(R.Result() && int(R.Result()->Id)==Id && Provisional(R.Result()->Id)==(Id>=8));
    ++Endings;
}

struct Counts
{
    int Bus=0,Kitchen=0,Both=0,Total=0;
    bool operator==(const Counts&) const = default;
};

Counts Follow(const History& H,Reading R,int Mix)
{
    const auto Previous=R.Encode();
    assert(R.Record(Mix,false));
    Reload(R);
    const int Score=2+int(Mix==3);
    assert(R.Friendship()==Score && R.CountIn()==(Mix!=2));
    assert((std::string_view(R.Recall()).find("два раза")!=std::string_view::npos)==(Mix==3));
    if (Mix==3)
    {
        Slot S;
        assert(S.Read(R.Encode()));
        S.Reject(R.Encode().substr(4)); // Ответ 3 в старом журнале недоступен.
    }
    auto Again=R;
    assert(Again.Undo() && Again.Encode()==Previous && Again.Friendship()==2);
    assert(Again.Record(Mix,true) && Again.Friendship()==Score);
    Counts N;
    const bool Signal=Mix!=2 && H.News==3;
    for (int Pay:{1,2})
    {
        Reading Fair=R;
        assert(Fair.Record(Pay,true));
        const int Offers=2+int(H.Door==2 || Pay==1);
        assert(Fair.OptionsNow().Count()==Offers && Fair.HornCut()==Signal);
        for (int Cashier=1;Cashier<=Offers;++Cashier)
        for (int Send=1;Send<=1+int(Signal);++Send)
        {
            auto Leave=Fair;
            assert(Leave.Record(Cashier,true) && Leave.OptionsNow().Count()==1+int(Signal));
            assert(Leave.Record(Send,true));
            Reload(Leave);
            const bool Saved=Mix!=2 && Cashier!=2;
            const bool Horn=Saved && Send==2;
            const bool Siren=Saved && (H.Pass&5)==4;
            assert(Leave.HornExit()==Horn && Leave.SoundCheck()==Siren);
            const auto O=Leave.OptionsNow();
            assert(O.Count()==2+int(Horn || Siren));
            if (O.C) assert(std::string_view(O.C).find(Horn ? "автобус":"кухню")!=std::string_view::npos);
            for (int Last=1;Last<=O.Count();++Last)
            {
                auto Out=Leave;
                assert(Out.Record(Last,true));
                Reload(Out);
                if (Mix==3 && (Last==3 || Send==2))
                {
                    Slot S;
                    assert(S.Read(Out.Encode()));
                    auto Erased=S.Save();
                    Erased[Erased.size()-6]='2'; // Стирание отсчёта отменяет оба запасных выхода.
                    S.Reject(Erased);
                }
                for (int End=1;End<=10;++End) Finish(Out,End);
                N.Bus+=Last==3 && Horn;
                N.Kitchen+=Last==3 && !Horn;
                N.Both+=Cashier==3;
                ++N.Total;
                while (Out.Page>29) assert(Out.Undo());
                assert(Out.Encode()==Previous && !Out.CountIn() && Out.Friendship()==2);
            }
        }
    }
    Routes+=N.Total;
    return N;
}
int Available(const Reading& R)
{
    int Mask=0;
    for (int Place:{1,2})
    {
        Reading Site=R;
        assert(Site.Record(Place,true));
        for (int Pick=1;Pick<=Site.OptionsNow().Count();++Pick)
        {
            auto End=Site;
            assert(End.Record(Pick,true) && End.Result());
            Mask|=1<<(int(End.Result()->Id)-1);
        }
    }
    return Mask;
}

// Перебираем все 2^10 сочетаний десяти эпизодов доверия. Проверяем
// также промежуточные переходы через оба порога и отмену последней доли.
void TrustEdges()
{
    int Reunion=0,Sync=0;
    for (int Bits=0;Bits<1024;++Bits)
    {
        int Baseline=0,OldMask=0;
        for (int Mix:{1,3})
        {
            Reading R;
            int Score=0,Index=0;
            while (R.Page<92)
            {
                const int P=R.Page;
                int Pick=1;
                if (P==4 || P==12 || P==22 || P==24 || P==45 || P==49 || P==66 || P==76 || P==90 || P==91)
                {
                    Pick=1+((Bits>>Index++)&1);
                    Score+=Pick==2 ? -1:1;
                }
                if (P==29) {Pick=Mix;Score+=int(Mix==3);}
                if (P==91 && Mix==3 && Pick==1) ++Score;
                assert(R.Record(Pick,true));
                if (P==28) R.DawnEcho=true;
                assert(R.Friendship()==Score);
                const auto Bond=Score>=4 ? Trust::InSync:Score<=-3 ? Trust::Split:Trust::Partners;
                assert(R.History().Bond==Bond);
            }
            const int Mask=Available(R);
            // Чистая история, общак набран. 1–4 и 7 при «Спелись»,
            // 1–4 и 6 у напарников, только 8–10 после распада.
            assert(Mask==(Score>=4 ? 0x4f:Score<=-3 ? 0x380:0x2f));
            Reload(R);
            assert(Available(R)==Mask);
            if (Mix==1) {Baseline=Score;OldMask=Mask;}
            else if (R.First(91) && Baseline==-4)
            {
                assert(Score==-2 && OldMask==0x380 && Mask==0x2f);
                ++Reunion;
            }
            else if (R.First(91) && Baseline==2)
            {
                assert(Score==4 && OldMask==0x2f && Mask==0x4f);
                ++Sync;
            }
            else assert(OldMask==Mask);
            const auto Saved=R.Encode();
            assert(R.Undo() && R.Record(1+((Bits>>9)&1),true) && R.Encode()==Saved);
            assert(R.Friendship()==Score);
        }
    }
    assert(Reunion==36 && Sync==126);
    std::fprintf(stderr,"DawnPaths: 1024 paired histories, -4 to -2: %d, +2 to +4: %d, same endings: %d\n",
        Reunion,Sync,1024-Reunion-Sync);
}

}

int main()
{
    TrustEdges();
    // Старые P35C1/C2, утерянная сумка, сирена, обе попутки, защита
    // аптечного маршрута при замене мягкой поездки резкой.
    constexpr History Cases[]={
        {0,1,3,0,1,0,false},{0,2,1,0,1,0,true},{8,1,3,1,1,0,false},
        {12,1,3,3,2,3,false},{15,1,3,3,2,3,false},{12,2,2,1,2,0,true},
        {15,3,3,3,2,4,false},{15,3,1,0,1,4,true},{13,3,3,3,2,0,false}
    };
    int Horn=0,Kitchen=0,Both=0,Duets=0;
    std::puts("pass22,item24,news25,help26,door27,damaged,route28,beats28,echo28,mix29,trust29,both31,bus33,kitchen33,paths,endings_checked");
    for (const auto& H:Cases)
    {
        const auto Seed=H.Begin();
        for (int Pick=1;Pick<=Seed.OptionsNow().Count();++Pick)
        {
            const int Route=Pick==3 ? H.Crew:Pick;
            const auto V=Resume(Seed,Pick,Route);
            for (int Beats:{-1,0,1,2})
            {
                const auto R=Deliver(Seed,V,Beats);
                Counts Kept;
                for (int Mix=1;Mix<=R.OptionsNow().Count();++Mix)
                {
                    const auto N=Follow(H,R,Mix);
                    if (Mix==1) Kept=N;
                    if (Mix==2) assert(!N.Bus && !N.Kitchen);
                    if (Mix==3)
                    {
                        assert(Kept==N);
                        Horn+=N.Bus;
                        Kitchen+=N.Kitchen;
                        Both+=N.Both;
                        Duets+=N.Total;
                    }
                    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",H.Pass,H.Item,H.News,H.Help,H.Door,
                        H.Damaged,Route,Beats,R.DawnEcho,Mix,2+int(Mix==3),N.Both,N.Bus,N.Kitchen,N.Total,N.Total*10);
                }
            }
        }
    }
    assert(Horn && Kitchen && Both && Endings==Routes*10);
    std::fprintf(stderr,"DawnPaths: %d stops, %d rejected, %d loads, %d paths, %d endings (7+3). "
        "Mix 3: %d paths, %d cashier+money, %d bus, %d kitchen\n",
        Stops,Rejected,Loads,Routes,Endings,Duets,Both,Horn,Kitchen);
}
