// №50. Исполняем HUD и проекцию DrawMap, проверяем покадровое совпадение
// подсказок с действиями. Метрики шрифта и Canvas остаются для UE.
#define P35_WINDOW_DIRECTIONS
#include "DawnDirections.cpp"
#include "WindowHud.inl"
#include "WindowReview.h"

namespace
{
namespace X=PosadkaWindow;
using Phase=X::Phase;

void Run(int Hz,int Plan,bool Stamp,int Pick,int Route,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Window;
    auto& C=M.Auto;
    constexpr auto Goal=X::Venue;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Bearings=0,Frames=0,Sliding=0,Reads=0;
    const auto Pin=[&]()
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has("Кафе у банка") && H.Lines.size()==std::size(X::Road::Route) && Near(H.Lines.back().A,P));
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
        H.Map(M,H.W0,H.H0);assert(!H.Has("Кафе у банка"));
        H.Reset();H.WindowDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Lines.empty() && H.Boxes.empty());
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.WindowDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==50 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        ++Frames;
        if (!V.Active())
        {
            assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("РУБЕЖ"));
            return;
        }
        assert(V.Stamped==Stamp && V.Deal==Plan);
        assert(H.Lines.empty() && H.Boxes.size()==2 && H.Has(V.Line()));
        assert(H.Has("R    Сначала") && H.Has("К машине") && H.Has(*V.Who() ? V.Who():"КАФЕ"));
        assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
        assert(!H.Has("Стрелка") && !H.Has("Читка"));
        const bool Scan=V.Now==Phase::Scan,Choice=V.Now==Phase::Choose;
        const int Stub=Plan==1 ? 14:Plan==2 ? 35:71;
        const auto Ticket=FString::Printf("Корешок БПАН    ·    ДК %02d    ·    35 000",Stub);
        assert(H.Has(Ticket.c_str())==(V.Now==Phase::Ticket));
        const bool Still=Scan && !V.Moving();
        assert(H.Has("1    Выше")==Still && H.Has("2    Ниже")==Still && H.Has("3    Корешок")==Still);
        assert(H.Has("Отменить сверку")==(V.Moving() && V.VerifyRow));
        assert(H.Has("E    Сверить")== (Scan && !V.Moving()));
        assert(H.Has("На корешке")== (Scan && V.Assisted));
        if (Scan && V.Assisted) assert(H.Has(FString::Printf("На корешке    ·    ДК %02d",Stub).c_str()));
        assert(H.Has("1    Спросить о ведомости")==Choice && H.Has("2    Обвинить Утюга")==Choice);
        assert(H.Has("3    Предложить эфир")==Choice && H.Has("E    Снова выслушать Вику")==Choice);
        assert(H.Has("1    Передумать")== (V.Now==Phase::Review));
        assert(H.Has("После сдвига")==(V.Moving() && !V.VerifyRow));
        assert(H.Has("Отменить повтор")==(V.Now==Phase::Wrong && V.ShowTicket));
        assert(H.Has("E    В ДК")==V.Ready());
        if (!Scan) return;
        Sliding+=V.Moving();Reads+=!V.Moving();
        constexpr int Numbers[]{14,35,48,71};
        for (int I=0;I<4;++I)
        {
            const auto Row=FString::Printf("ДК %02d    ·    %s",Numbers[I],I==2 ? "35 000":"3 500 000");
            assert(H.Has(Row.c_str())==(I==V.Row && !V.Moving()));
        }
    };
    OtherPage();
    B=WindowReview::Book(Plan);B.Waiver=Stamp;
    assert(B.Page==50 && B.OptionsNow().Count()==3);Pin();
    C.Location={100.*Goal.X+3120.,100.*Goal.Y,0.};
    M.RightHero=false;M.Story.Lead=PosadkaStory::Hero::Utyug;
    Draw("Tab    Передай руль Царёву");assert(!H.Has("Читка"));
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
        Draw("Кафе у банка");
        const auto Hint=X::Road::Guide(C.Location.X*.01,C.Location.Y*.01);
        assert(H.Has("Карта") && !H.Has("К столику") && H.Has(Hint.OnRoute ? "по маршруту":"26.8 м"));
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
    M.bWindowMissing=true;Draw("недоступна");M.bWindowMissing=false;
    Draw("E    К столику");assert(H.Has("Читка") && H.Has(Plan==1 ? "экземпляр":Plan==2 ? "Подпись Утюга":"обоих"));
    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.WindowOrder=V.Progress();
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
        assert(M.WindowOrder.Valid(B));
        M.StopStarlet();Draw("E    Продолжить разговор");assert(H.Has("Сбросить") && H.Has(Hint) && !H.Has("Читка"));
        C.Speed.X=29.;Draw("Сбросить выбор можно на стоянке");assert(!H.Has("Backspace"));C.Speed.X=0.;
        Pin();M.bWindowMissing=true;Draw("Сбрось выбор");M.bWindowMissing=false;
        V.Begin(B,M.WindowOrder);assert(V.Now==Part);Draw(V.Line());
    };
    V.Begin(B,{});
    Wait(Phase::Entry,8);Wait(Phase::Ticket,4);Draw("E    Сверить");
    const auto Select=[&](int Target)
    {
        while (V.Row!=Target)
        {
            Draw("E    Сверить");
            const int Start=V.Row;
            Step(Target>Start ? 2:1);
            assert(V.Row==Start+(Target>Start ? 1:-1));
            const int Current=V.Row;
            // Пока рамка едет, ставим сверку в очередь и отменяем её цифрой.
            int Count=1;
            while (V.Moving())
            {
                Draw("Сдвигаю");
                Step(Count==1 ? 0:3,Count==1);
                assert(V.VerifyRow==(Count==1));
                assert(V.Now==Phase::Scan && V.Row==Current);
                ++Count;assert(Count<Hz);
            }
            assert(Count==(16*Hz+99)/100);
            Draw("E    Сверить");
        }
    };
    if (Route)
    {
        // Похожая сумма настоящая, а номер чужой. Затем чужая строка с миллионами.
        Step(0,true);Wait(Phase::Wrong,4);Draw("E    Сверить");
        const int Wrong=Plan==1 ? 3:0;
        Select(Wrong);
        Step(Wrong ? 2:1);assert(!V.Moving() && V.Row==Wrong);
        Step(0,true);Wait(Phase::Wrong,4);Draw("E    Сверить");
    }
    if (Route==2)
    {
        Step(3);Wait(Phase::Ticket,4);Draw("На корешке");
        assert(V.Assisted);
    }
    Select(Plan==1 ? 0:Plan==2 ? 1:3);
    assert(V.Assisted==(Route==2));
    Step(0,true);Wait(Phase::Proof,8);Draw("3    Предложить эфир");
    Resume(Phase::Choose,"Суммы сверены");
    if (Route==2) {Step(0,true);Wait(Phase::Proof,8);Draw("3    Предложить эфир");}
    for (int Choice:{Pick%3+1,Pick})
    {
        Step(Choice);Wait(Phase::Answer,8);
        if (Choice==Pick)
        {
            Resume(Phase::Answer,"Проверь решение");
            Wait(Phase::Answer,8);
        }
        Wait(Phase::Review,4);Draw("E    В ДК");assert(V.Pick==Choice);
        if (Choice!=Pick) {Step(1);Draw("1    Спросить о ведомости");}
    }
    assert(B.Record(Pick,true) && B.Page==51);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,int(Stamp),Pick,Route,
        Width,Height,Pins,Bearings,Frames,Sliding,Reads);
}
}

int main()
{
    std::puts("hz,deal49,stamp49,pick,route,width,height,pins,bearings,frames,moving,compare");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) for (bool Stamp:{false,true})
        for (int Pick:{1,2,3}) for (int Route:{0,1,2})
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Plan,Stamp,Pick,Route,int(View.X),int(View.Y));
}
