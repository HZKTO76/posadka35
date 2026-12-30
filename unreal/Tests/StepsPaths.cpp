// №29. От действий на балконе до конверта Вики и ответа через стену.
#include "../Source/Posadka35/PosadkaSteps.h"
#include "../Source/Posadka35/PosadkaDawn.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaSteps;
using PosadkaChapters::Reading;
int Walks=0,Reviews=0,Loads=0,Rejected=0,Paths=0,Finals=0;

void Reload(Reading& R)
{
    const auto S=R.Encode();
    Reading B;
    assert(S.size()<=128 && B.Decode(S) && B.Encode()==S && B.Choice==R.Choice);
    assert(B.StepsLate==R.StepsLate && B.StepsTogether==R.StepsTogether && B.DawnEcho==R.DawnEcho && B.ShiftHelp==R.ShiftHelp);
    assert(B.Friendship()==R.Friendship() && B.OptionsNow().Count()==R.OptionsNow().Count());
    R=B;
    ++Loads;
}

void Reject(Reading& R,const std::string& Broken)
{
    const auto Old=R.Encode();
    const bool Tape=R.StepsTogether;
    assert(!R.Decode(Broken) && R.Encode()==Old && R.StepsTogether==Tape);
    ++Rejected;
}

struct History
{
    int Pass,News,Fight,Door;
    bool Damaged,Hurt,Echo;
    Reading Start() const
    {
        Reading R;
        R.DemoDamaged=Damaged;
        while (R.Page<23)
        {
            const int P=R.Page;
            assert(R.Record(News==3 && (P==4 || P==5) ? 3:P==12 || (Hurt && P==21) ? 2:1,true));
        }
        R.WestPass=Pass;
        assert(R.Record(2,true) && R.Record(1,true) && R.Record(News,true) && R.Record(Fight,true));
        R.ShiftHelp=Door==2;
        assert(R.Record(Door,true));
        PosadkaDawn::Take V;
        assert(V.Choose(R,R.FoundryRide() ? 3:2));
        V.Room();
        for (int I=0;I<260 && !V.Ready();++I) V.Advance(.1,Echo ? 1:2,V.Window());
        assert(V.Ready() && V.Duet()==Echo && R.Record(V.Choice(),true));
        R.DawnEcho=V.Duet();
        Reload(R);
        assert(R.Page==29 && R.Friendship()==2 && !R.StepsTogether);
        Reject(R,"B29/"+R.Encode());
        return R;
    }
};

// Все 3^6 порядков шагов. 0 — на открытии окна, 1 — под руку,
// 2 — точно на правой границе, уже мимо отсчёта. Каждое третье
// обращение за помощью моделируем через оступившуюся ногу.
Take Walk(const Reading& Seed,int Code,int Hz)
{
    const double Dt=1./Hz;
    Take V;
    V.Begin(Seed);
    int Hits=0,Help=0,Missed=0;
    const auto Until=[&](Phase P)
    {
        for (int I=0;I<8*Hz && V.Now!=P;++I) V.Advance(Dt);
        assert(V.Now==P);
    };
    for (int I=0;I<6;++I,Code/=3)
    {
        Until(Phase::Wait);
        assert(V.Done==I && V.Left()==!(I%2));
        const int Kind=Code%3;
        if (Kind==1)
        {
            if (Help%3==2)
            {
                V.Advance(Dt,{!V.Left(),V.Left()});
                assert(V.Now==Phase::Slip && V.Misses==Missed+1);
                ++Missed;
                Until(Phase::Support);
            }
            else V.Advance(Dt,{false,false,true});
            Until(Phase::Wait);
            V.Advance(Dt,{false,false,true});
            assert(V.Braced && V.Now==Phase::Wait && V.Help==Help);
            ++Help;
        }
        else
        {
            const int Delay=int(std::lround(Hz*(V.Open()+(Kind==2 ? .5:0.))));
            for (int J=0;J<Delay;++J) V.Advance(Dt);
            assert(V.Beat()==(Kind==0));
            Hits+=Kind==0;
        }
        V.Advance(Dt,{V.Left(),!V.Left()});
        assert(V.Now==Phase::Stride && V.Help==Help && V.Hits==Hits);
    }
    Until(Phase::Ready);
    V.Advance(Dt,{false,false,true});
    Until(Phase::Choose);
    assert(V.Done==6 && !V.Mix && !V.Saved() && !V.Together());
    if (!Seed.DawnEcho)
    {
        V.Advance(Dt,{false,false,false,3});
        assert(V.Now==Phase::Choose && !V.Mix);
    }
    ++Walks;
    return V;
}

void Listen(Take& V,int Mix,int Hz)
{
    const double Dt=1./Hz;
    V.Advance(Dt,{false,false,false,Mix});
    assert(!V.Saved() && V.Now==Phase::Play);
    for (int I=1;I<6*Hz;++I) V.Advance(Dt);
    assert(V.Saved() && V.Mix==Mix);
    ++Reviews;
}

Reading Accept(const Reading& Before,const Take& V)
{
    Reading R=Before;
    assert(V.Saved() && R.Record(V.Mix,true));
    R.StepsTogether=V.Together();
    const auto Disk=R.Encode();
    assert(Disk.starts_with("B29/")==V.Together());
    Reload(R);
    assert(R.Page==30 && R.OptionsNow().Count()==2+int(V.Together()));
    assert(R.Friendship()==2+int(V.Mix==3));
    assert((std::string_view(R.Recall()).find("шестой")!=std::string_view::npos)==V.Together());
    auto Undo=R;
    assert(Undo.Undo() && !Undo.StepsTogether && Undo.Encode()==Before.Encode());
    assert(Undo.Undo() && !Undo.DawnEcho && Undo.Page==28);
    Reload(Undo);
    if (V.Together())
    {
        Reject(R,"B29/"+Disk);
        Reject(R,"B29/"+Disk.substr(4)+".");
        Reject(R,Disk+std::string(1,'\0'));
        if (V.Mix==3) Reject(R,"B29/"+Disk.substr(8));
        Reject(R,"D28/"+Disk);
        Reject(R,"S26/"+Disk);
        auto Muted=Disk;
        Muted[Muted.size()-2]='2';
        Reject(R,Muted);
        for (size_t N=0;N<Disk.size();++N) Reject(R,Disk.substr(0,N));
        // Предыдущая версия хранила сам ответ, но не совместные шаги.
        auto Old=R;
        assert(Old.Decode(Disk.substr(4)) && !Old.StepsTogether && Old.OptionsNow().Count()==2);
        assert(!Old.Record(3,true) && Old.Friendship()==R.Friendship());
    }
    else
    {
        assert(!R.Record(3,true));
        if (V.Mix==2) Reject(R,"B29/"+Disk);
    }
    return R;
}

// Одни и те же роли и общак ровно на пороге. Ответ в №91 проверяем
// с обеих сторон границы «Спелись», независимо от зарплаты в №30.
int Finish(Reading R,int Losses,bool Violent,bool Answer)
{
    const bool Fight=R.Choice[26]==2 || Violent;
    int N=0;
    while (R.Page<91)
    {
        const int P=R.Page;
        const bool Argue=(P==45 || P==49 || P==66 || P==76 || P==90) && N++<Losses;
        assert(R.Record(P==59 ? 3:Argue || (Violent && P==44) ? 2:1,true));
    }
    const auto Prior=R.Encode();
    const int Score=8-2*Losses-(Answer ? 0:2)+(R.Extra(29) ? (Answer ? 2:1):0);
    assert(R.Record(Answer ? 1:2,true) && R.Friendship()==Score);
    assert((std::string_view(R.Recall()).find("Две доли")!=std::string_view::npos)==(Answer && R.Extra(29)));
    Reload(R);
    assert(R.History().GarageDollars==PosadkaChapters::GarageTarget);
    int Mask=0;
    for (int Side:{1,2})
    {
        auto Site=R;
        assert(Site.Record(Side,true));
        for (int Pick=1;Pick<=Site.OptionsNow().Count();++Pick)
        {
            auto End=Site;
            assert(End.Record(Pick,true) && End.Result());
            const int Id=Score<=-3 ? 7+Pick:Side==1 ? Pick:Pick==1 ? 4:Fight ? 5:Score>=4 ? 7:6;
            assert(int(End.Result()->Id)==Id);
            Reload(End);
            assert(End.Result() && int(End.Result()->Id)==Id);
            Mask|=1<<(Id-1);
            ++Finals;
        }
    }
    assert(R.Undo() && R.Encode()==Prior);
    return Mask;
}

void Continue(const Reading& Seed,const History& H,int WalkCount)
{
    for (int Pay=1;Pay<=Seed.OptionsNow().Count();++Pay)
    {
        auto Fair=Seed;
        assert(Fair.Record(Pay,false));
        Reload(Fair);
        if (Pay==3)
        {
            Reject(Fair,Fair.Encode().substr(4));
            const auto Phrase=H.Fight==2 ? "драки":"зарплату";
            assert(std::string_view(Fair.Recall()).find(Phrase)!=std::string_view::npos);
        }
        const bool Both=H.Fight!=2 && (Pay!=2 || H.Door==2);
        assert(Fair.OptionsNow().Count()==2+int(Both));
        const bool Signals=H.News==3 && Seed.Choice[29]!=2;
        int Routes=0,Bus=0,Kitchen=0,Ends=0;
        for (int Cashier=1;Cashier<=2+int(Both);++Cashier)
        for (int Signal=1;Signal<=1+int(Signals);++Signal)
        {
            auto Escape=Fair;
            assert(Escape.Record(Cashier,true) && Escape.OptionsNow().Count()==1+int(Signals));
            assert(Escape.Record(Signal,true));
            const bool Alive=Cashier!=2 && Seed.Choice[29]!=2;
            const bool Horn=Alive && Signal==2;
            const bool Siren=Alive && (H.Pass&5)==4;
            assert(Escape.HornExit()==Horn && Escape.SoundCheck()==Siren);
            assert(Escape.OptionsNow().Count()==2+int(Horn || Siren));
            for (int Leave=1;Leave<=Escape.OptionsNow().Count();++Leave)
            {
                auto R=Escape;
                assert(R.Record(Leave,true));
                Reload(R);
                Bus+=Leave==3 && Horn;
                Kitchen+=Leave==3 && !Horn;
                ++Routes;
                Ends|=Finish(R,0,false,true);
                Ends|=Finish(R,0,true,true);
                Ends|=Finish(R,3,false,true);
                Ends|=Finish(R,3,false,false);
                Ends|=Finish(R,5,false,false);
                while (R.Page>30) assert(R.Undo());
                assert(R.Encode()==Seed.Encode());
            }
        }
        Paths+=Routes;
        assert(Ends==(H.Fight==2 ? 0x39f:0x3ff));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            H.Pass,H.News,H.Fight,H.Door,H.Damaged,H.Hurt,H.Echo,Seed.Choice[29],Seed.StepsTogether,
            WalkCount,Pay,Both,Bus,Kitchen,Routes,Ends);
    }
}
}

int main()
{
    constexpr History Cases[]={
        {0,1,1,1,false,false,false},{0,1,1,1,true,true,true},
        {12,3,1,1,false,true,true},{15,3,3,2,false,false,true},
        {12,3,2,1,false,false,true},{12,1,1,2,true,true,false}
    };
    std::puts("west22,news25,choice26,door27,damaged,hurt,echo28,mix29,together,walks_per_hz,pay30,both31,bus33,kitchen33,paths,ending_mask");
    for (const auto& H:Cases)
    {
        const Reading Seed=H.Start();
        const auto Base=Seed.Encode();
        for (const auto* Bad:{"L","L00/","L18/","L-1/","L01+","L01/","L01/L01/"})
        {
            auto R=Seed;
            Reject(R,Bad+Base);
        }
        for (unsigned Mask=0;Mask<64;++Mask)
        {
            auto R=Seed;
            assert(R.Record(1,true));
            R.StepsLate=Mask;
            Reload(R);
            if (std::popcount(Mask)>3) Reject(R,"B29/"+R.Encode());
            else {R.StepsTogether=true;Reload(R);}
            if (Mask)
            {
                auto Clean=R.Encode();
                Clean[Clean.size()-2]='2';
                Reject(R,Clean);
            }
            assert(R.Undo() && !R.StepsLate && R.Encode()==Base);
        }
        int Reference[4][2]{};
        Reading Saved[4][2];
        for (int Hz:{30,60,120})
        {
            int Count[4][2]{};
            for (int Code=0;Code<729;++Code)
            {
                auto V=Walk(Seed,Code,Hz);
                for (int Mix=1;Mix<=Seed.OptionsNow().Count();++Mix)
                {
                    Listen(V,Mix,Hz);
                    const bool Tape=(V.Hits>=4 || V.Help>=3) && Mix!=2;
                    assert(V.Together()==Tape && Seed.Encode()==Base);
                    if (Count[Mix][Tape]==0 && Hz==30) Saved[Mix][Tape]=Accept(Seed,V);
                    else
                    {
                        auto Other=Seed;
                        assert(Other.Record(V.Mix,true));
                        Other.StepsTogether=V.Together();
                        assert(Other.Encode()==Saved[Mix][Tape].Encode());
                    }
                    ++Count[Mix][Tape];
                }
                if (Code==0)
                {
                    Listen(V,1,Hz);
                    assert(V.Together());
                    Listen(V,2,Hz);
                    assert(!V.Together());
                    Listen(V,1,Hz);
                    assert(V.Together());
                }
                // Повтор не переносит ранее выбранный дубль и набранные шаги.
                V.Begin(Seed);
                assert(!V.Mix && !V.Done && !V.Hits && !V.Help && !V.Misses && !V.Saved());
            }
            // При четырёх попаданиях не остаётся трёх шагов под руку.
            // Учитываем каждую непересекающуюся группу отдельно.
            constexpr int Together=(15*4+6*2+1)+(20*8+15*4+6*2+1);
            for (int Mix=1;Mix<=Seed.OptionsNow().Count();++Mix)
            for (int Tape:{0,1})
            {
                const int Eligible=Mix==2 ? 0:Together;
                assert(Count[Mix][Tape]==(Tape ? Eligible:729-Eligible));
                if (Hz==30) Reference[Mix][Tape]=Count[Mix][Tape];
                else assert(Reference[Mix][Tape]==Count[Mix][Tape]);
            }
        }
        for (int Mix=1;Mix<=Seed.OptionsNow().Count();++Mix)
        for (int Tape:{0,1})
        {
            if (!Reference[Mix][Tape]) continue;
            Continue(Saved[Mix][Tape],H,Reference[Mix][Tape]);
        }
    }
    std::fprintf(stderr,"StepsPaths: 729 walks x 6 histories x 30/60/120 Hz, %d walks, "
        "%d reviews, %d paths, %d finals, %d loads, %d rejected slots\n",
        Walks,Reviews,Paths,Finals,Loads,Rejected);
}
