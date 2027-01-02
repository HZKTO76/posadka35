// Из unreal/  c++ -std=c++20 -O2 -UNDEBUG Tests/StarletChoices.cpp -o StarletChoices
// ./StarletChoices > starlet-choices.csv
// Каждая строка объединяет все варианты №25 и №27–33 для указанной ветки №26.
// Из каждой строки доигрываем пример до развязки. Исходы 8–10 предварительные.
#include "../Source/Posadka35/PosadkaWestDrive.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Loads=0,Stops=0,Rejected=0,Finals=0;

Reading Reload(const Reading& R)
{
    Reading Copy;
    assert(Copy.Decode(R.Encode()) && Copy.Encode()==R.Encode());
    assert(Copy.Choice==R.Choice && Copy.Page==R.Page && Copy.WestPass==R.WestPass);
    assert(Copy.DemoDamaged==R.DemoDamaged && Copy.Friendship()==R.Friendship());
    ++Loads;
    return Copy;
}

Reading Play(const Reading& R,int Pick,int Hz)
{
    Rehearsal Game{};
    Game.Book=R;
    Game.Open=true;
    const auto Step=[&](int Number,bool Enter,bool Act,bool Near=true)
    {
        return Game.Step(1./Hz,true,false,false,Enter,Act,Number,Near,true);
    };
    if (R.BeatTest())
    {
        assert(!Step(0,true,false));
        for (int I=0;I<2*Hz && Game.Running();++I) Step(0,false,Pick==1 && I==Hz);
    }
    else if (R.OptionsNow().Count()==1) assert(Pick==1 && Step(0,true,false));
    else
    {
        if (Pick==3 && R.OptionsNow().MapId) assert(!Step(3,false,false,false));
        assert(Step(Pick,false,false));
    }
    assert(Game.Book.Page==R.Page+1 && Game.Book.Choice[R.Page]==Pick);
    return Game.Book;
}

void Check(const Reading& R,int Count)
{
    assert(R.OptionsNow().Count()==Count);
    if (Count==3) return;
    auto Probe=R;
    assert(!Probe.Record(3,true) && Probe.Encode()==R.Encode());
    assert(Probe.Record(1,true));
    auto Tampered=Probe.Encode();
    Tampered[Tampered.size()-2]='3';
    assert(!Probe.Decode(Tampered) && Probe.Choice[R.Page]==1);
    ++Rejected;
}

Reading History(int Route,int Hz)
{
    Reading R;
    // 0 — обычная читка, 1 — ссоры, 2 — свидетели и запись БПАН,
    // 3 — отказ в №12 после сходки, 4 — испорченная демка и голос с пожара.
    const bool Crew=Route>=2,Demo=Route==2 || Route==3;
    while (R.Page<22)
    {
        int Pick=1;
        switch (R.Page)
        {
        case 4: Pick=Demo ? 3:Route==1 ? 2:1;break;
        case 5: case 6: if (Demo) Pick=3;break;
        case 7: case 8: case 11: case 19: case 20: if (Crew) Pick=3;break;
        case 12: Pick=Route==1 || Route==3 ? 2:Crew ? 3:1;break;
        case 13: case 14: if (Crew && Route!=3) Pick=3;break;
        case 15: Pick=Route==1 ? 2:Crew ? 3:1;break;
        case 18: if (Crew) Pick=2;break;
        case 21: if (Route==1 || Route==4) Pick=2;break;
        default: break;
        }
        R=Play(R,Pick,Hz);
        if (R.Page==4) R.DemoDamaged=Route==4;
        R=Reload(R);
    }
    assert(R.FireLead()==Crew && R.HasCrewNumber()==Crew);
    return R;
}

// Контрольная точка у съезда. При загрузке в мотеле W22/ должен исчезнуть.
struct Previous
{
    bool Load(std::string_view S,Reading& R) {return R.Decode(S);}
};
Reading Arrive(const Reading& Prior,int Flags,int Pick,int Hz)
{
    if (!Flags) return Reload(Play(Prior,Pick,Hz));
    using namespace PosadkaWest;
    const auto Begin=[&](Escape& Ride)
    {
        Ride.Begin(!Prior.First(21),Prior.Choice[18]==2,Path().Length());
    };
    Escape V;
    Begin(V);
    V.Pick=Pick;V.Loud=!(Flags&1);V.Strapped=Flags&4;V.Jolts=!(Flags&2);
    Memory Saved,Restart;
    Saved.Remember(V);
    const auto Wire=Saved.Save(Prior,Prior.Encode());
    Previous Earlier;
    Reading R;
    assert(Wire.starts_with("W22/") && Restart.Load(Wire,R,Earlier) && R.Encode()==Prior.Encode());
    Escape Resumed;
    Begin(Resumed);
    Restart.Resume(Resumed);
    assert(Resumed.Now==Stage::Reply && Resumed.Pick==Pick && Resumed.Pass()==Flags);
    R=Play(R,Pick,Hz);
    R.WestPass=Resumed.Pass();
    const auto Motel=Restart.Save(R,R.Encode());
    assert(Motel.starts_with("P35C3/") && Restart.Load(Motel,R,Earlier) && !Restart.Pick);
    assert(!Restart.Load("W22/101/"+Motel,R,Earlier) && R.Encode()==Motel);
    ++Stops;
    return Reload(R);
}

int Endings(const Reading& Seed,int Hz)
{
    int Mask=0;
    for (bool Fight:{false,true}) for (bool Cruel:{false,true})
    for (bool Funded:{false,true}) for (int Deal:{1,2})
    {
        auto R=Seed;
        while (R.Page<93)
        {
            const int P=R.Page;
            const bool Loss=Fight && (P==45 || P==49 || P==66 || P==76 || P==90 || P==91);
            const int Pick=P==92 ? Deal:P==59 ? 3:
                (Loss || (P==44 && Cruel) || P==56 || (P==36 && !Funded)) ? 2:1;
            R=Play(R,Pick,Hz);
        }
        R=Reload(R);
        const bool Violent=Seed.Choice[26]==2 || Cruel;
        const int Balance=Seed.Friendship()+(Fight ? -6:6);
        const bool Split=Balance<=-3;
        assert(R.Friendship()==Balance && (R.History().Record==Profile::Violent)==Violent);
        assert(R.History().GarageDollars==(Funded ? 2'000'000:1'950'000));
        assert(R.OptionsNow().Count()==(Split || Deal==1 ? 3:2));
        for (int Pick=1;Pick<=R.OptionsNow().Count();++Pick)
        {
            auto Done=Reload(Play(R,Pick,Hz));
            const int Expected=Split ? 7+Pick:Deal==1 ? Pick:Pick==1 ? 4:
                Violent ? 5:Balance>=4 && Funded ? 7:6;
            const auto Result=Done.Result();
            assert(Done.Finished() && Result && int(Result->Id)==Expected);
            assert(Provisional(Result->Id)==Split);
            assert(Done.Undo() && !Done.Result() && Done.Encode()==R.Encode());
            Mask|=1<<(Expected-1);
            ++Finals;
        }
    }
    // Удар исключает чистый профиль. Четыре ранних ссоры исключают «Спелись»,
    // четыре примирения — распад даже после шести оставшихся ссор.
    int Expected=31;
    if (Seed.Choice[26]!=2) Expected|=Seed.Friendship()>=-2 ? 96:32;
    if (Seed.Friendship()<=3) Expected|=896;
    assert(Mask==Expected);
    return Mask;
}

struct Totals
{
    int Runs=0,Pair=0,Lift=0,Both=0,Kitchen=0,Signals=0,Bus=0;
    Reading Sample;
    void Add(const Reading& R)
    {
        ++Runs;
        Pair+=R.Extra(25);Lift+=R.Extra(28);Both+=R.Extra(31);Kitchen+=R.Extra(33);
        Signals+=R.Choice[32]==2;
        Bus+=R.Extra(33) && R.HornExit();
        Sample=R;
    }
};

void Expand(const Reading& R,Totals& T,int Hz)
{
    const int P=R.Page;
    if (P==34)
    {
        if (R.Extra(33)) assert(std::string_view(R.Recall()).find(R.FireLead() ? "Данка":"Вики")!=std::string_view::npos);
        assert(R.HornExit()==(R.Choice[32]==2 && R.Choice[31]!=2));
        T.Add(R);
        return;
    }
    int Count=2;
    switch (P)
    {
    case 27:
        assert(std::string_view(R.Recall()).find(R.Extra(26) ? "литейки":R.First(26) ? "чека":"дверь")!=std::string_view::npos);
        Count=1;break;
    case 28: Count+=R.Extra(24) && (R.WestPass&2) && R.Choice[22]!=2;break;
    case 29: case 30: break;
    case 31: Count+=R.First(30) && R.Choice[26]!=2;break;
    case 32: Count=1+int(R.Extra(25) && R.First(29));break;
    case 33: Count+=((R.WestPass&5)==4 || R.Choice[32]==2) && R.First(29) && R.Choice[31]!=2;break;
    default: assert(false);
    }
    Check(R,Count);
    for (int Pick=1;Pick<=Count;++Pick)
    {
        auto Child=Reload(Play(R,Pick,Hz));
        Expand(Child,T,Hz);
        assert(Child.Undo() && Child.Encode()==R.Encode());
    }
}
}

int main()
{
    std::puts("history,hz,west_pass,reply22,help23,answer24,pick26,friendship,runs,pair25,lift28,both31,exit33,signal32,bus33,ending_mask");
    int Rows=0,Runs=0,Mask[4]{},CrewMask[4]{},Lift=0,Kitchen=0,Both=0,Bus=0,Signals=0;
    for (int Route=0;Route<=4;++Route) for (int Pass:{0,8,9,10,11,12,13,14,15})
    {
        // Время влияет на QTE до мотеля и после него. В №23–33 решения
        // читки бессрочные, прогоняем каждую комбинацию один раз.
        const int Hz=30<<((Route+Pass)%3);
        const auto Prior=History(Route,Hz);
        for (int Answer=1;Answer<=Prior.OptionsNow().Count();++Answer)
        for (int Desk:{1,2})
        {
            const auto AtDesk=Arrive(Prior,Pass,Answer,Hz);
            Check(AtDesk,2);
            const auto Room=Reload(Play(AtDesk,Desk,Hz));
            Check(Room,2+int((Pass&5)==5));
            for (int Finding=1;Finding<=Room.OptionsNow().Count();++Finding)
            {
                const auto Broadcast=Reload(Play(Room,Finding,Hz));
                Check(Broadcast,2+int(Route==2 || Route==3));
                const bool Extra=Desk==2 && Finding!=2;
                for (int Pick=1;Pick<=2+int(Extra);++Pick)
                {
                    Totals T;
                    for (int News=1;News<=Broadcast.OptionsNow().Count();++News)
                    {
                        const auto Meet=Reload(Play(Broadcast,News,Hz));
                        Check(Meet,2+int(Extra));
                        if (Desk==1)
                        {
                            const std::string_view Line=Meet.Recall();
                            assert(Line.find(News==1 ? "Илья":News==2 ? "радио":"гудка")!=Line.npos);
                        }
                        const auto Action=Reload(Play(Meet,Pick,Hz));
                        Expand(Action,T,Hz);
                    }
                    assert(T.Runs>0 && (T.Both>0)==(Pick!=2));
                    const int Reached=Endings(T.Sample,Hz);
                    Mask[Pick]|=Reached;
                    if (T.Sample.FireLead()) CrewMask[Pick]|=Reached;
                    auto Undo=T.Sample;
                    while (Undo.Page>23) assert(Undo.Undo());
                    assert(Reload(Undo).Encode()==AtDesk.Encode());
                    assert(Undo.Undo() && !Undo.WestPass && Undo.Encode()==Prior.Encode());
                    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Route,Hz,Pass,Answer,Desk==2,
                        Finding,Pick,T.Sample.Friendship(),T.Runs,T.Pair,T.Lift,T.Both,T.Kitchen,T.Signals,T.Bus,Reached);
                    ++Rows;Runs+=T.Runs;Lift+=T.Lift;Both+=T.Both;Kitchen+=T.Kitchen;Signals+=T.Signals;Bus+=T.Bus;
                }
            }
        }
    }
    assert(Bus>0 && Signals>Bus && Kitchen>Bus);
    assert(Runs>0 && Both>0 && Lift>0 && Kitchen>0 && Finals>0);
    assert(Mask[1]==1023 && Mask[2]==927 && Mask[3]==1023);
    assert(CrewMask[1]==1023 && CrewMask[2]==927 && CrewMask[3]==1023);
    std::fprintf(stderr,"StarletChoices: %d rows, %d paths, %d lifts, %d combined rescues, %d exits (%d by bus), %d signals, "
        "%d W22 loads, %d journal reloads, %d rejected edits, %d endings tested. Masks 26: %d/%d/%d\n",
        Rows,Runs,Lift,Both,Kitchen,Bus,Signals,Stops,Loads,Rejected,Finals,Mask[1],Mask[2],Mask[3]);
    return std::fflush(stdout)==0 ? 0:1;
}
