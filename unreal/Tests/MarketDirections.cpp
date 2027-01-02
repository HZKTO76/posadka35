// №38. Настоящие команды HUD и проекция карты, без Canvas и шрифтов UE.
#define P35_MARKET_DIRECTIONS
#include "DawnDirections.cpp"
#include "MarketHud.inl"

namespace
{
namespace X=PosadkaMarket;
using Phase=X::Phase;
void Run(int Hz,bool Partner,int Clue,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Market;
    auto& C=M.Auto;
    B={};
    while (B.Page<37)
        assert(B.Record(1,true));
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Views=0,Frames=0,Signals=0,Help=0;
    const auto Pin=[&](X::Road::Point Goal,const char* Name)
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has(Name) && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.MarketDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==38 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ПО ЧЕКУ"));
        ++Frames;
        assert(Frames<60*Hz);
    };
    constexpr auto Station=PosadkaWarm::Road::Bay;
    Pin(Station,"Киоск · Вокзал");
    H.Reset();H.MarketDirection(M,Top,H.W0,H.H0);
    assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Record(Clue,true) && B.Page==38);
    constexpr auto Bay=X::Road::Bay;
    Pin(Bay,"Базарная · Ряды");
    M.Story.Lead=Partner ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    C.Location={100.*Station.X,100.*Station.Y,0.};
    Draw(Clue==1 ? "термос":Clue==2 ? "номер кассы":"три звука");
    assert(H.Has(FString::Printf("%.1f м",std::hypot(Station.X-Bay.X,Station.Y-Bay.Y)).c_str()));
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Bay.X-2680.*std::cos(Yaw+Angle),100.*Bay.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Стрелка");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("Осмотреть вывески"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Bay.X+X::Road::Radius)+.01,100.*Bay.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bMarketMissing=true;Draw("недоступна");M.bMarketMissing=false;
    Draw("Осмотреть вывески");assert(H.Lines.empty() && H.Has("Читка") && !H.Has("Передай руль"));

    const auto Step=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        M.MarketOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        for (int I=0;I<Hz*4 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    const auto Search=[&](const char* Status)
    {
        Draw(Status);
        assert(H.Has("Слева") && H.Has("В центре") && H.Has("Справа") && H.Has("Осмотрено"));
        assert(H.Has("Вспомнить рисунок")==(V.Now==Phase::Search));
        assert(H.Has("Подтвердить")==V.Inspected());
        assert(H.Has("Повторить звон")==V.CanReplaySign());
        assert(H.Boxes.size()==(V.Now==Phase::Inspect ? 6U:5U));
        if (V.Now==Phase::Inspect)
        {
            const auto& Focus=H.Boxes[1+V.Focus];
            const auto& Underline=H.Boxes[5];
            assert(Underline.X==Focus.X && Underline.W==Focus.W && Underline.Y==Focus.Y+31.);
        }
    };
    V.Begin(B,{},Partner);
    assert(V.Clue==Clue && V.Partner==Partner);
    Wait(Phase::Arrival);Wait(Phase::Clue);
    Search("0 / 3");Step(0,true);Wait(Phase::Clue);
    Step(1);Search("Осматриваем");Step(2);Search("0 / 3");
    const auto Inspect=[&](int Sign,const char* Count)
    {
        assert(V.Now==Phase::Inspect && V.Focus==Sign && !V.T);
        for (int I=0;I<3*Hz/5;++I)
        {
            Search("Осматриваем");Step(0,true);
        }
        assert(V.Has(Sign) && V.Inspected());
        Search(Count);
        for (int I=0;I<2*Hz && !V.CanReplaySign();++I) Step(0,false);
        assert(V.CanReplaySign());
        Search(Count);Step(Sign);
        assert(V.ReplaySign && !V.CanReplaySign());
        Search(Count);Step(0,true);
    };
    Inspect(2,"1 / 3");Draw("Успеть до закрытия");
    assert(H.Has("Попросить копию оценки") && !H.Has("джингл") && H.Has("Собери звуки")==(Clue==3));
    Step(3);assert(!V.Pick && V.Now==Phase::Choose);
    Step(0,true);Search("1 / 3");M.StopStarlet();
    Draw("Продолжить");assert(H.Has("Сбросить выбор") && H.Has("1 / 3") && !H.Has("Читка"));
    V.Begin(B,M.MarketOrder,Partner);Search("1 / 3");
    Step(1);Inspect(1,"2 / 3");Wait(Phase::Wrong);Search("2 / 3");
    Step(3);Inspect(3,"3 / 3");Wait(Phase::Wrong);Search("3 / 3");
    Step(2);Inspect(2,"3 / 3");Draw("Вернуться к вывескам");
    assert(H.Has("джингл")==V.Trio() && V.Trio()==(Clue==3) && !H.Has("Собери звуки"));
    Step(Pick);Step(0,true);Draw("Повторить");
    Step(1);Draw("Успеть");assert(V.Seen==7 && !M.MarketOrder.Pick);
    Step(Pick);M.StopStarlet();
    Draw("Продолжить");assert(H.Has("Сбросить выбор") && !H.Has("Читка"));
    Draw(Pick==1 ? "До закрытия":Pick==2 ? "Копия оценки":"Джингл за звонок");
    Pin(Bay,"Базарная · Ряды");
    M.bMarketMissing=true;Draw("Сбрось выбор");M.bMarketMissing=false;
    M.MarketOrder={};Draw("Осмотреть вывески");assert(!H.Has("Сбросить выбор"));
    M.MarketOrder={7,Pick};V.Begin(B,M.MarketOrder,Partner);
    assert(V.Now==Phase::Buzzer && !V.T && V.Seen==7);
    const auto Meter=[&]()
    {
        Draw(Partner ? "Ответь хозяйке":"Дай знак Утюгу");
        if (V.Assist)
        {
            ++Help;
            assert(H.Boxes.size()==2 && H.Has("Без таймера") && H.Has("Когда готов"));
            assert(!H.Has("СЕЙЧАС") && !H.Has("цветной зоне"));
            return;
        }
        assert(H.Boxes.size()==5);
        const auto& Bar=H.Boxes[2];
        const auto& Zone=H.Boxes[3];
        const auto& Cursor=H.Boxes[4];
        assert(std::abs((Zone.X-Bar.X)/Bar.W*3.5-2.1)<1.e-5);
        assert(std::abs(Zone.W/Bar.W*3.5-1.4)<1.e-5);
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*3.5-V.T)<1.e-5);
        assert(H.Has("СЕЙЧАС")==V.Window());
        if (H.Has("СЕЙЧАС")) ++Signals;
    };
    while (V.Now==Phase::Buzzer) {Meter();Step();}
    const int WindowFrames=7*Hz/5;
    assert(V.Now==Phase::Miss && Signals==WindowFrames);
    Draw("Без таймера");Step(0,true);
    while (V.Now==Phase::Buzzer) {Meter();Step(0,V.T+1./Hz+1.e-6>=3.5);}
    assert(V.Now==Phase::Knock && Signals==2*WindowFrames);
    const auto Talk=[&]()
    {
        Wait(Phase::Knock);Wait(Phase::Request);Wait(Phase::Line);Wait(Phase::Deal);
        assert(V.Now==Phase::Review);
        while (!V.Ready()) {Draw("Другой вопрос");assert(!H.Has("За фигуркой"));Step();}
        Draw("За фигуркой");
    };
    Talk();Step(1);Draw("Успеть");assert(!V.Pick);
    Step(Pick);Step(0,true);Step(2);
    assert(V.Assist && V.Now==Phase::Buzzer);
    for (int J=0;J<5*Hz;++J) {Meter();Step();}
    assert(V.Window());Step(0,true);Talk();
    assert(B.Record(V.Pick,true) && B.Page==39);
    M.StopStarlet();M.MarketOrder={};
    H.Map(M,H.W0,H.H0);assert(!H.Has("Киоск · Вокзал") && !H.Has("Базарная · Ряды"));
    H.Reset();H.MarketDirection(M,Top,H.W0,H.H0);assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Undo() && B.Page==38);Pin(Bay,"Базарная · Ряды");
    assert(B.Undo() && B.Page==37);Pin(Station,"Киоск · Вокзал");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Partner,Clue,Pick,Width,Height,Pins,Views,Frames,Signals,Help);
}
}

int main()
{
    std::puts("hz,partner,clue,pick,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (bool Partner:{false,true}) for (int Clue:{1,2,3})
        for (int Pick=1;Pick<=(Clue==3 ? 3:2);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Partner,Clue,Pick,int(View.X),int(View.Y));
}
