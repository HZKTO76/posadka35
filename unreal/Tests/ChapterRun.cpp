// Из unreal/. Только ввод в Rehearsal::Step, без прямой записи решений.
// c++ -std=c++20 -O2 -UNDEBUG Tests/ChapterRun.cpp -o /tmp/chapter-run
// /tmp/chapter-run > /tmp/chapter-run.csv
#include "../Source/Posadka35/PosadkaChapters.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaChapters;
struct Keys
{
    bool Safe=true,Toggle=false,Undo=false,Enter=false,Hit=false;
    int Pick=0;
    bool Spot=false,Right=true;
};

struct Session
{
    Rehearsal Game;
    int Hz;
    int Roles=0,Third=0,Good=0,Miss=0,Loads=0;

    void Tick(Keys K={},bool Changed=false)
    {
        const bool Saved=Game.Step(float(1./Hz),K.Safe,K.Toggle,K.Undo,K.Enter,K.Hit,K.Pick,K.Spot,K.Right);
        assert(Saved==Changed);
    }
    void Start()
    {
        Tick({.Enter=true,.Pick=1}); // закрыто
        Tick({.Toggle=true,.Undo=true,.Enter=true,.Pick=1});
        assert(Game.Open && !Game.Running());
    }
    void Reject(const std::string& Bad)
    {
        const auto Save=Game.Book.Encode();
        const bool Loaded=Game.Book.Decode(Bad);
        assert(!Loaded && Game.Book.Encode()==Save);
    }
    // Нажатое до начала окна не срабатывает. Последний видимый кадр
    // окна должен ещё принимать ввод, а после промаха результат неизменен.
    void Beat(bool Success,bool Last)
    {
        const auto Before=Game.Book.Encode();
        Tick({.Hit=true,.Pick=1});
        assert(!Game.Running());
        for (auto Cancel:{Keys{.Undo=true,.Hit=true},Keys{.Safe=false,.Toggle=true},
                          Keys{.Toggle=true,.Hit=true},Keys{.Hit=true,.Right=false}})
        {
            Tick({.Enter=true,.Hit=true,.Pick=2});
            assert(!Game.Running());
            Tick({.Enter=true});
            assert(Game.Running() && !Game.Window());
            Tick({.Hit=true});
            assert(!Game.Window());
            Rehearsal Restart;
            const bool Loaded=Restart.Book.Decode(Game.Book.Encode());
            assert(Loaded && Restart.Book.Encode()==Before && !Restart.Running());
            Tick(Cancel);
            assert(!Game.Running() && Game.Book.Encode()==Before);
            if (!Game.Open) Start();
        }
        Tick({.Enter=true});
        for (double Dt:{0.,-1.,std::numeric_limits<double>::quiet_NaN()})
        {
            const bool Changed=Game.Step(Dt,true,false,false,false,true,0,false,true);
            assert(!Changed && !Game.Elapsed);
        }
        const int FirstFrame=(65*Hz+99)/100;
        const int Deadline=(145*Hz+99)/100;
        const int Decision=Success && !Last ? FirstFrame+1:Deadline;
        for (int Frame=1;Frame<=Decision;++Frame)
        {
            assert(Game.Window()==(Frame>FirstFrame));
            const bool Hit=Frame==FirstFrame || (Success && Frame==Decision);
            Tick({.Hit=Hit},Frame==Decision);
        }
        assert(!Game.Running());
        if (Success) ++Good;
        else { ++Miss; Tick({.Hit=true}); }
    }
    void Page(int Pick,bool Last)
    {
        auto& R=Game.Book;
        const int N=R.Page;
        const auto O=R.OptionsNow();
        const auto Before=R.Encode();
        assert(!R.Result() && Pick>=1 && Pick<=O.Count() && *O.Label(Pick) && *R.Place());
        if (Cards[N].Role!='B')
        {
            Tick({.Enter=true,.Hit=true,.Pick=Pick,.Spot=true,.Right=false});
            assert(!Game.Running() && R.Encode()==Before);
            ++Roles;
        }
        if (N==75 && R.Choice[74]==2)
        {
            assert(Game.NeedsRing());
            Tick({.Enter=true});Tick({.Pick=1});Tick({.Pick=2});
            for (int frame=0;frame<Hz*6 && !Game.Ring.InReach(R.First(72));++frame) Tick();
            assert(Game.Ring.InReach(R.First(72)));
            Tick({.Hit=true});
            for (int frame=0;frame<Hz && Game.NeedsRing();++frame) Tick();
            assert(Game.Ring.Caught() && !Game.NeedsRing() && R.Encode()==Before);
        }
        Tick({.Pick=-1});
        Tick({.Pick=O.Count()+1,.Spot=true});
        if (O.MapId)
        {
            assert(O.Spot && *O.Spot && O.Count()==3);
            Tick({.Pick=3}); // третья кнопка вне точки
        }
        if (O.Count()>1 && !R.BeatTest())
        {
            Tick({.Enter=true});
            // Пробуем остальные кнопки в копии сеанса. Повтор после Undo
            // должен предлагать тот же список, независимо от первого ответа.
            auto Probe=*this;
            for (int I=O.Count();I>0;--I)
            {
                assert(*O.Label(I));
                Probe.Tick({.Pick=I,.Spot=O.MapId!=nullptr},true);
                Probe.Tick({.Undo=true},true);
                assert(Probe.Game.Book.Encode()==Before && Probe.Game.Book.OptionsNow().Count()==O.Count());
            }
        }
        assert(R.Encode()==Before);
        if (R.BeatTest()) Beat(Pick==1,Last);
        else Tick({.Enter=O.Count()==1,.Pick=O.Count()>1 ? Pick:0,.Spot=O.MapId!=nullptr},true);
        assert(R.Page==N+1 && R.Choice[N]==Pick);
        Third+=Pick==3;

        // Возвращаемся назад, затем запускаем чистый сеанс из того же слота.
        // Повреждённая запись не должна частично заменить текущую книгу.
        const auto Complete=R;
        const auto Save=R.Encode();
        auto Broken=Save;
        Broken[Broken.size()-2]=char('1'+O.Count());
        Reject(Broken);
        Reject(Save.substr(0,Save.size()-1));
        Tick({.Undo=true,.Enter=true,.Hit=true,.Pick=1},true);
        assert(R.Encode()==Before && R.Choice[N]==0 && !R.Result());
        Game={};
        const bool Loaded=R.Decode(Save);
        assert(Loaded && R.Encode()==Save && R.Page==Complete.Page && R.Choice==Complete.Choice);
        assert(std::string_view(R.Recall())==Complete.Recall());
        ++Loads;
        Start();
        assert(R.Encode()==Save);
    }
};

// Суммы заданы независимо от History(). Сравниваем решения у автобуса,
// промах с помощью Бпанчика и без, долю Антона, аренду машины и ДК.
struct Budget
{
    const char* Name;
    int Cash;
    int Stage36=2,Path53=2,Bus54=3,Door56=1,Wait57=1,Plan59=3,Car61=1,Set63=1,Tip69=2,Hall70=2;
};
constexpr Budget Plans[]={
    {.Name="kasper",.Cash=2'050'000},
    {.Name="miss",.Cash=2'000'000,.Door56=2},
    {.Name="support",.Cash=2'050'000,.Stage36=1,.Door56=2},
    {.Name="detour",.Cash=2'050'000,.Bus54=2},
    {.Name="no_detour",.Cash=2'000'000,.Path53=1,.Bus54=2},
    {.Name="wait_miss",.Cash=1'950'000,.Bus54=1,.Door56=2},
    {.Name="no_set",.Cash=1'950'000,.Set63=2},
    {.Name="early",.Cash=1'950'000,.Wait57=2},
    {.Name="rental",.Cash=1'950'000,.Car61=2},
    {.Name="club",.Cash=1'500'000,.Bus54=2,.Plan59=2,.Set63=2},
    {.Name="bank",.Cash=2'100'000,.Bus54=2,.Plan59=1,.Set63=2},
    {.Name="hall",.Cash=2'050'000,.Bus54=2,.Plan59=1,.Set63=2,.Hall70=1},
    {.Name="sponsor",.Cash=2'100'000,.Bus54=2,.Plan59=1,.Set63=2,.Tip69=1,.Hall70=1}
};

struct Route
{
    int Score;
    Budget Plan;
    bool Violent,Deal;
    int Last;
    int Pick(const Reading& R) const
    {
        const int N=R.Page;
        const bool Bonus=Plan.Plan59==3;
        int Index=0;
        for (int Step:{4,12,22,24,45,49,66,76,90,91})
        {
            if (N==Step && (N==22 || N==76) && R.OptionsNow().Count()==3 && Index<(Score+10)/2) return 3;
            if (N==Step) return Index>=(Score+10)/2 ? 2 : N==12 && Bonus ? 3:1;
            ++Index;
        }
        switch (N)
        {
        case 2: return Bonus ? 3:2;
        case 26: return Violent && !Bonus ? 2:1;
        case 30: return Bonus ? 1:2;
        case 36: return Plan.Stage36;
        case 44: return Violent && Bonus ? 2:1;
        case 42: case 51: return Bonus ? 1:2;
        case 71: return Bonus ? 2:1;
        case 53: return Plan.Path53;
        case 54: return Plan.Bus54;
        case 56: return Plan.Door56;
        case 57: return Plan.Wait57;
        case 59: return Plan.Plan59;
        case 61: return Plan.Car61;
        case 63: return Plan.Set63;
        case 69: return Plan.Tip69;
        case 70: return Plan.Hall70;
        case 87: case 88: return Bonus ? 1:2;
        case 92: return Deal ? 1:2;
        case 93: return Last;
        default:
            if (R.BeatTest()) return (N+Score/2)%2 ? 1:2;
            return Bonus ? R.OptionsNow().Count():1;
        }
    }
};

int Run(int Hz,Route Path)
{
    Session S{{},Hz};
    S.Start();
    S.Tick({.Undo=true});
    S.Reject("P35C0/.");
    auto& R=S.Game.Book;
    const bool Split=Path.Score<=-3,Sync=Path.Score>=4;
    for (int N=0;N<94;++N)
    {
        assert(R.Page==N && !R.Finished());
        const bool Extra=R.OptionsNow().Count()==3;
        if (N==15) assert(Extra==R.Extra(11));
        if (N==19) assert(Extra==(R.Extra(11) && R.Choice[18]==2));
        if (N==34) assert(Extra==(R.Extra(19) && R.Extra(20)));
        if (N==44) assert(Extra==(R.Extra(34) || (R.Extra(20) && R.Choice[34]==2)));
        if (N==22) assert(Extra==(R.Choice[18]==2));
        if (N==25) assert(Extra==(R.DriverWitness() && R.Extra(5)));
        if (N==31) assert(Extra==(R.First(30) && (R.First(26) || R.Extra(26))));
        if (N==37) assert(Extra==(R.Choice[2]!=2));
        if (N==47) assert(Extra==((R.First(35) || R.Extra(35)) && R.First(36)));
        if (N==50) assert(R.OptionsNow().Count()==3);
        if (N==52) assert(Extra==((R.First(42) || R.Extra(47) || R.Extra(50) || R.Extra(49) || R.CoinMix()) && R.First(51)));
        if (N==76) assert(Extra==(R.Choice[71]==2 && R.First(72)));
        if (N==81) assert(Extra==(R.First(45) && R.Extra(52)));
        if (N==54) assert(Extra==(R.Extra(37) && R.Choice[53]==2));
        if (N==68) assert(Extra==R.Extra(12));
        if (N==89) assert(Extra==(R.Choice[87]!=2 || R.First(88) || R.PortWitness));
        if (N==93)
        {
            assert(R.OptionsNow().Count()==(Split || Path.Deal ? 3:2));
            assert(R.Captain()==(Path.Deal ? Vitya::Deal:Vitya::Shoot));
        }
        S.Page(Path.Pick(R),Path.Deal);
        const int Score=R.Friendship();
        const auto Expected=Score<=-3 ? Trust::Split:Score>=4 ? Trust::InSync:Trust::Partners;
        assert(R.History().Bond==Expected);
    }
    const auto Past=R.History();
    assert(R.Finished() && S.Loads==94 && S.Good+S.Miss==5);
    assert(R.Friendship()==Path.Score && Past.GarageDollars==Path.Plan.Cash);
    assert(Past.Record==(Path.Violent ? Profile::Violent:Profile::Clean));
    S.Tick({.Enter=true,.Hit=true,.Pick=2});
    const int Swim=Path.Violent ? 5 : Sync && Path.Plan.Cash>=2'000'000 ? 7:6;
    const int Expected=Split ? 7+Path.Last : Path.Deal ? Path.Last : Path.Last==1 ? 4:Swim;
    const auto Result=R.Result();
    assert(Result && int(Result->Id)==Expected && Provisional(Result->Id)==Split);
    assert(Result->MoneyForCar==((Expected==4 || Expected==5) && Path.Plan.Cash>=2'000'000));
    std::printf("%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Path.Plan.Name,Path.Score,Path.Plan.Cash,int(Path.Violent),
                int(Path.Deal),Path.Last,Expected,S.Loads,S.Roles,S.Third,S.Good,S.Miss);
    return Expected;
}
}

// Check each prerequisite in isolation, including save replay and losing an
// unlocked branch on rewind. A choice hidden on that route cannot be injected.
static void GarageAndTribute()
{
    for (int Mask=0;Mask<32;++Mask)
    {
        Reading R;
        for (int N=0;N<=81;++N)
        {
            int Pick=1;
            if (N==42 && !(Mask&1)) Pick=2;
            if (N==51 && !(Mask&2)) Pick=2;
            if (N==45 && !(Mask&4)) Pick=2;
            if (N==71 && (Mask&8)) Pick=2;
            if (N==72 && !(Mask&16)) Pick=2;
            if (N==52 || N==76 || N==81)
            {
                const int Need=N==52 ? 3:N==76 ? 24:7;
                const bool Unlocked=(Mask&Need)==Need;
                auto Forged=R.Encode();
                Forged.insert(Forged.size()-1,"3");
                Reading Probe;
                assert(Probe.Decode(Forged)==Unlocked);
                assert(R.Record(3,false)==Unlocked);
                if (!Unlocked) assert(R.Record(1,false));
                assert(*R.Recall());
                if (Unlocked)
                {
                    assert(R.Encode()==Probe.Encode() && std::string_view(R.Recall())==Probe.Recall());
                    assert(R.Undo() && R.Record(3,false));
                }
            }
            else assert(R.Record(Pick,false));
        }
        assert(R.Extra(52)==((Mask&3)==3));
        assert(R.Extra(76)==((Mask&24)==24));
        assert(R.Extra(81)==((Mask&7)==7));
        assert(R.Undo() && R.Record(1,false) && !R.Extra(81));
    }
}

// Из журналов предельной длины у стадиона вводим решения только через Step.
// В №89 должны сохраниться и доступность третьей кнопки, и причина её появления.
void Landing(int Hz)
{
    int Passed=0,Blocked=0;
    for (bool Live:{false,true}) for (int Dog:{1,2,3}) for (int Crew:{1,2})
    {
        const auto Base=std::string("R/K/E30/B29/L20/D28/S26/P35C3/0E/")+
            "111133133113211111211112133233332"+std::string(51,'1')+
            (Live ? 'a':'1')+'b'+'c'+'.';
        Session S{{},Hz};
        auto& R=S.Game.Book;
        assert(R.Decode(Base) && R.Page==87 && R.PortWitness==Live && R.RoofSignal && R.Extra(86));
        S.Start();
        S.Page(Dog,false);
        S.Page(Crew,false);
        const auto Prior=R.Encode();
        const bool Alone=Dog==2 && Crew==2;
        const std::string_view Text=R.Recall();
        assert(Prior.size()==123 && R.Page==89 && !Text.empty());
        assert((Text.find("свист")!=std::string_view::npos)==(Dog==3));
        if (Crew==1) assert(Text.find("экипаж")!=std::string_view::npos);
        assert((Text.find("Дежурный")!=std::string_view::npos)==bool(Alone && Live));
        if (Alone && !Live)
        {
            assert(R.OptionsNow().Count()==2 && (Text.find("одного")!=std::string_view::npos));
            S.Tick({.Pick=3});
            assert(R.Encode()==Prior);
            ++Blocked;
        }
        else assert(R.OptionsNow().Count()==3);
        for (int Way=1;Way<=R.OptionsNow().Count();++Way)
        {
            auto T=S;
            T.Page(Way,false);
            auto& B=T.Game.Book;
            assert(B.Page==90 && B.Encode().size()==124);
            const std::string_view After=B.Recall();
            assert((After.find(Way==1 ? "Ошейник":Way==2 ? "ждёт":Alone ? "Дежурный":"вместе")!=std::string_view::npos));
            T.Page(1,false);
            assert((std::string_view(B.Recall()).find("Рома")!=std::string_view::npos));
            for (int I=0;I<2;++I) T.Tick({.Undo=true},true);
            assert(B.Encode()==Prior && std::string_view(B.Recall())==Text);
            for (int I=0;I<2;++I) T.Tick({.Undo=true},true);
            assert(B.Encode()==Base);
            ++Passed;
        }
    }
    assert(Passed==35 && Blocked==1);
    std::fprintf(stderr,"%d Hz: 35 landing choices restored, 1 unavailable, #87-91 OK\n",Hz);
}

int main()
{
    GarageAndTribute();
    std::array<int,7> Chapters{};
    for (const auto& C:Cards)
    {
        assert(C.Number==&C-Cards && C.Chapter>=0 && C.Chapter<7);
        assert(*C.Name && *C.Location && *C.Action && *C.Beat && (C.Role=='T'||C.Role=='U'||C.Role=='B'));
        ++Chapters[C.Chapter];
    }
    assert((Chapters==std::array<int,7>{1,22,11,26,25,7,2}));
    std::puts("hz,route,friendship,garage_usd,violent,deal,button,ending,reloads,wrong_role,third,qte_pass,qte_miss");
    for (int Hz:{30,60,120})
    {
        Landing(Hz);
        std::array<int,11> Hits{};
        for (int Score:{-4,-2,2,4}) for (const auto& Plan:Plans)
        for (bool Violent:{false,true}) for (bool Deal:{false,true})
        for (int Last=1;Last<=(Score<=-3 || Deal ? 3:2);++Last)
            ++Hits[Run(Hz,{Score,Plan,Violent,Deal,Last})];
        for (int Id=1;Id<=10;++Id) assert(Hits[Id]>0);
        std::fprintf(stderr,"%d Hz: 7 + 3 outcomes, all chapters OK\n",Hz);
    }
    return std::fflush(stdout)==0 ? 0:1;
}
