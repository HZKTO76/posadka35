// №51. Исполняем HUD и проекцию DrawMap, проверяем покадровое совпадение
// подсказок с действиями. Метрики шрифта и Canvas остаются для UE.
#define P35_STUDIO_DIRECTIONS
#include "DawnDirections.cpp"
#include "StudioHud.inl"
#include "StudioReview.h"

namespace
{
namespace X=PosadkaStudio;
using Phase=X::Phase;

void Run(int Hz,int Plan,bool Friend,int Pick,int Route,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Studio;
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
        assert(H.Messages.size()==1 && H.Has("Радиорубка ДК") && H.Lines.size()==std::size(X::Road::Route) && Near(H.Lines.back().A,P));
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
        H.Map(M,H.W0,H.H0);assert(!H.Has("Радиорубка ДК"));
        H.Reset();H.StudioDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Lines.empty() && H.Boxes.empty());
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.StudioDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==51 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        ++Frames;
        if (!V.Active())
        {
            assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ДОЛЯ ЗА РАБОТУ"));
            return;
        }
        assert(V.Deal==Plan);
        assert(H.Lines.empty() && H.Boxes.size()==(V.Now==Phase::Cue ? 5:2) && H.Has(V.Line()));
        assert(H.Has("R    Сначала") && H.Has("К машине") && H.Has(*V.Who() ? V.Who():"ПУЛЬТ"));
        assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
        assert(!H.Has("Стрелка") && !H.Has("Читка"));
        assert(H.Has("Передать наушники")==(V.Now==Phase::Desk));
        assert(H.Has("Попросить Викторию")==(V.Now==Phase::Desk && V.Heard==3));
        assert(H.Has("Извиниться в эфире")==(V.Now==Phase::Choose && Plan==2));
        assert(H.Has("Только Царёв")==(V.Now==Phase::Choose));
        assert(H.Has("1    Передумать")== (V.Now==Phase::Review));
        assert(H.Has("К пульту")==(V.Now==Phase::Choose));
        assert(H.Has("Отменить передачу")==(V.Now==Phase::Listen && V.PassPhones));
        assert(H.Has("1    Повтор")==(V.Now==Phase::Miss));
        assert(H.Has("E    Подтвердить")==V.Ready());
        if (V.Now!=Phase::Cue) return;
        const auto& Zone=H.Boxes[3];
        const float Mark=H.Boxes.back().X+2.f;
        assert((Mark>=Zone.X-.001f && Mark<=Zone.X+Zone.W+.001f)==V.InRange(V.T));
        assert(H.Has("Сейчас!")==V.InRange(V.T));
        ++Marked;
        Signals+=V.InRange(V.T);
    };
    OtherPage();
    B=WindowReview::Book(Plan);assert(B.Record(Plan,true));Pin();
    const auto Start=X::Road::Route[0];
    C.Location={Start.X*100.,Start.Y*100.,0.};
    C.Forward={-.992083473,.125580186,0.};
    Draw("Развернись у кафе");assert(H.Lines.size()==3);
    C.Forward={.992083473,-.125580186,0.};
    Draw("Стрелка по маршруту");assert(!H.Has("Развернись"));
    C.Location={100.*Goal.X+3120.,100.*Goal.Y,0.};
    M.RightHero=true;
    M.Story.Lead=Friend ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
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
        Draw("Радиорубка ДК");
        const auto Hint=X::Road::Guide(C.Location.X*.01,C.Location.Y*.01);
        assert(H.Has("Карта") && !H.Has("В радиорубку") && H.Has(Hint.OnRoute ? "по маршруту":"26.8 м"));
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
    M.bStudioMissing=true;Draw("недоступна");M.bStudioMissing=false;
    Draw("E    В радиорубку");assert(H.Has("Читка") && H.Has(Plan==1 ? "джингла":Plan==2 ? "молчит":"обещанный"));
    V.Begin(B,{},Friend);
    const auto Step=[&](int Key=0,bool Act=false,bool Swap=false)
    {
        V.Advance(1./Hz,Key,Act,Swap);
        M.StudioOrder=V.Progress();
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
        assert(M.StudioOrder.Valid(B));
        M.StopStarlet();Draw("E    Вернуться к пульту");assert(H.Has("Сбросить") && H.Has(Hint) && !H.Has("Читка"));
        C.Speed.X=29.;Draw("Сбросить выбор можно на стоянке");assert(!H.Has("Backspace"));C.Speed.X=0.;
        Pin();V.Begin(B,M.StudioOrder);
        assert(V.Now==Part);
    };
    Wait(Phase::Entry,8);Draw("Послушай обе");
    Step(0,true);Wait(Phase::Listen,4);Draw("Переключись");
    Resume(Phase::Desk,"Одна дорожка");
    Step(0,false,true);Draw("Осталась эта");Step(0,true);Wait(Phase::Listen,4);
    Resume(Phase::Desk,"Оба канала");Draw("Свести по сигналу");
    if (Route==1) {Step(1);Wait(Phase::Cue,3);Wait(Phase::Miss,2);Draw("Свести по сигналу");}
    if (Route==2) Step(2);
    else {Step(1);Wait(Phase::Cue,2);Draw("Сейчас!");Step(0,true);}
    Wait(Phase::Mix,8);Resume(Phase::Choose,"Проверь титры");Draw("Только Царёв");
    if (Route==2) {Step(0,true);Wait(Phase::Mix,8);Draw("Только Царёв");}
    Step(Pick);Wait(Phase::Answer,8);Resume(Phase::Answer,"Проверь титры");Wait(Phase::Answer,8);
    Wait(Phase::Review,4);Draw("E    Подтвердить");assert(V.Pick==Pick);
    Step(1);Draw("Только Царёв");
    assert(B.Record(Pick,true) && B.Page==52);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,int(Friend),Pick,Route,
        Width,Height,Pins,Bearings,Frames,Marked,Signals);
}
}

int main()
{
    std::puts("hz,deal50,friend,pick,route,width,height,pins,bearings,frames,cue,hit");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) for (bool Friend:{false,true})
        for (int Pick=1;Pick<=2+(Plan==2);++Pick) for (int Route:{0,1,2})
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Plan,Friend,Pick,Route,int(View.X),int(View.Y));
}
