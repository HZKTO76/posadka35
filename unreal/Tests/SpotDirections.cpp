// №36. Настоящие команды HUD и проекция карты, без Canvas и шрифтов UE.
#define P35_SPOT_DIRECTIONS
#include "DawnDirections.cpp"
#include "SpotHud.inl"
#include "CheckoutReview.h"

namespace
{
namespace X=PosadkaSpot;
using Phase=X::Phase;
void Run(int Hz,int Plan,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Spot;
    auto& C=M.Auto;
    B=CheckoutReview::Book();
    assert(B.Record(Plan==3 ? 3:1,true) && B.Record(1,true) && B.Page==35);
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
        H.Reset();H.SpotDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==36 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
            if (V.Pick) assert(H.Has(V.Guest() ? "В центре    ·    Бпанчик":"В центре    ·    Царёв"));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("САНТИМЕТР СЛАВЫ"));
        ++Frames;
        assert(Frames<60*Hz);
    };
    Pin(PosadkaDelivery::Road::Start,"Двор Ромы");
    H.Reset();H.SpotDirection(M,Top,H.W0,H.H0);
    assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Record(Plan,true));
    constexpr auto DK=X::Road::DK;
    Pin(DK,"ДК · Показ");
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    const auto Start=Plan==2 ? X::Road::Shop:X::Road::Garage;
    C.Location={100.*Start.X,100.*Start.Y,0.};
    Draw(Plan==1 ? "собрать машину":Plan==2 ? "машине брата":"стойки Данка");
    assert(H.Has(FString::Printf("%.1f м",std::hypot(Start.X-DK.X,Start.Y-DK.Y)).c_str()));
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*DK.X-2680.*std::cos(Yaw+Angle),100.*DK.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Стрелка");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("Включить"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(DK.X+X::Road::Radius)+.01,100.*DK.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.RightHero=false;Draw("Передай руль Утюгу");M.RightHero=true;
    M.bSpotMissing=true;Draw("недоступна");M.bSpotMissing=false;
    Draw("Включить");assert(H.Lines.empty() && H.Has("Читка"));

    const auto Step=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        M.SpotOrder.Pick=V.Pick;
    };
    const auto Wait=[&](Phase Part)
    {
        for (int I=0;I<Hz*4 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    V.Begin(B,{});Wait(Phase::Opening);Wait(Phase::Reply);
    Step(3);assert(!V.Pick && V.Now==Phase::Choose);
    Draw(Plan==1 ? "своей машине":Plan==2 ? "машине брата":"стойках Данка");
    assert(H.Has("Царёв на Читырке"));
    Step(3-Pick);Step(0,true);Draw("Повторить");
    Step(1);Draw("Кого ставим");assert(!M.SpotOrder.Active());
    Step(Pick);M.StopStarlet();
    Draw("Продолжить");assert(H.Has("Сбросить выбор") && !H.Has("Читка"));
    Pin(DK,"ДК · Показ");
    M.SpotOrder={};Draw("Включить");assert(!H.Has("Сбросить выбор"));
    M.SpotOrder.Pick=Pick;V.Begin(B,M.SpotOrder);
    assert(V.Now==Phase::Run && !V.T && !V.Hits);

    // Полностью пропускаем хлопок, затем попадаем в последнем
    // доступном кадре вручную или доверяем второй сигнал Царёву.
    const auto Meter=[&]()
    {
        Draw(V.Hits==3 ? "Снято":" / 3");
        assert(H.Boxes.size()==7);
        const auto& Bar=H.Boxes[2];
        for (int I=0;I<3;++I)
        {
            const auto& Zone=H.Boxes[3+I];
            assert(std::abs((Zone.X-Bar.X+.5*Zone.W)/Bar.W*5.5-(1.+1.5*I))<1.e-5);
            assert(std::abs(Zone.W/Bar.W*5.5-.4)<1.e-5);
        }
        const auto& Cursor=H.Boxes.back();
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*5.5-V.T)<1.e-5);
        const bool AutoCue=V.Hits==1 && V.Assist;
        assert(H.Has("СЕЙЧАС")==(!AutoCue && V.Window()));
        if (AutoCue) {++Help;assert(H.Has("Второй хлопок") && !H.Has("E    "));}
        if (V.Hits==3) assert(!H.Has("E    "));
        if (H.Has("СЕЙЧАС")) ++Signals;
    };
    while (V.Now==Phase::Run) {Meter();Step();}
    assert(V.Now==Phase::Miss && Signals==2*Hz/5);
    Draw("Принять помощь");
    const bool Assist=Pick==2;
    Step(Assist ? 2:0,!Assist);
    while (V.Now==Phase::Run)
    {
        Meter();
        const int Frame=int(std::lround(V.T*Hz));
        Step(0,V.Hits<3 && !(Assist && V.Hits==1) && Frame==(10+15*V.Hits+2)*Hz/10-1);
    }
    assert(V.Hits==3 && V.Now==Phase::Applause && Assist==(Help>0));
    assert(Signals==(Assist ? 3:4)*2*Hz/5);
    Wait(Phase::Applause);Wait(Phase::Last);
    assert(V.Now==Phase::Review);
    while (!V.Ready()) {Draw("Сменить участника");assert(!H.Has("Утвердить"));Step();}
    Draw("Утвердить");Step(1);
    assert(V.Now==Phase::Choose && !V.Pick);
    Draw("Кого ставим");
    M.StopStarlet();Draw("Включить");
    assert(B.Record(Pick,true) && B.Page==37);
    H.Map(M,H.W0,H.H0);assert(H.Has("Киоск · Вокзал") && !H.Has("ДК · Показ") && !H.Has("Двор Ромы"));
    H.Reset();H.SpotDirection(M,Top,H.W0,H.H0);assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Undo() && B.Page==36);Pin(DK,"ДК · Показ");
    assert(B.Undo() && B.Page==35);Pin(PosadkaDelivery::Road::Start,"Двор Ромы");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Pick,Width,Height,Pins,Views,Frames,Signals,Help);
}
}

int main()
{
    std::puts("hz,order35,pick,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) for (int Pick:{1,2})
        for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
            Run(Hz,Plan,Pick,int(View.X),int(View.Y));
}
