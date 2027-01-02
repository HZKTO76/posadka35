// №37. Настоящие команды HUD и проекция карты, без Canvas и шрифтов UE.
#define P35_WARM_DIRECTIONS
#include "DawnDirections.cpp"
#include "WarmHud.inl"

namespace
{
namespace X=PosadkaWarm;
using Phase=X::Phase;
void Run(int Hz,int Past,int Poster,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Warm;
    auto& C=M.Auto;
    B={};
    while (B.Page<36)
        assert(B.Record(B.Page==2 ? Past:B.Page==35 && Poster==3 ? 2:1,true));
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Views=0,Frames=0,ReelFrames=0,Signals=0,Help=0;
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
        H.Reset();H.WarmDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==37 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине"));
            if (*V.Line()) assert(H.Has(V.Line())==V.Caption());
            if (*V.Who()) assert(H.Has(V.Who())==V.Caption());
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ПОКА ТЁПЛАЯ"));
        ++Frames;
        if (V.Filming()) ++ReelFrames;
        assert(Frames-ReelFrames<60*Hz && ReelFrames<34*Hz);
    };
    constexpr auto DK=PosadkaSpot::Road::DK;
    Pin(DK,"ДК · Показ");
    H.Reset();H.WarmDirection(M,Top,H.W0,H.H0);
    assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Record(Poster==2 ? 2:1,true) && B.Page==37);
    constexpr auto Bay=X::Road::Bay;
    Pin(Bay,"Киоск · Вокзал");
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    C.Location={100.*DK.X,100.*DK.Y,0.};
    Draw(Poster==1 ? "с Бпанчиком":Poster==2 ? "обороте афиши":"машины брата");
    assert(H.Has(FString::Printf("%.1f м",std::hypot(DK.X-Bay.X,DK.Y-Bay.Y)).c_str()));
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Bay.X-2680.*std::cos(Yaw+Angle),100.*Bay.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Стрелка");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("Подойти к Касперу"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Bay.X+X::Road::Radius)+.01,100.*Bay.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.RightHero=false;Draw("Передай руль Царёву");M.RightHero=true;
    M.bWarmMissing=true;Draw("недоступна");M.bWarmMissing=false;
    Draw("Подойти к Касперу");assert(H.Lines.empty() && H.Has("Читка"));

    const auto Step=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        M.WarmOrder.Pick=V.Pick;
    };
    const auto Wait=[&](Phase Part)
    {
        for (int I=0;I<Hz*4 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    V.Begin(B,{});
    assert(V.Past==Past && V.Poster==Poster);
    Wait(Phase::Arrival);Wait(Phase::Debt);
    Draw("Посидеть");
    assert(H.Has("Снять распаковку"));
    if (Poster==1)
    {
        const auto Original=V;
        Step(0,true);Draw("Гимн аэрогриля");
        for (int I=0;I<Hz*34 && V.Now!=Phase::Wait;++I)
        {
            if (V.Now==Phase::Edit)
            {
                Draw("Стереть запись");
                assert(H.Has("Только шумы")==V.CanJoin());
                Step(Pick);
            }
            else
            {
                Draw(V.Now==Phase::Call ? "Аня":V.Now==Phase::Watch ? "Читырка":"Гимн аэрогриля");
                // Имена и титры обеих реплик исчезают на промежутке
                // между вопросом и ответом. Проверяем и кадры до начала речи.
                const auto Ms=std::lround(1000.*V.T);
                for (const auto& L:X::Dialogue::Lines)
                {
                    const bool Show=L.Scene==V.Now && (!L.Draft || L.Draft==V.Draft) &&
                        Ms>=L.StartMs && Ms<L.StartMs+L.LimitMs;
                    assert(H.Has(L.Text)==Show);
                }
                assert(H.Has("ЦАРЁВ")==(V.Caption() && V.Speaker()==X::Voice::Tsarev));
                assert(H.Has("УТЮГ")==(V.Caption() && V.Speaker()==X::Voice::Utug));
                Step();
            }
        }
        assert(V.Now==Phase::Wait && V.Pick==Pick);
        V=Original;M.WarmOrder={};Draw("Посидеть");
    }
    assert(H.Has("Помочь отменить") && H.Has("место в команде")==V.CanJoin());
    if (Past==2) {Step(3);assert(!V.Pick && V.Now==Phase::Choose);Draw("Посидеть");}
    Step(Pick);Step(0,true);Draw("Повторить");
    Step(1);Draw("Посидеть");assert(!M.WarmOrder.Active());
    Step(Pick);M.StopStarlet();
    Draw("Продолжить");assert(H.Has("Сбросить выбор") && !H.Has("Читка"));
    Draw(Pick==1 ? "Чай с Каспером":Pick==2 ? "Отмена заказа":"Место в команде");
    Pin(Bay,"Киоск · Вокзал");
    M.WarmOrder={};Draw("Подойти к Касперу");assert(!H.Has("Сбросить выбор"));
    M.WarmOrder.Pick=Pick;V.Begin(B,M.WarmOrder);
    assert(V.Now==Phase::Wait && !V.T && !V.Hits);

    // Реальные границы цветных зон и курсор, включая второй хлопок.
    const double Radius=Pick==1 ? .9:Pick==2 ? .4:.25;
    const double Span=Pick==1 ? 3.6:Pick==2 ? 1.6:2.75;
    const auto Meter=[&]()
    {
        Draw(V.Need()==1 ? "1 / 1":V.Hits ? "2 / 2":"1 / 2");
        if (V.Assist)
        {
            ++Help;
            assert(H.Boxes.size()==2 && H.Has("Без таймера") && H.Has("Когда готов"));
            assert(!H.Has("СЕЙЧАС") && !H.Has("цветной зоне"));
            if (Pick==3) assert(H.Has(V.Hits ? "Включить запись":"Дать сигнал"));
            return;
        }
        assert(H.Boxes.size()==size_t(4+V.Need()));
        const auto& Bar=H.Boxes[2];
        for (int I=0;I<V.Need();++I)
        {
            const auto& Zone=H.Boxes[3+I];
            const double Cue=Pick==1 ? 2.7:Pick==2 ? 1.2:I ? 2.5:1.;
            assert(std::abs((Zone.X-Bar.X+.5*Zone.W)/Bar.W*Span-Cue)<1.e-5);
            assert(std::abs(Zone.W/Bar.W*Span-2.*Radius)<1.e-5);
        }
        const auto& Cursor=H.Boxes.back();
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*Span-V.T)<1.e-5);
        assert(H.Has("СЕЙЧАС")==V.Window());
        if (H.Has("СЕЙЧАС")) ++Signals;
    };
    while (V.Now==Phase::Wait) {Meter();Step();}
    const int WindowFrames=int(std::lround(2.*Radius*Hz));
    assert(V.Now==Phase::Miss && Signals==WindowFrames);
    Draw("С Утюгом без таймера");
    Step(0,true);
    // На последнем доступном кадре ещё можно нажать.
    while (V.Now==Phase::Wait)
    {
        Meter();
        Step(0,V.T+1./Hz+1.e-6>=V.Centre()+V.Radius());
    }
    assert(V.Hits==V.Need() && V.Now==Phase::Reply && Signals==(V.Need()+1)*WindowFrames);
    Wait(Phase::Reply);Wait(Phase::Sketch);Wait(Phase::Read);
    while (!V.Ready()) {Draw("Другой ответ");assert(!H.Has("Взять чек"));Step();}
    Draw("Взять чек");Step(1);Draw("Посидеть");assert(!V.Pick);
    // Утюг держит очередь дольше всех окон. Требуется столько же отдельных E.
    Step(Pick);Step(0,true);Step(2);
    assert(V.Assist && V.Now==Phase::Wait);
    for (int I=0;I<V.Need();++I)
    {
        for (int J=0;J<5*Hz;++J) {Meter();Step();}
        assert(V.Hits==I && V.Window());
        Step(0,true);
    }
    assert(V.Hits==V.Need() && V.Now==Phase::Reply);
    Wait(Phase::Reply);Wait(Phase::Sketch);Wait(Phase::Read);
    while (!V.Ready()) Step();
    Draw("Взять чек");
    assert(B.Record(V.Pick,true) && B.Page==38);
    M.StopStarlet();M.WarmOrder={};
    H.Map(M,H.W0,H.H0);assert(!H.Has("Киоск · Вокзал") && !H.Has("ДК · Показ"));
    H.Reset();H.WarmDirection(M,Top,H.W0,H.H0);assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Undo() && B.Page==37);Pin(Bay,"Киоск · Вокзал");
    assert(B.Undo() && B.Page==36);Pin(DK,"ДК · Показ");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Past,Poster,Pick,Width,Height,Pins,Views,Frames,Signals,Help);
}
}

int main()
{
    std::puts("hz,choice2,poster,pick,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (int Past:{1,2,3}) for (int Poster:{1,2,3})
        for (int Pick=1;Pick<=(Past==2 ? 2:3);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Past,Poster,Pick,int(View.X),int(View.Y));
}
