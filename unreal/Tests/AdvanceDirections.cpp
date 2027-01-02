// №52. Исполняем HUD и проекцию DrawMap, проверяем покадровое совпадение
// подсказок с действиями. Метрики шрифта и Canvas остаются для UE.
#define P35_ADVANCE_DIRECTIONS
#include "DawnDirections.cpp"
#include "AdvanceHud.inl"
#include "LetterReview.h"

namespace
{
namespace X=PosadkaAdvance;
using Phase=X::Phase;
static_assert(PosadkaChapters::Cards[52].Role=='T');

using Feed=X::Feed;
struct Case
{
    Feed Source;
    int Mom,Van,Song,Deal,Names,Need;
};
constexpr Case Plans[]={
    {Feed::None,1,1,1,1,2,0}, // В титрах остался Царёв.
    {Feed::None,2,1,1,1,1,0}, // Команда в титрах, но нет площадки.
    {Feed::Box,1,1,1,1,1,2},
    {Feed::Box,1,1,1,2,3,2}, // Примирение.
    {Feed::Van,2,3,1,1,1,1},
    {Feed::Hall,2,1,1,3,1,3},
    {Feed::Coin,2,1,2,1,1,2}
};

void Run(int Hz,const Case& Plan,int Item,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Fund;
    auto& C=M.Auto;
    constexpr auto Goal=X::Venue;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Bearings=0,Frames=0,Marked=0,Signals=0;
    const auto Pin=[&]()
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has("Гараж БПАН") && H.Lines.size()==std::size(X::Road::Route) && Near(H.Lines.back().A,P));
        for (size_t I=1;I<std::size(X::Road::Route);++I)
        {
            const auto Node=X::Road::Route[I-1];
            const auto A=FVector2D{(H.W0-314.)*.5+(19200.-100.*Node.Y)*Scale,
                                   (H.H0+8.)*.5+(12115.+100.*Node.X)*Scale};
            assert(Near(H.Lines[I-1].A,A) && Near(H.Lines[I-1].B,H.Lines[I].A));
        }
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Гараж БПАН"));
        H.Reset();H.AdvanceDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Lines.empty() && H.Boxes.empty());
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.AdvanceDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==52 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        ++Frames;
        if (!V.Active())
        {
            assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ШУМОВОЙ ПОРОГ"));
            return;
        }
        assert(V.Source==Plan.Source);
        assert(H.Lines.empty() && H.Boxes.size()==(V.Now==Phase::Tune ? 5:2) && H.Has(V.Line()));
        assert(H.Has("R    Сначала") && H.Has("К машине") && H.Has(*V.Who() ? V.Who():"БОКС"));
        assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
        assert(!H.Has("Стрелка") && !H.Has("Читка"));
        assert(H.Has("Сменить предмет")==(V.Now==Phase::Bench));
        assert(H.Has("Вернуться к решению")==(V.Now==Phase::Bench && V.Seen==3));
        assert(H.Has("3    Собрать аванс")==(V.Now==Phase::Choose && Plan.Source!=Feed::None));
        assert(H.Has("Продать саб")==(V.Now==Phase::Choose));
        assert(H.Has("1    Передумать")== (V.Now==Phase::Review));
        assert(H.Has("E    Подтвердить")==V.Ready());
        assert(H.Has("Усиление")== (V.Now==Phase::Tune));
        if (V.Now!=Phase::Tune) return;
        const auto& Band=H.Boxes[2];
        const auto& Zone=H.Boxes[3];
        const auto& Mark=H.Boxes.back();
        const int Db=-6+8*(V.Gain-Plan.Need);
        const auto Expected="Вход "+std::to_string(V.Gain)+"    ·    "+std::to_string(Db)+" дБ";
        assert(V.Peak()==Db && H.Has(Expected.c_str()) && H.Has("цель от −9 до −3 дБ"));
        assert(Mark.X>=Band.X && Mark.X+Mark.W<=Band.X+Band.W);
        assert(Zone.X==Band.X+13*7 && Zone.W==6*7 && Mark.X==Band.X+7*(Db+22));
        assert((Mark.X>=Zone.X && Mark.X+Mark.W<=Zone.X+Zone.W)==(V.Gain==Plan.Need));
        ++Marked;
        Signals+=V.Gain==Plan.Need;
    };
    OtherPage();
    B=LetterReview::Book(3);
    for (int K:{Plan.Mom,1,1,1,1,Plan.Van,Plan.Song,1,Plan.Deal,Plan.Names})
    {
        if (B.Page==45) B.CoinTake=Plan.Song==2;
        assert(B.Record(K,true));
    }
    assert(B.Page==52 && X::From(B)==Plan.Source && B.OptionsNow().Count()==2+(Plan.Source!=Feed::None));
    Pin();
    const auto Start=X::Road::Route[0];
    C.Location={Start.X*100.,Start.Y*100.,0.};
    C.Forward={.02075165,-.99978466,0.};
    M.RightHero=false;M.Story.Lead=PosadkaStory::Hero::Utyug;
    Draw("Передай руль Царёву");assert(!H.Has("К верстаку"));
    M.RightHero=true;M.Story.Lead=PosadkaStory::Hero::Tsarev;
    Draw("Стрелка по маршруту");
    assert(!H.Has("Развернись") && H.Lines.size()==3 && H.Lines[0].B.Y<Top+23.);
    Draw("Стрелка");assert(H.Has("Читка"));
    C.Speed.X=29.;Draw("Стрелка");assert(!H.Has("Tab") && !H.Has("Читка"));C.Speed.X=0.;
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    for (double Yaw:{0.,1.71,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Goal.X-2680.*std::cos(Yaw+Angle),100.*Goal.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Гараж БПАН");
        const auto Hint=X::Road::Guide(C.Location.X*.01,C.Location.Y*.01);
        assert(H.Has("Карта") && !H.Has("К верстаку") && H.Has(Hint.OnRoute ? "по маршруту":"26.8 м"));
        const double Bearing=Hint.OnRoute ?
            std::atan2(Hint.Ahead.Y-C.Location.Y*.01,Hint.Ahead.X-C.Location.X*.01)-Yaw:Angle;
        const FVector2D Dir{std::sin(Bearing),-std::cos(Bearing)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Bearings;
    }
    C.Location={100.*(Goal.X+X::Radius)+.01,100.*Goal.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bAdvanceMissing=true;Draw("недоступна");M.bAdvanceMissing=false;
    M.RightHero=false;M.Story.Lead=PosadkaStory::Hero::Utyug;
    Draw("Передай руль Царёву");assert(H.Lines.empty() && !H.Has("К верстаку"));
    M.RightHero=true;M.Story.Lead=PosadkaStory::Hero::Tsarev;
    Draw("E    К верстаку");assert(H.Has("Читка") && H.Has(Plan.Names==2 ? "титры":"аванс"));
    V.Begin(B,{});
    const auto Step=[&](int Key=0,bool Act=false,bool Swap=false)
    {
        V.Advance(1./Hz,Key,Act,Swap);
        M.AdvanceOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part,int Seconds)
    {
        for (int I=0;I<Seconds*Hz;++I)
        {
            assert(V.Now==Part);
            Draw(V.Line());Step();
        }
    };
    const auto Resume=[&](Phase Part,const char* Hint)
    {
        assert(M.AdvanceOrder.Valid(B));
        M.StopStarlet();Draw("E    Продолжить в гараже");assert(H.Has("Сбросить") && H.Has(Hint) && !H.Has("Читка"));
        C.Speed.X=29.;Draw("Сбросить выбор можно на стоянке");assert(!H.Has("Backspace"));C.Speed.X=0.;
        Pin();V.Begin(B,M.AdvanceOrder);
        assert(V.Now==Part);
    };
    Wait(Phase::Entry,6);Draw("Осмотри сабвуфер");
    if (Item==2) Step(0,false,true);
    assert(V.Item==Item);
    Step(0,true);Wait(Phase::Inspect,4);Draw("Посмотри второй");
    Resume(Phase::Bench,"Остался один предмет");
    assert(V.Item==3-Item && V.Seen==Item);
    Step(0,true);Wait(Phase::Inspect,4);
    Resume(Phase::Choose,"Оба предмета");Draw(V.Place());
    Step(0,true);Draw("Вернуться к решению");Step(1);Draw(V.Place());
    if (Plan.Source==Feed::None)
    {
        Step(3);Draw(Plan.Names==2 ? "одно имя":"Нет свободной площадки");
        assert(V.Now==Phase::Choose && !V.Pick && !B.Record(3,true));
    }
    if (Pick==3)
    {
        Step(3);Draw("Проба");
        Step(1);Draw("Проба");Step(0,false,true);Draw(V.Place());
        assert(!V.Pick && V.Gain==2);
        Step(3);
        for (int Gain=1;Gain<=3;++Gain)
        {
            Step(Gain);Draw("Проба");assert(V.Gain==Gain);
            if (Gain==Plan.Need) continue;
            Step(0,true);Wait(Phase::Trial,2);Draw(Gain<Plan.Need ? "тонет":"Хрипит");
            Draw("Выбрать вход");Step(Plan.Need);Draw("Следующая проба");
            assert(V.NextGain==Plan.Need && V.Gain==Gain && M.AdvanceOrder.Gain==Gain);
            for (int I=1;I<2*Hz;++I){assert(V.Now==Phase::Trial);Draw(V.Line());Step();}
            assert(!V.Tuned && V.Gain==Plan.Need && !V.NextGain);Draw("Проба");
        }
        Step(Plan.Need);Resume(Phase::Tune,"Проверь эфир");Draw("Проба");
        assert(V.Gain==Plan.Need && V.Peak()==-6);
        Step(0,true);Wait(Phase::Trial,2);Draw("Чисто");Wait(Phase::Trial,2);
        assert(V.Tuned);Resume(Phase::Live,"Проверь эфир");Wait(Phase::Live,6);
    }
    else
    {
        Step(Pick);Resume(Phase::Answer,"Оба предмета");Wait(Phase::Answer,6);
    }
    Wait(Phase::Review,4);Draw("E    Подтвердить");assert(V.Pick==Pick);
    Step(1);Draw(V.Place());assert(!V.Tuned && V.Gain==2 && !V.Pick);
    Step(1);Wait(Phase::Answer,6);Step(1);Draw("Вернёмся к выбору");
    assert(V.Now==Phase::Review && V.Reconsider && M.AdvanceOrder.Pick==1);
    for (int I=1;I<4*Hz;++I){assert(V.Now==Phase::Review);Step();}
    Draw(V.Place());assert(!V.Reconsider && !M.AdvanceOrder.Pick);
    assert(B.Record(Pick,true) && B.Page==53);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,int(Plan.Source),Plan.Names,Item,Pick,
        Width,Height,Pins,Bearings,Frames,Marked,Signals);
}
}

int main()
{
    std::puts("hz,feed,names51,first_item,pick,width,height,pins,bearings,frames,meter,in_range");
    for (int Hz:{30,60,120}) for (const auto& Plan:Plans) for (int Item:{1,2})
        for (int Pick=1;Pick<=2+(Plan.Source!=Feed::None);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Plan,Item,Pick,int(View.X),int(View.Y));
}
