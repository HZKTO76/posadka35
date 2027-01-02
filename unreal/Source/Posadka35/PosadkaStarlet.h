// №23 и 24. Мотель над прачечной. Один такт для поз, света, камеры и ввода.
// Без таймера на чтение и осмотр. Оба предмета остаются при любом ответе.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaCheckoutRun.h"
#include "PosadkaHomeRun.h"
#include "PosadkaSpotRun.h"
#include "PosadkaDuetRun.h"
#include "PosadkaSpareRun.h"
#include "PosadkaOpenAirRun.h"
#include "PosadkaBusStopRun.h"
#include "PosadkaCourtesyRun.h"
#include "PosadkaBraceRun.h"
#include "PosadkaEightRun.h"
#include "PosadkaAdvanceRun.h"
#include "PosadkaFundRun.h"
#include "PosadkaTourRun.h"
#include "PosadkaSoloRun.h"
#include "PosadkaHeirRun.h"
#include "PosadkaScoreRun.h"
#include "PosadkaMeetRun.h"
#include "PosadkaLeftRun.h"
#include "PosadkaAirliftRun.h"
#include "PosadkaApronRun.h"
#include "PosadkaBackwaterRun.h"
#include "PosadkaPierRun.h"
#include "PosadkaRoofRun.h"
#include "PosadkaRotorRun.h"
#include "PosadkaTermsRun.h"
#include "PosadkaSummitRun.h"
#include "PosadkaDeskRun.h"
#include "PosadkaPardonRun.h"
#include "PosadkaLandingRun.h"
#include "PosadkaRoccoRun.h"
#include "PosadkaGraceRun.h"
#include "PosadkaPriceRun.h"
#include "PosadkaWharfRun.h"
#include "PosadkaGiftRun.h"
#include "PosadkaReelRun.h"
#include "PosadkaHaltRun.h"
#include "PosadkaSpoolRun.h"
#include "PosadkaLotRun.h"
#include "PosadkaSilenceRun.h"
#include "PosadkaCargoRun.h"
#include "PosadkaRelayRun.h"
#include "PosadkaMidnightRun.h"
#include "PosadkaCinemaRun.h"
#include "PosadkaSuiteRun.h"
#include "PosadkaStudioRun.h"
#include "PosadkaWindowRun.h"
#include "PosadkaContractRun.h"
#include "PosadkaLatchRun.h"
#include "PosadkaWallRun.h"
#include "PosadkaLetterRun.h"
#include "PosadkaProofRun.h"
#include "PosadkaAppraisalRun.h"
#include "PosadkaMarketRun.h"
#include "PosadkaWarmRun.h"
#include "PosadkaDawn.h"
#include "PosadkaSteps.h"
#include "PosadkaDelights.h"

namespace PosadkaStarlet
{
enum class Step { Closed, Desk, Wrap, Wire, Key, Bed, Guard, Bag, Unzip, Search, Study, Decide, Word, Review, Compare };
inline bool Page(int N){return N==23 || N==24;}
inline double Ease(double V)
{
    V=std::clamp(V,0.,1.);
    return V*V*(3.-2.*V);
}
struct Command
{
    int Pick=0;
    bool Act=false,Held=false;
    int Shift=0;
};
struct Night
{
    PosadkaBusStop::Take BusStop;
    PosadkaCourtesy::Take Courtesy;
    PosadkaBrace::Take Brace;
    PosadkaEight::Take Eight;
    PosadkaAdvance::Take Fund;
    PosadkaFund::Take Pool;
    PosadkaTour::Take Tour;
    PosadkaSolo::Take Solo;
    PosadkaHeir::Take Heir;
    PosadkaScore::Take Score;
    PosadkaMeet::Take Meet;
    PosadkaLeft::Take Left;
    PosadkaAirlift::Take Airlift;
    PosadkaBackwater::Take Backwater;
    PosadkaPier::Take Pier;
    PosadkaRoof::Take Roof;
    PosadkaRotor::Take Rotor;
    PosadkaClash::Take Clash;
    PosadkaTerms::Take Terms;
    PosadkaSummit::Take Summit;
    PosadkaDesk::Take Desk;
    PosadkaPardon::Take Pardon;
    PosadkaLanding::Take Landing;
    PosadkaRocco::Take Rocco;
    PosadkaGrace::Take Grace;
    PosadkaPrice::Take Price;
    PosadkaWharf::Take Wharf;
    PosadkaGift::Take Gift;
    PosadkaReel::Take Reel;
    PosadkaHalt::Take Halt;
    PosadkaSpool::Take Spool;
    PosadkaLot::Take Lot;
    PosadkaSilence::Take Silence;
    PosadkaApron::Take Apron;
    PosadkaCargo::Take Cargo;
    PosadkaRelay::Take Relay;
    PosadkaMidnight::Take Midnight;
    PosadkaCinema::Take Cinema;
    PosadkaSuite::Take Suite;
    PosadkaStudio::Take Studio;
    PosadkaWindow::Take Window;
    PosadkaContract::Take Contract;
    PosadkaOpenAir::Take Concert;
    PosadkaSpare::Take Change;
    PosadkaLatch::Take Knock;
    PosadkaWall::Take Dub;
    PosadkaMothersYard::Take Visit;
    PosadkaDuet::Take Showcase;
    PosadkaProof::Take Proof;
    PosadkaAppraisal::Take Appraisal;
    PosadkaMarket::Take Market;
    PosadkaWarm::Take Warm;
    PosadkaSpot::Take Spot;
    PosadkaHome::Scene Home;
    PosadkaCheckout::Take Escape;
    PosadkaDawn::Take Trip;
    PosadkaSteps::Take Steps;
    PosadkaDelights::Take Show;
    Step Now=Step::Closed;
    int Number=0,Choice=0,Item=0,Seen=0,First=0,Reply=0;
    int Compared=0;
    bool SameMark() const {return Compared==3;}
    bool Hurt=false,Duet=false,Loud=false,Voice=false,Helped=false,Carry=false;
    double T=0.,Held=0.,Clock=0.,Spare=0.;
    bool Active() const {return Now!=Step::Closed;}
    bool Lobby() const {return Number==60 ? !Suite.InRoom():Now>=Step::Desk && Now<=Step::Key;}
    bool Dialogue() const {return Now==Step::Bed || Now==Step::Guard || Now==Step::Word;}
    float PanelHeight(bool Warning) const {return (Dialogue() ? 101.f:177.f)+(Warning ? 28.f:0.f);}
    float PanelTop(float Height,bool Warning) const {return Height-PanelHeight(Warning)-22.f;}
    bool InWindow() const {return Now==Step::Wire && T>=.55-1.e-7 && T<2.05-1.e-7;}
    bool Ready() const {return Now==Step::Review && Choice>0;}
    void Cut(Step Next){Now=Next;T=0.;}
    void Begin(const PosadkaChapters::Reading& Book)
    {
        *this={};
        if (!Page(Book.Page)) return;
        Number=Book.Page;
        Hurt=!Book.First(21);
        Duet=Book.Extra(22);
        Loud=Book.WestPass && !Book.QuietRun();
        Voice=Number==24 && Book.OptionsNow().Count()==3;
        Carry=Book.BagSecured();
        Helped=Book.Choice[23]==2;
        Reply=Book.Choice[22];
        Cut(Number==23 ? Step::Desk:Step::Bag);
    }
    // Уже зажатый до сигнала E не считается новой попыткой.
    void Input(Command C)
    {
        if (Now==Step::Desk && (C.Pick==1 || C.Pick==2))
        {
            Choice=C.Pick;
            Cut(Hurt ? Step::Wrap:C.Pick==1 ? Step::Key:Step::Wire);
        }
        else if (InWindow() && C.Act) Held=1.e-6;
        else if (Now==Step::Key && C.Act && T>=.85-1.e-7) Cut(Step::Bed);
        else if (Now==Step::Bag && C.Act) Cut(Step::Unzip);
        else if (Now==Step::Search && (C.Pick==1 || C.Pick==2))
        {
            Item=C.Pick;
            if (!First) First=Item;
            Cut(Step::Study);
        }
        else if (Now==Step::Study && T>=1.12-1.e-7 && C.Act)
        {
            Seen|=Item;
            Cut(Seen==3 ? Step::Decide:Step::Search);
        }
        else if (Now==Step::Decide && Seen==3 && C.Act)
        {
            Item=First;
            Cut(Step::Compare);
        }
        else if (Now==Step::Compare)
        {
            const int Next=C.Shift<0 ? 1:2;
            if (C.Act) Cut(Step::Decide);
            else if (C.Shift && Item!=Next)
            {
                Item=Next;
                Cut(Step::Compare);
            }
        }
        else if (Now==Step::Decide && C.Pick>=1 && C.Pick<=(Voice ? 3:2))
        {
            Choice=C.Pick;
            Cut(Step::Word);
        }
    }
    void Advance(double Dt,Command C)
    {
        if (!Active() || Ready() || !(Dt>0.) || !std::isfinite(Dt)) return;
        Input(C);
        Spare+=std::min(.1,Dt);
        constexpr double Tick=1./120.;
        while (!Ready() && Spare>=Tick-1.e-9)
        {
            Spare-=Tick;
            if (InWindow() && Held>0.)
            {
                if (C.Held || C.Act) Held+=Tick;
                else Held=0.;
            }
            Clock+=Tick;
            T+=Tick;
            switch (Now)
            {
            case Step::Wrap:
                if (T>=1.6-1.e-7) Cut(Choice==1 ? Step::Key:Step::Wire);
                break;
            case Step::Wire:
                if (Held>=.65 || T>=2.05-1.e-7)
                {
                    Helped=Held>=.65;
                    Choice=Helped ? 2:1;
                    Cut(Step::Key);
                }
                break;
            case Step::Bed:
                if (T>=2.45-1.e-7) Cut(Step::Guard);
                break;
            case Step::Guard:
                if (T>=2.6-1.e-7) Cut(Step::Review);
                break;
            case Step::Unzip:
                if (T>=1.15-1.e-7) Cut(Step::Search);
                break;
            case Step::Compare:
                // Мгновенный пролист не считается осмотром. Вернуться можно всегда.
                if (T>=.4-1.e-7) Compared|=Item;
                break;
            case Step::Word:
                if (T>=4.4-1.e-7) Cut(Step::Review);
                break;
            default: break;
            }
        }
    }
};
inline const char* Line(const Night& N)
{
    switch (N.Now)
    {
    case Step::Bed: return N.Duet ? "Второй ключ… Ты его не отдал?" :
        N.Reply==2 ? "Не уходи. Я больше не командую.":"Дверь… Ты у двери?";
    case Step::Guard: return N.Duet ? "Тут он. Спи, я первый дежурю.":"Я тут. Сменишь меня утром.";
    case Step::Word:
        if (N.T<2.15)
        {
            if (N.Choice==3) return "Брат, не вставай. Я всё оставил рядом.";
            if (N.Choice==2) return "Доспи. Я сам узнаю, чья она.";
            if (N.SameMark()) return "И тут скол на пятёрке.";
            return "Слышишь? Под птицей наш номер.";
        }
        if (N.Choice!=1) return "";
        if (N.SameMark()) return "Наш штамп… Бате ни слова.";
        return N.First==2 ? "Диск не отдавай. Даже Бате.":"Тридцать пять… У меня такой на ключах.";
    default:return "";
    }
}
inline bool SpeakingUtug(const Night& N)
{
    return N.Now==Step::Guard || (N.Now==Step::Word && N.T<2.15);
}
}
