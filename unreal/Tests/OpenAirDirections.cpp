// №48. Реальные команды HUD и маркер карты. Отрисовку шрифта проверяем в UE.
#define P35_OPENAIR_DIRECTIONS
#include "DawnDirections.cpp"
#include "OpenAirHud.inl"
#include "OpenAirReview.h"

namespace
{
namespace X=PosadkaOpenAir;
using Phase=X::Phase;

void Run(int Hz,int Plan,bool Coin,int Pick,int Route,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Concert;
    auto& C=M.Auto;
    constexpr auto Goal=X::Venue;
    const bool Single=Plan==2;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Bearings=0,Frames=0,Lit=0,Help=0;
    const auto Pin=[&]()
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has("Летняя эстрада") && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Летняя эстрада"));
        H.Reset();H.OpenAirDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Lines.empty() && H.Boxes.empty());
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.OpenAirDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==48 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        ++Frames;
        assert(Frames<100*Hz);
        if (!V.Active())
        {
            assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("СОРВАННЫЙ КУПЛЕТ"));
            return;
        }
        assert(V.Single==Single && V.Coin==Coin && V.Tow==(Plan==3));
        assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
        assert(H.Has(*V.Who() ? V.Who():"ЭСТРАДА"));
        assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
        assert(!H.Has("Стрелка") && !H.Has("Читка"));
        assert(H.Has("Звон пятака")== (V.Now==Phase::Choose && Coin));
        assert(H.Has("Хлопок зала")== (V.Now==Phase::Choose && Single));
        assert(H.Has("Вступить на стук")== (V.Now==Phase::Choose && !Single));
        assert(H.Has("Приготовься")== (V.Now==Phase::Drop));
        assert(H.Has("Сменить знак")== (V.Now==Phase::Miss));
        assert(H.Has("Назвать обоих")==V.Decision());
        assert(H.Has("Обсудить за кулисами")==V.Decision());
        assert(H.Has("Передумать")== (V.Now==Phase::Review));
        assert((H.Has("2    Спеть") || H.Has("2    Другой куплет"))==(V.Now==Phase::Review && V.Coin));
        assert(H.Has("[")==(V.Pending!=X::Take::Action::None));
        assert(H.Has("E    К Антону")==V.Ready());
        assert(H.Has("СЕЙЧАС")== (V.Window() && !V.Assist));
        assert(H.Boxes.size()==(V.Now==Phase::Answer ? 7u:2u));
        if (V.Now!=Phase::Answer) return;
        assert(H.Has(FString::Printf("%d / 3",V.Hits).c_str()));
        assert(H.Has("подсказывает")== (V.Assist && V.Hits<3));
        assert(H.Has("Вступили!")== (V.Hits==3));
        const auto& Bar=H.Boxes[2];
        const auto& Tick=H.Boxes[6];
        const double Pos=Tick.X+.5*Tick.W;
        assert(std::abs((Pos-Bar.X)*6./Bar.W-V.T)<.001);
        for (int I=0;I<3;++I)
        {
            const auto& Mark=H.Boxes[3+I];
            assert(std::abs((Mark.X-Bar.X)*6./Bar.W-(.8+2.*I))<.001);
            assert(std::abs(Mark.W/Bar.W-1./12.)<.001);
            if (I==V.Hits) assert((Pos+.001>=Mark.X && Pos+.001<Mark.X+Mark.W)==V.Window());
        }
    };
    OtherPage();
    B=OpenAirReview::Book(Plan);B.CoinTake=Coin;
    assert(B.Page==48 && B.OptionsNow().Count()==1+int(Coin));Pin();
    C.Location={100.*Goal.X+3120.,100.*Goal.Y,0.};
    M.RightHero=false;M.Story.Lead=PosadkaStory::Hero::Utyug;
    Draw("Передай руль Царёву");assert(!H.Has("Читка"));
    C.Speed.X=29.;Draw("Стрелка");assert(!H.Has("Tab") && !H.Has("Читка"));C.Speed.X=0.;
    M.RightHero=true;M.Story.Lead=PosadkaStory::Hero::Tsarev;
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
        Draw("Летняя эстрада");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("На сцену"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Bearings;
    }
    C.Location={100.*(Goal.X+X::Radius)+.01,100.*Goal.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bConcertMissing=true;Draw("недоступна");M.bConcertMissing=false;
    Draw("На сцену");assert(H.Has("Читка") && H.Has(Single ? "Один микрофон":"второго микрофона"));
    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.ConcertOrder=V.Progress();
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
        assert(V.Now==Part && M.ConcertOrder.Active());
        M.StopStarlet();Draw("Продолжить");assert(H.Has("Сбросить") && H.Has(Hint) && !H.Has("Читка"));
        Pin();M.bConcertMissing=true;Draw("Сбрось выбор");M.bConcertMissing=false;
        V.Begin(B,M.ConcertOrder);assert(V.Now==Part);
    };
    V.Begin(B,{});
    Wait(Phase::Entrance,6);Draw("1    ");
    if (!Coin) {Step(2);assert(V.Now==Phase::Choose);Draw("1    ");}
    Step(Pick);Resume(Phase::Check,"С проверки звука");
    Wait(Phase::Check,4);Wait(Phase::Drop,2);
    if (Route)
    {
        // Ранний ввод, пропущенный сигнал с подсказкой или смена знака.
        if (Route==2)
        {
            for (int I=0;I<Hz*13/10;++I)
            {
                Draw(V.Line());assert(V.Window()==(I>=Hz*4/5));Step();
            }
        }
        else Step(0,true);
        if (Width==1280)
        {
            Step(1);Draw("[1    С подсказкой");
            Step(0,true);Draw("[E    Ещё раз");
            Step(2);Draw("[2    Сменить знак");
            Step(Route==3 ? 2:Route==2 ? 1:0,Route==1);
            for (int I=4;I<Hz*2;++I) Step();
        }
        else
        {
            Wait(Phase::Miss,2);Draw("Ещё раз");
            Step(Route==3 ? 2:Route==2 ? 1:0,Route==1);
        }
        if (Route==3)
        {
            assert(V.Now==Phase::Choose);Draw("1    ");
            Step(Coin ? 3-Pick:1);Wait(Phase::Check,4);
        }
        Wait(Phase::Drop,2);
    }
    for (int I=0;I<Hz*6;++I)
    {
        assert(V.Now==Phase::Answer);
        Draw(V.Line());Lit+=H.Has("СЕЙЧАС");Help+=H.Has("подсказывает");
        const int Offset=Route==0 ? Hz*4/5:Route==3 ? Hz*13/10-1:Hz;
        Step(0,Route!=2 && I%(2*Hz)==Offset);
    }
    assert(V.Hits==3 && V.Passed);
    assert(Help==(Route==2 ? 5*Hz:0));
    assert(Lit==(Route==2 ? 0:3*(Route==0 ? 1:Route==1 ? Hz/5+1:Hz/2)));
    Resume(Phase::Play,"без фонограммы");
    Wait(Phase::Play,8);
    for (int Deal:{1,2})
    {
        Wait(Phase::Offer,6);Draw("Обсудить за кулисами");Step(Deal);
        Resume(Phase::Review,"договорённость");
        for (int I=0;I<Hz*2;++I) {Draw("Передумать");assert(!H.Has("К Антону"));Step();}
        Draw("К Антону");assert(V.Deal==Deal);
        if (Deal==1) Step(1);
    }
    assert(B.Record(V.Pick,true) && B.Page==49);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,int(Coin),Pick,Route,
        Width,Height,Pins,Bearings,Frames,Lit,Help);
}
}

int main()
{
    std::puts("hz,plan47,coin45,pick,route,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) for (bool Coin:{false,true})
        for (int Pick=1;Pick<=1+int(Coin);++Pick) for (int Route:{0,1,2,3})
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Plan,Coin,Pick,Route,int(View.X),int(View.Y));
}
