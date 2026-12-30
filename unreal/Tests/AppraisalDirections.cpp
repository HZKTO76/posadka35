// №39. Настоящие команды HUD и проекция карты, без Canvas и шрифтов UE.
#define P35_APPRAISAL_DIRECTIONS
#include "DawnDirections.cpp"
#include "AppraisalHud.inl"

namespace
{
namespace X=PosadkaAppraisal;
using Phase=X::Phase;
void Run(int Hz,int Clue,int Offer,bool Mark,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Appraisal;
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
        H.Reset();H.AppraisalDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==39 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("БРОНЗА НЕ ЗВЕНИТ"));
        ++Frames;
        assert(Frames<70*Hz);
    };
    constexpr auto Station=PosadkaMarket::Road::Bay;
    assert(B.Record(Clue,true) && B.Page==38);
    Pin(Station,"Базарная · Ряды");
    H.Reset();H.AppraisalDirection(M,Top,H.W0,H.H0);
    assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Record(Offer,true) && B.Page==39);
    constexpr auto Bay=X::Road::Bay;
    Pin(Bay,"Лавка");
    assert(!H.Has("Базарная · Ряды"));
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    C.Location={100.*Station.X,100.*Station.Y,0.};
    Draw(Offer==1 ? "до шести":Offer==2 ? "копию с печатью":"на диктофоне");
    assert(H.Has(FString::Printf("%.1f м",std::hypot(Station.X-Bay.X,Station.Y-Bay.Y)).c_str()));
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Bay.X-2680.*std::cos(Yaw+Angle),100.*Bay.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Стрелка");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("Отнести бронзу"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Bay.X+X::Road::Radius)+.01,100.*Bay.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.RightHero=false;Draw("Передай руль Царёву");M.RightHero=true;
    M.bAppraisalMissing=true;Draw("недоступна");M.bAppraisalMissing=false;
    Draw("Отнести бронзу");assert(H.Lines.empty() && H.Has("Читка без оттиска") && !H.Has("Передай руль"));

    const auto Step=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        M.AppraisalOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        for (int I=0;I<Hz*4 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    V.Begin(B,{});
    assert(V.Now==Phase::Shop && V.Tea==(Clue==1) && V.Offer==Offer);
    Draw(Offer==1 ? "зимородок":Offer==2 ? "акт подписан":"Отбивку");
    Wait(Phase::Shop);Wait(Phase::Lower);
    const auto Meter=[&]()
    {
        assert(V.Now==Phase::Weigh);
        Draw("Снять показание");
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
        assert(std::abs((Zone.X-Bar.X)/Bar.W*3.2-2.)<1.e-5);
        assert(std::abs(Zone.W/Bar.W*3.2-1.2)<1.e-5);
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*3.2-V.T)<1.e-5);
        assert(H.Has("СЕЙЧАС")==V.Window());
        if (H.Has("СЕЙЧАС")) ++Signals;
    };
    while (V.Now==Phase::Weigh) {Meter();Step();}
    const int WindowFrames=6*Hz/5;
    assert(V.Now==Phase::Miss && Signals==WindowFrames);
    Draw("С Утюгом без таймера");assert(H.Has("Повторить"));
    Step(0,true);
    while (V.Now==Phase::Weigh) {Meter();Step(0,V.T+1./Hz+1.e-6>=3.2);}
    assert(V.Now==Phase::Check && Signals==2*WindowFrames);
    Draw("Снять оттиск");assert(H.Has("Оставить всё как есть") && !H.Has("СЕЙЧАС"));
    M.StopStarlet();
    Draw("Продолжить в лавке");assert(H.Has("Взвешивание завершено") && !H.Has("Читка"));
    Pin(Bay,"Лавка");
    V.Begin(B,M.AppraisalOrder);assert(V.Now==Phase::Check);
    Step(3);Draw("Снять оттиск");assert(V.Step==1);
    // Повтор с помощью друга. На пятой секунде обычное окно уже закрыто.
    V.Begin(B,{});Wait(Phase::Shop);Wait(Phase::Lower);
    Step(0,true);Draw("Повторить");Step(2);
    assert(V.Assist && V.Now==Phase::Weigh);
    for (int J=0;J<5*Hz;++J) {Meter();Step();}
    assert(V.Window());Step(0,true);Draw("Снять оттиск");
    Step(Mark ? 1:2);
    if (Mark) Wait(Phase::Stamp);
    const auto Proof=Mark ? "Оттиск у Царёва":"Без оттиска";
    assert(V.Now==Phase::Alarm && V.Step==(Mark ? 2:3));
    Draw(Proof);M.StopStarlet();Draw(Proof);assert(H.Has("Сбросить выбор"));
    M.bAppraisalMissing=true;Draw("Сбрось выбор");M.bAppraisalMissing=false;
    V.Begin(B,M.AppraisalOrder);
    Wait(Phase::Alarm);Wait(Phase::Lift);
    Draw("Дослушать хозяйку");
    assert(H.Has("Уйти за Утюгом") && H.Has("позвонить Касперу")==V.Tea && H.Has(Proof));
    if (!V.Tea) {Step(3);assert(V.Now==Phase::Choose && !V.Pick);}
    Step(Pick);
    assert(V.Now==Phase::Answer);
    M.StopStarlet();Draw(Pick==1 ? "Выслушать хозяйку":Pick==2 ? "Уйти вместе":"Звонок Касперу");
    V.Begin(B,M.AppraisalOrder);
    const auto Resolve=[&]()
    {
        Wait(Phase::Answer);Wait(Phase::Reply);Wait(Phase::Close);
        assert(V.Now==Phase::Review);
        while (!V.Ready()) {Draw("Другой ответ");assert(!H.Has("Завершить встречу"));Step();}
        Draw("Завершить встречу");assert(H.Has(Proof));
    };
    Resolve();Step(1);
    assert(V.Now==Phase::Choose && !V.Pick && V.Step==(Mark ? 2:3));
    Draw("Дослушать хозяйку");Step(Pick);Resolve();
    assert(B.Record(V.Pick,true) && B.Page==40);
    B.ScaleMark=V.Step==2;
    M.StopStarlet();M.AppraisalOrder={};
    H.Map(M,H.W0,H.H0);assert(!H.Has("Лавка") && !H.Has("Базарная · Ряды"));
    H.Reset();H.AppraisalDirection(M,Top,H.W0,H.H0);assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Undo() && B.Page==39 && !B.ScaleMark);Pin(Bay,"Лавка");Draw("Отнести бронзу");
    assert(B.Undo() && B.Page==38);Pin(Bay,"Базарная · Ряды");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        Hz,Clue,Offer,Mark,Pick,Width,Height,Pins,Views,Frames,Signals,Help);
}
}

int main()
{
    std::puts("hz,clue,offer,scale_mark,pick,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (int Clue:{1,2,3}) for (int Offer=1;Offer<=(Clue==3 ? 3:2);++Offer)
        for (bool Mark:{false,true}) for (int Pick=1;Pick<=(Clue==1 ? 3:2);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Clue,Offer,Mark,Pick,int(View.X),int(View.Y));
}
