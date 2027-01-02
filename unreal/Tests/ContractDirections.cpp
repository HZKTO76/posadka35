// №49. Исполняем HUD и проекцию DrawMap, проверяем покадровое совпадение
// подсказок с действиями. Метрики шрифта и Canvas остаются для UE.
#define P35_CONTRACT_DIRECTIONS
#include "DawnDirections.cpp"
#include "ContractHud.inl"
#include "ContractReview.h"

namespace
{
namespace X=PosadkaContract;
using Phase=X::Phase;

void Run(int Hz,int Plan,int Pick,int Route,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Contract;
    auto& C=M.Auto;
    constexpr auto Goal=X::Venue;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Bearings=0,Frames=0,Lit=0;
    const auto Pin=[&]()
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has("Бокс Антона") && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Бокс Антона"));
        H.Reset();H.ContractDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Lines.empty() && H.Boxes.empty());
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.ContractDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==49 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        ++Frames;
        if (!V.Active())
        {
            assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("БЕЗ КОПИИ"));
            return;
        }
        assert(V.Public==B.BothNamed);
        assert(H.Lines.empty() && H.Has("R    Сначала") && H.Has("К машине") && H.Has(V.Line()));
        assert(H.Has(*V.Who() ? V.Who():"БОКС"));
        assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
        assert(!H.Has("Стрелка") && !H.Has("Читка"));
        const bool Desk=V.Now==Phase::Desk,Choose=V.Now==Phase::Choose,Stamp=V.Now==Phase::Stamp;
        assert(H.Has("1    Договор")==Desk && H.Has("2    Футляр")==Desk);
        assert(H.Has("3    Запись")== (Desk && V.Public));
        assert(H.Has("E    Под печать")== (Desk && V.Papers() && !V.Stamped));
        assert(H.Has("E    К подписям")== (Desk && V.Stamped));
        assert(H.Has("E    Подложить лист")==V.Window());
        assert(H.Has("Лист на месте")== (Stamp && V.Marked));
        assert(H.Has("Слишком рано")== (Stamp && V.Early));
        const bool Free=Stamp && !V.Marked && !V.Early;
        assert(H.Has("Жди    ·    E")== (Free && V.T+1.e-6<1.65));
        assert(H.Has("Печать опустилась")== (Free && V.T+1.e-6>=2.20));
        assert(H.Has("E    Повторить")==(V.Now==Phase::Miss) && H.Has("1    Без печати")==(V.Now==Phase::Miss));
        assert(H.Has("2    К столу")==(V.Now==Phase::Miss));
        assert(H.Has("1    Позвать Царёва")==Choose && H.Has("2    Подписать за двоих")==Choose);
        assert(H.Has("E    К столу")==Choose);
        assert(H.Has("3    Две строки")== (Choose && V.Heard()));
        assert(H.Has("Сначала послушай")== (Choose && V.Public && !V.Heard()));
        assert(H.Has("1    Передумать")== (V.Now==Phase::Review));
        assert(H.Has("Дальше")==(V.Inspecting()));
        assert(H.Has("Отменить")==(V.Inspecting() && V.NextItem!=Phase::Idle));
        assert(H.Has("E    К делу")==V.Ready());
        assert(H.Boxes.size()==(Stamp ? 5u:2u));
        if (!Stamp) return;
        const auto& Bar=H.Boxes[2];
        const auto& Zone=H.Boxes[3];
        const auto& Tick=H.Boxes[4];
        const double Pos=Tick.X+.5*Tick.W;
        assert(std::abs((Pos-Bar.X)*4./Bar.W-(V.Marked ? V.Pull:V.T))<.001);
        assert(std::abs((Zone.X-Bar.X)*4./Bar.W-1.65)<.001);
        assert(std::abs(Zone.W*4./Bar.W-.55)<.001);
        const bool InZone=Pos+.001>=Zone.X && Pos+.001<Zone.X+Zone.W;
        assert(V.Window()==(InZone && !V.Early && !V.Marked));
        if (V.Marked) assert(InZone);
        Lit+=H.Has("E    Подложить лист");
    };
    OtherPage();
    B=ContractReview::Book(Plan);
    assert(B.Page==49 && B.OptionsNow().Count()==2+int(B.BothNamed));Pin();
    C.Location={100.*Goal.X+3120.,100.*Goal.Y,0.};
    M.RightHero=false;M.Story.Lead=PosadkaStory::Hero::Tsarev;
    Draw("Tab    Передай руль Утюгу");assert(!H.Has("Читка"));
    C.Speed.X=29.;Draw("Стрелка");assert(!H.Has("Tab") && !H.Has("Читка"));C.Speed.X=0.;
    M.RightHero=true;M.Story.Lead=PosadkaStory::Hero::Utyug;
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
        Draw("Бокс Антона");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("За стол"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Bearings;
    }
    C.Location={100.*(Goal.X+X::Radius)+.01,100.*Goal.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bContractMissing=true;Draw("недоступна");M.bContractMissing=false;
    Draw("E    За стол");assert(H.Has("Читка") && H.Has(B.BothNamed ? "запись с эстрады":"одной подписи"));
    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.ContractOrder=V.Progress();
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
        assert(M.ContractOrder.Valid(B));
        M.StopStarlet();Draw("E    Продолжить встречу");assert(H.Has("Сбросить") && H.Has(Hint) && !H.Has("Читка"));
        Pin();M.bContractMissing=true;Draw("Сбрось выбор");M.bContractMissing=false;
        V.Begin(B,M.ContractOrder);assert(V.Now==Part);Draw(V.Line());
    };
    V.Begin(B,{});
    Wait(Phase::Entry,6);Draw("1    Договор");
    if (!B.BothNamed) {Step(3);Draw("1    Договор");}
    for (int Key:{Route%2 ? 2:1,Route%2 ? 1:2})
    {
        Step(0,true);assert(V.Now==Phase::Desk);
        Step(Key);Wait(Key==1 ? Phase::Read:Phase::Case,4);
        Resume(Phase::Desk,"На столе остались бумаги");
    }
    const int First=(165*Hz+99)/100,Last=220*Hz/100-1;
    const auto Stamp=[&](int Tap)
    {
        const int WasLit=Lit;
        for (int I=0;I<Hz*4;++I)
        {
            assert(V.Now==Phase::Stamp);
            Draw(V.Line());Step(0,I==Tap);
        }
        assert(Lit-WasLit==std::max(0,std::min(Tap,Last)-First+1));
    };
    Draw("E    Под печать");Step(0,true);
    if (Route)
    {
        // Раннее нажатие, первый уже закрытый кадр или пропуск без ввода.
        Stamp(Route==1 ? First-1:Route==2 ? Last+1:4*Hz);
        Wait(Phase::Miss,2);Draw("E    Повторить");
        if (Route==2) {Step(2);Draw("E    Под печать");}
        if (Route==3) Step(1);
        else Step(0,true);
    }
    if (Route!=3)
    {
        Stamp(Route==0 ? First:Route==1 ? Last:Hz*2);
        Wait(Phase::Seal,4);Resume(Phase::Desk,"Оттиск на листе");
        Draw("E    К подписям");Step(0,true);
    }
    Draw("1    Позвать Царёва");Step(3);assert(V.Now==Phase::Choose);
    if (B.BothNamed && (Pick==3 || Route==1))
    {
        Step(0,true);Draw("3    Запись");Step(3);Wait(Phase::Tape,4);
        Draw("1    Договор");Step(0,true);
        if (!V.Stamped) {Stamp(4*Hz);Wait(Phase::Miss,2);Step(1);}
        Draw("3    Две строки");
    }
    for (int Attempt=0;Attempt<2;++Attempt)
    {
        Step(Attempt ? Pick:Pick==1 ? 2:1);assert(V.Now==Phase::Answer);
        Resume(Phase::Answer,"Проверь решение");
        Wait(Phase::Answer,10);Wait(Phase::Review,2);Draw("E    К делу");
        if (!Attempt)
        {
            Step(1);Draw("1    Договор");Step(0,true);
            if (!V.Stamped) {Stamp(4*Hz);Wait(Phase::Miss,2);Step(1);}
            Draw("2    Подписать за двоих");
        }
    }
    assert(V.Ready() && V.Pick==Pick && V.Stamped==(Route!=3));
    assert(B.Record(V.Pick,true) && B.Page==50);B.Waiver=V.Stamped;OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Pick,Route,
        Width,Height,Pins,Bearings,Frames,Lit,int(V.Stamped));
}
}

int main()
{
    std::puts("hz,plan47,pick,route,width,height,pins,bearings,frames,lit,stamped");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3})
        for (int Pick=1;Pick<=(Plan==2 ? 2:3);++Pick) for (int Route:{0,1,2,3})
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Plan,Pick,Route,int(View.X),int(View.Y));
}
