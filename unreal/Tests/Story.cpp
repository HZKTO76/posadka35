// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror Tests/Story.cpp -o /tmp/Story && /tmp/Story
#include "../Source/Posadka35/PosadkaTwoKeys.h"
#include "../Source/Posadka35/PosadkaSideJob.h"
#include "../Source/Posadka35/PosadkaProjector.h"
#include <cstdio>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaStory;
using Record=std::array<uint8_t,8>;
std::set<Record> Reached;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("Story.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

void Checkpoint(const Campaign& C)
{
    const auto Data=C.Encode();
    Campaign Copy;
    CHECK(Copy.Decode(Data.data(),Data.size()));
    CHECK(Copy.Encode()==Data && !Copy.Framed() && Copy.Time==0.);
    CHECK(Copy.Mix==C.Mix && Copy.Keys==C.Keys && Copy.Compared==C.Compared);
    CHECK(Copy.Live==C.Live && Copy.Final==C.Final && !Copy.Legacy);
    if (C.Place==Stop::End) CHECK(Data[3]==2);
    CHECK(Copy.Mode==(C.Place==Stop::End ? Phase::Finished : Phase::Travel));
    Reached.insert(Data);
    const auto Partner=Copy.Partner();
    const auto AtStation=Copy.StationDriver;
    CHECK(!Copy.Swap(1.,true,true) && !Copy.Swap(0.,false,true) && !Copy.Swap(0.,true,false));
    CHECK(!Copy.Swap(std::numeric_limits<double>::quiet_NaN(),true,true));
    int Possessions=0;
    const auto Accept=[&](){++Possessions; return true;};
    CHECK(!Copy.Transfer(1.,true,true,Accept) && !Copy.Transfer(0.,false,true,Accept));
    CHECK(!Copy.Transfer(0.,true,false,Accept) && Possessions==0);
    CHECK(!Copy.Transfer(.5,true,true,[&](){++Possessions; return false;}));
    CHECK(Copy.Encode()==Data && Copy.Transfer(0.,true,true,Accept) && Possessions==2);
    CHECK(Copy.Lead==Partner && Copy.StationDriver==AtStation);
    Campaign Resume;
    const auto After=Copy.Encode();
    CHECK(Resume.Decode(After.data(),After.size()) && Resume.Lead==Partner && Resume.StationDriver==AtStation);
    Reached.insert(After);
    CHECK(Resume.Transfer(.5,true,true,Accept) && Resume.Encode()==Data && Possessions==3);
}

// Все развилки, включая эпилог и скрытый заезд, проходят через Advance.
// Сравниваем результат каждого тика с ожидаемым сигналом записи.
struct Run
{
    Campaign C;
    int Hz;
    double Dt;
    explicit Run(int Rate):Hz(Rate),Dt(float(1./Rate)) { Checkpoint(C); }

    void Tick(Input In={},bool Write=false)
    {
        CHECK(C.Advance(Dt,In)==Write);
        if (Write) Checkpoint(C);
    }
    void Scene(Stop At,bool Choice,bool Skip=false)
    {
        CHECK(C.Place==At && C.Mode==Phase::Scene && C.Framed() && !C.Swap(0.,true,true));
        CHECK(*Task(C));
        if (At!=Stop::Start && At!=Stop::End) CHECK(*PointId(At));
        const auto Plans=Dialogue(C,C.Compared);
        for (int I=0;I<3;++I)
        {
            CHECK(Cut(4.*I)==I && Cut(4.*I+3.99)==I);
            const auto& Plan=Plans[I];
            CHECK(Plan.Speaker && *Plan.Speaker && Plan.Words && *Plan.Words);
        }
        if (Choice) for (int I=1;I<=C.Choices();++I) CHECK(*Option(At,I));
        Campaign Abort=C;
        Abort.Interrupt();
        CHECK(Abort.Place==(At==Stop::Garage ? Stop::Square : At));
        CHECK(!Abort.Framed() && Abort.Time==0. && Abort.Negative==C.Negative);
        CHECK(Abort.Compared==(At!=Stop::Projector && C.Compared));
        CHECK(Abort.Mode==(At==Stop::End ? Phase::Finished : Phase::Travel));
        Checkpoint(Abort);
        const int Seconds=At==Stop::End ? 32:12;
        CHECK(C.Duration()==Seconds);
        if (!Skip) for (int I=1;I<Seconds*Hz;++I)
        {
            Tick();
            CHECK(C.Mode==Phase::Scene && C.Place==At);
        }
        Input In;
        In.Skip=Skip;
        Tick(In,!Choice && At!=Stop::End);
        if (At==Stop::End) CHECK(C.Mode==Phase::Finished && C.Time==Seconds);
        if (Choice)
        {
            CHECK(C.Mode==Phase::Choice && C.Framed() && C.Place==At);
            for (int Pick:{-1,0,C.Choices()+1})
            {
                In.Pick=Pick;
                Tick(In);
                CHECK(C.Mode==Phase::Choice && C.Place==At);
            }
            Abort=C;
            Abort.Interrupt();
            CHECK(Abort.Mode==Phase::Travel && Abort.Encode()==C.Encode());
        }
    }
    void Visit(Stop At,bool Choice,bool Skip=false)
    {
        CHECK(C.Mode==Phase::Travel && C.Place==At);
        Input In;
        In.Press=true;
        In.GarageMetres=1000.;
        In.SpeedKmh=1.;
        Tick(In);
        CHECK(C.Mode==Phase::Travel);
        In.SpeedKmh=0.;
        if (At!=Stop::Start)
        {
            In.Metres=C.Radius()+.01;
            Tick(In);
            CHECK(C.Mode==Phase::Travel);
        }
        In.Metres=C.Radius();
        if (!C.CanStart())
        {
            Tick(In);
            CHECK(C.Mode==Phase::Travel && C.Swap(0.,true,true) && C.CanStart());
        }
        Tick(In);
        Scene(At,Choice,Skip);
    }
    void Pick(int N)
    {
        Input In;
        In.Pick=N;
        Tick(In,true);
    }
    void Station(bool Hit)
    {
        CHECK(C.Place==Stop::Station && C.Mode==Phase::Travel);
        Input In;
        In.Plate=NumberView::Front;
        In.Metres=55.;
        for (double Speed:{0.,5.9,30.1})
        {
            In.SpeedKmh=Speed;
            Tick(In);
            CHECK(C.Mode==Phase::Travel);
        }
        In.SpeedKmh=18.;
        In.Metres=55.01;
        Tick(In);
        CHECK(C.Mode==Phase::Travel);
        In.Metres=55.;
        Tick(In);
        CHECK(C.Mode==Phase::Brake && !C.Swap(0.,true,true));
        const auto Before=C.Encode();
        for (int I=0;I<Hz;++I)
        {
            In.Handbrake=C.Brake.Open();
            Tick(In);
        }
        CHECK(C.Brake.Progress()>0. && C.Brake.Progress()<1. && C.Encode()==Before);
        Campaign Load;
        CHECK(Load.Decode(Before.data(),Before.size()));
        CHECK(Load.Place==Stop::Station && Load.Mode==Phase::Travel && Load.Brake.Time==0.);
        // Удержание без фактической остановки и вылет из зоны дают обход через покраску.
        for (double Distance:{55.,65.01,-1.,std::numeric_limits<double>::quiet_NaN()})
        {
            Run Miss=*this;
            Input Test=In;
            Test.Metres=Distance;
            if (Distance!=55.) Test.SpeedKmh=0.;
            int Writes=0;
            for (int I=0;I<4*Hz;++I) Writes+=Miss.C.Advance(Dt,Test);
            CHECK(Writes==1 && Miss.C.Place==Stop::Paint && !Miss.C.Caught);
        }
        C.Interrupt();
        CHECK(C.Mode==Phase::Travel && C.Brake.Time==0. && C.Encode()==Before);
        In.Handbrake=false;
        Tick(In);
        for (int Frame=0;Frame<3*Hz && C.Mode==Phase::Brake;++Frame)
        {
            In.Handbrake=!Hit || Frame>=Hz*3/5;
            if (Hit && Frame>=Hz*6/5) In.SpeedKmh=0.;
            const bool Finish=Hit ? Frame==Hz*6/5 : Frame+1==Hz*13/5;
            Tick(In,Finish);
        }
        CHECK(C.Mode==Phase::Travel && C.Caught==Hit);
        if (!Hit) Visit(Stop::Paint,false,true);
        CHECK(C.Place==Stop::Square);
    }
    // Успешный проход проектора передаёт управление Утюгу. До перехода
    // в магазин прерывание этой сцены отменяет результат сравнения.
    void CompareFilm()
    {
        CHECK(C.Place==Stop::Projector && C.CanStart() && C.Mode==Phase::Travel);
        Projector Reel;
        Reel.Start();
        auto Step=[&](int Direction,bool Press=false,bool Hold=false,bool Pass=false)
        {
            return Reel.Tick(Dt,Direction,Direction>0,Press,Hold,Pass,false,false,[&]
            {
                return C.Transfer(0.,true,true,[]{return true;});
            });
        };
        CHECK(!Step(1) && !Step(1) && !Step(0,true) && !Step(0,false,false,true));
        CHECK(C.Lead==Hero::Utyug);
        Checkpoint(C);
        CHECK(!Step(1) && !Step(1) && !Step(0,true));
        for (int I=0;I<Hz;++I) CHECK(!Step(-1));
        for (int I=0;I<Hz/2;++I) CHECK(!Step(0,I==0,true));
        CHECK(Step(0,true) && Reel.Solved);
        C.Compared=Reel.Solved;
        C.Mode=Phase::Scene;
        Scene(Stop::Projector,false);
        CHECK(C.Place==Stop::Shop && C.Compared);
    }
    // Момент записи поручения проверяем теми же тиками, что поездку.
    void Errand(Job Decision)
    {
        if (Decision==Job::Missed) return;
        if (!SideJob::RightHero(C)) CHECK(C.Swap(0.,true,true));
        SideJob TaskAtStop;
        CHECK(TaskAtStop.Start(C,0.,0.));
        const bool Mix=TaskAtStop.IsMix();
        const auto Before=C.Encode();
        CHECK(!TaskAtStop.Tick(C,Dt,Decision==Job::Kept ? 1:2,false,false,false));
        const int Wait=!Mix && Decision==Job::Kept ? 5*Hz/2:0;
        const int Hold=Mix ? 3*Hz/2:Hz;
        for (int I=0;I<Wait+Hold;++I)
        {
            CHECK(TaskAtStop.Waiting()==(I<Wait) && C.Encode()==Before);
            CHECK(TaskAtStop.Tick(C,Dt,0,I==Wait,I>=Wait,false)==(I+1==Wait+Hold));
        }
        CHECK(!TaskAtStop.Open() && (Mix ? C.Mix:C.Keys)==Decision);
        Checkpoint(C);
    }
    void Play(bool Film,bool Together,bool Hit,bool Detour,int End,Hero Who,
              Job Mix=Job::Missed,Job Keys=Job::Missed,bool Compared=false)
    {
        Input Begin;
        Begin.Press=true;
        for (double Bad:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
            CHECK(!C.Advance(Bad,Begin) && C.Mode==Phase::Travel);
        Visit(Stop::Start,true);
        Pick(Film ? 1 : 2);
        if (Compared) CompareFilm();
        else Visit(Film ? Stop::Projector : Stop::Parts,false);
        Errand(Mix);
        Visit(Stop::Shop,true,true);
        Pick(Together ? 1 : 2);
        Errand(Keys);
        if (C.Lead!=Who) CHECK(C.Swap(0.,true,true));
        Station(Hit);
        CHECK(C.StationDriver==Who);
        CHECK(C.Swap(0.,true,true) && C.StationDriver==Who);
        CHECK(C.Film==Film && C.Together==Together && C.Caught==Hit);
        CHECK(C.Clue()==(Film && Together && Hit) && C.Choices()==2);
        Input In;
        In.Press=true;
        In.Metres=1000.;
        In.GarageMetres=35.01;
        Tick(In);
        CHECK(C.Mode==Phase::Travel);
        In.GarageMetres=35.;
        if (Detour)
        {
            CHECK(C.Clue());
            Tick(In);
            Scene(Stop::Garage,false);
            CHECK(C.Negative && !C.Clue() && C.Choices()==2);
        }
        if (!C.Clue())
        {
            Tick(In);
            CHECK(C.Place==Stop::Square && C.Mode==Phase::Travel);
        }
        Visit(Stop::Square,true);
        CHECK(C.Mix==Mix && C.Keys==Keys && C.Compared==Compared);
        const Ending Expected=C.Resolve(End);
        if (Mix==Job::Missed && Keys==Job::Missed) CHECK(Expected==Ending::Premiere);
        CHECK((Expected==Ending::SecondTake)==(Detour && Compared && End==1 && Mix==Job::Kept && Keys==Job::Kept));
        Pick(End);
        CHECK(C.Final==Expected && C.Negative==Detour && !C.Legacy && C.Live==(End==2));
        Scene(Stop::End,false);
        CHECK(C.Mode==Phase::Finished);
        const auto Finish=C.Encode();
        Tick(In);
        Scene(Stop::End,false,true);
        CHECK(C.Mode==Phase::Finished && C.Encode()==Finish);
    }
};

void Records(int Hz)
{
    // Сверяем все сочетания с пересчитанной контрольной суммой с реально
    // достигнутыми точками, включая невозможные состояния скрытого финала.
    Campaign Copy;
    const auto Seed=*Reached.rbegin();
    CHECK(Copy.Decode(Seed.data(),Seed.size()));
    CHECK(!Copy.Decode(nullptr,8) && !Copy.Decode(Seed.data(),7) && !Copy.Decode(Seed.data(),9));
    CHECK(Copy.Encode()==Seed);
    for (const auto& Good:Reached)
        for (int Bit=0;Bit<64;++Bit)
        {
            auto Bad=Good;
            Bad[Bit/8]^=uint8_t(1u<<(Bit%8));
            CHECK(!Copy.Decode(Bad.data(),Bad.size()) && Copy.Encode()==Seed);
        }
    // Версия 1 разрешала три обычных исхода и отдельную четвёртую
    // кнопку при наличии негатива. Воспроизводим именно старое меню
    // для всех ранее достигнутых состояний площади, независимо от Resolve.
    std::set<Record> Legacy;
    for (const auto& Data:Reached)
    {
        if (Data[3]!=1) continue;
        Legacy.insert(Data);
        if (Data[4]!=int(Stop::Square)) continue;
        const int Flags=Data[5];
        for (int End=1;End<=((Flags&8) ? 4:3);++End)
            Legacy.insert({'P','3','5',1,uint8_t(Stop::End),uint8_t(Flags),uint8_t(End),
                           uint8_t(73+11*int(Stop::End)+17*Flags+31*End)});
    }
    CHECK(Legacy.size()==182);
    int Legal=0,Rejected=0;
    for (int Place=0;Place<=9;++Place) for (int Flags=0;Flags<64;++Flags) for (int End=0;End<=5;++End)
    {
        const Record Data={'P','3','5',1,uint8_t(Place),uint8_t(Flags),uint8_t(End),
                           uint8_t(73+11*Place+17*Flags+31*End)};
        const auto Old=Copy.Encode();
        const bool Ok=Copy.Decode(Data.data(),Data.size());
        CHECK(Ok==Legacy.contains(Data));
        if (!Ok) { CHECK(Copy.Encode()==Old); ++Rejected; continue; }
        ++Legal;
        CHECK(Copy.Place==Stop(Place) && Copy.Final==Ending(End));
        CHECK(Copy.Film==bool(Flags&1) && Copy.Together==bool(Flags&2) && Copy.Caught==bool(Flags&4));
        CHECK(Copy.Negative==bool(Flags&8) && int(Copy.Lead)==bool(Flags&16) && int(Copy.StationDriver)==bool(Flags&32));
        CHECK(Copy.Mode==(End ? Phase::Finished:Phase::Travel));
        CHECK(Copy.Legacy==bool(End) && !Copy.Tragedy() && !Copy.Live && !Copy.Compared);
        CHECK(Copy.Mix==Job::Missed && Copy.Keys==Job::Missed);
        const auto Next=Copy.Encode();
        CHECK(Next==Data);
        Campaign Resume;
        CHECK(Resume.Decode(Next.data(),Next.size()) && Resume.Encode()==Next && Resume.Final==Copy.Final);
        CHECK(Resume.Legacy==Copy.Legacy);
        if (End)
        {
            const double Dt=float(1./Hz);
            CHECK(Resume.Duration()==12 && !Resume.Advance(Dt,Input{.Press=true}));
            for (int I=0;I<12*Hz;++I)
                CHECK(Resume.Mode==Phase::Scene && !Resume.Advance(Dt,{}));
            CHECK(Resume.Mode==Phase::Finished && Resume.Time==12. && Resume.Encode()==Data);
        }
        for (int Bit=0;Bit<64;++Bit)
        {
            auto Bad=Data;
            Bad[Bit/8]^=uint8_t(1u<<(Bit%8));
            CHECK(!Resume.Decode(Bad.data(),Bad.size()) && Resume.Encode()==Next);
        }
    }
    std::printf("checkpoints=%zu legacy=%d rejected_v1=%d rejected_v1_bits=%zu rejected_current_bits=%zu\n",
                Reached.size(),Legal,Rejected,Legacy.size()*64,Reached.size()*64);
}
}

int main(int Count,char** Args)
try
{
    if (Count==2 && std::string(Args[1])=="--points")
    {
        for (int I=int(Stop::Projector);I<int(Stop::End);++I)
        {
            const auto Place=Stop(I);
            std::printf("%s,%.3f\n",PointId(Place),Campaign::Radius(Place));
        }
        return 0;
    }
    if (Count!=1) return 2;
    for (int Hz:{30,60,120})
    {
        Reached.clear();
        std::array<int,5> Counts{};
        int Routes=0;
        for (int Mask=0;Mask<=8;++Mask)
        {
            const bool Detour=Mask==8;
            for (int Pick:{1,2}) for (auto Who:{Hero::Tsarev,Hero::Utyug})
            {
                Run Trial(Hz);
                Trial.Play(Detour || (Mask&1),Detour || (Mask&2),Detour || (Mask&4),Detour,Pick,Who);
                ++Counts.at(int(Trial.C.Final));
                ++Routes;
            }
        }
        CHECK(Counts[int(Ending::Premiere)]==36);
        for (auto Mix:{Job::Kept,Job::Broken}) for (auto Keys:{Job::Kept,Job::Broken})
        for (bool Compared:{false,true}) for (int Pick:{1,2}) for (auto Who:{Hero::Tsarev,Hero::Utyug})
        {
            Run Trial(Hz);
            Trial.Play(true,true,true,true,Pick,Who,Mix,Keys,Compared);
            ++Counts.at(int(Trial.C.Final));
            ++Routes;
        }
        // Без свидетеля и снимка оба невыполненных поручения меняют
        // исход в зависимости от первой улики. Проверяем сам повтор сцены.
        for (bool Film:{false,true}) for (int Pick:{1,2}) for (auto Who:{Hero::Tsarev,Hero::Utyug})
        {
            Run Trial(Hz);
            Trial.Play(Film,false,false,false,Pick,Who,Job::Broken,Job::Broken);
            CHECK(Trial.C.Tragedy());
            ++Counts.at(int(Trial.C.Final));
            ++Routes;
        }
        CHECK(Routes==76 && (Counts==std::array<int,5>{0,66,4,4,2}));
        std::printf("%d Hz routes=%d premiere=%d tsarev_alone=%d utyug_alone=%d secret=%d ",
                    Hz,Routes,Counts[1],Counts[2],Counts[3],Counts[4]);
        Records(Hz);
    }
    return 0;
}
catch (const std::exception& Error)
{
    std::fprintf(stderr,"%s\n",Error.what());
    return 1;
}
