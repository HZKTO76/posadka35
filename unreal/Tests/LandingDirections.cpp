#define P35_LANDING_DIRECTIONS
#include "DawnDirections.cpp"
#include "RotorReview.h"
#include "LandingHud.inl"

namespace
{
namespace X=PosadkaLanding;
using P=X::Phase;
// Повторяем путь №87 до той же стоянки. Геометрия дороги проверена в RoccoRoad.py.
static_assert(X::Route.back().X==PosadkaRocco::Venue.X && X::Route.back().Y==PosadkaRocco::Venue.Y);
auto History(int Signal,bool Crew,bool Witness)
{
    auto B=RotorReview::Book(Signal);
    B.PortWitness=Witness;
    assert(B.Record(Crew ? 1:2,true));
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==89 && R.PortWitness==Witness);
    assert(R.Choice[87]==Signal && R.First(88)==Crew);
    return R;
}

void Direction(int W,int H,int Hz)
{
    APosadkaMode M(1);
    APosadkaHud Canvas(W,H);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Landing;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Trail=0,Aim=0,Window=0,Loads=0,Review=0,Arrows=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.LandingDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("СОБАЧИЙ СЛУХ"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.LandingDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=History(1,true,false);
    using Hero=PosadkaStory::Hero;
    M.Story.Lead=Hero::Utyug;
    Canvas.Map(M,W,H);
    assert(Canvas.Messages.size()==1 && Canvas.Has("Стоянка у стадиона"));
    const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
    const auto Project=[&](const auto& Q)
    {
        return FVector2D{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
    };
    assert(Canvas.Lines.size()==X::Route.size() && Near(Canvas.Lines.back().A,Project(X::Venue)));
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto& L=Canvas.Lines[I-1];
        assert(Near(L.A,Project(X::Route[I-1])) && Near(L.B,Project(X::Route[I])));
    }
    M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
    M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
    // Сопоставляем проекцию стрелки реального HUD и Guide на каждом участке.
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto A=X::Route[I-1],D=X::Route[I];
        const double Len=std::hypot(D.X-A.X,D.Y-A.Y);
        C.Location={A.X*100.,A.Y*100.,0.};
        C.Forward={(D.X-A.X)/Len,(D.Y-A.Y)/Len,0.};
        const auto G=X::Guide(A.X,A.Y,C.Forward.X,C.Forward.Y);
        if (X::Distance(A.X,A.Y)<=X::Radius) continue;
        Draw("К воротам стадиона");
        assert(Canvas.Lines.size()==3);
        const FVector2D Base(480.,Top+65.),F(std::sin(G.Angle),-std::cos(G.Angle)),N(-F.Y,F.X);
        assert(Near(Canvas.Lines[0].A,Base-F*12.) && Near(Canvas.Lines[0].B,Base+F*14.));
        for (int J=1;J<=2;++J)
        {
            assert(Near(Canvas.Lines[J].A,Canvas.Lines[0].B));
            assert(Near(Canvas.Lines[J].B,Base+F*3.+N*(J==1 ? -7.:7.)));
        }
        ++Arrows;
    }
    C.Location={100.*X::Route.front().X,100.*X::Route.front().Y,0.};
    for (int Signal:{1,2,3}) for (bool Crew:{false,true}) for (bool Witness:{false,true})
    {
        B=History(Signal,Crew,Witness);
        Draw(Signal==1 ? "голос Царёва":Signal==3 ? "два свистка":Crew ? "Второй катер":
             Witness ? "Дежурный":"громких звуков");
        assert(Canvas.Has("940.9 м"));
    }
    C.Location={0.,20000.,0.};Draw("Вернись на маршрут");
    M.Story.Lead=Hero::Tsarev;Draw("Tab    Передать руль Утюгу");
    C.Speed.X=29.;Draw("Остановись для передачи");C.Speed.X=0.;
    C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
    Draw("Tab    Передать руль Утюгу");assert(!Canvas.Has("E    "));
    M.Story.Lead=Hero::Utyug;
    C.Location.Y-=100.*(X::Radius+.001);
    Draw("К воротам");assert(!Canvas.Lines.empty());
    C.Location.Y+=.2;Draw("E    На речную пристань");assert(Canvas.Lines.empty());
    C.Speed.X=29.;Draw("Останови Читырку");C.Speed.X=0.;
    M.bLandingMissing=true;Draw("Проверь модели");M.bLandingMissing=false;

    // При возврате на стоянку автор сигнала всё ещё Утюг. После Tab
    // новый управляющий — Царёв. Проверяем обе подсказки для каждой фазы.
    const auto Resume=[&]()
    {
        const auto O=V.Progress();
        const bool Friend=V.Now<=P::Signal;
        assert(O.Valid(B) && O.WantsFriend()==Friend);
        auto Played=V;
        V={};M.LandingOrder=O;
        M.Story.Lead=Friend ? Hero::Tsarev:Hero::Utyug;
        Draw(Friend ? "Tab    Передать руль Утюгу":"Tab    Передать руль Царёву");
        assert(!Canvas.Has("E    ") && Canvas.Has("Backspace    Начать заново"));
        M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
        C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
        Draw("E    Продолжить на пристани");assert(!Canvas.Has("Tab    Передать"));
        V.Begin(B,O);
        assert(V.Now==Played.Now && V.Pick==Played.Pick && V.WantsFriend()==Friend);
        M.LandingOrder={};++Loads;
    };
    // Сверяем координаты команд Canvas с границами из условий миссии.
    const auto Gauge=[&](double A,double Z,double Pos,double Range)
    {
        const auto& K=Canvas.Boxes;
        assert(K.size()==5 && Canvas.Lines.empty());
        for (const auto& R:K) assert(R.Y>H*.6);
        const auto At=[&](double X0){return (W-788.)*.5+10.+760.*X0/Range;};
        assert(std::abs(K[2].X-At(0.))<.001 && K[2].W==760.);
        assert(std::abs(K[3].X-At(A))<.001 && std::abs(K[3].X+K[3].W-At(Z))<.001);
        assert(std::abs(K[4].X+.5*K[4].W-At(Pos))<.001);
    };
    const auto Step=[&](int N=0,bool E=false,bool Tab=false){V.Advance(1./Hz,N,E,Tab);};
    const auto Talk=[&](P Phase,int Seconds)
    {
        Resume();
        for (int I=0;I<Seconds*Hz;++I)
        {
            assert(V.Now==Phase && V.Audible());
            const auto Cue=V.Say();
            Draw(Cue.Text);
            assert(Canvas.Has(Cue.Actor==X::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
            assert(Canvas.Has(Phase==P::Entry ? "РЕЧНАЯ ПРИСТАНЬ":Phase==P::Found ? "НАСТИЛ":
                              Phase==P::Distress ? "В ВОДЕ":"У ТРАПА"));
            Step();
        }
    };
    const auto Walk=[&](int N)
    {
        assert(V.Now==P::Trail);
        Draw("ИДИ ЗА РОККО");
        Gauge(6.85,8.15,V.Metres,9.);
        assert(Canvas.Has("E    Осмотреть")==V.AtCargo());
        assert(Canvas.Has("Рано")==(!V.AtCargo() && V.Hint>0.));
        ++Trail;Step(N);
    };
    const auto Cast=[&]()
    {
        assert(V.Now==P::Aim);
        Draw("СПАСАТЕЛЬНЫЙ КРУГ");
        Gauge(1.18,1.82,V.Cycle(),3.);
        assert(Canvas.Has(B.OptionsNow().Label(V.Pick)) && Canvas.Has("Tab    Изменить выбор"));
        assert(Canvas.Has("E    Бросить")==V.Window());
        assert(Canvas.Has("Мимо")==(!V.Window() && V.Hint>0.));
        if (V.Window()) ++Window;
        ++Aim;
    };
    int Results=0;
    for (int Signal:{1,2,3}) for (bool Crew:{false,true}) for (bool Witness:{false,true})
    {
        B=History(Signal,Crew,Witness);
        const bool Radio=Signal==2 && !Crew && Witness;
        const bool Both=Signal!=2 || Crew || Witness;
        V.Begin(B,{});
        Talk(P::Entry,9);
        Resume();Step(0,true);Draw("Рано");
        for (int I=0;I<8*Hz;++I) Walk(1);
        Draw("Прошёл мимо");
        for (int I=0;I<2*Hz && V.Metres>7.8;++I) Walk(2);
        for (int I=0;I<2*Hz;++I) Walk(0);
        Draw("E    Осмотреть");Step(0,true);
        Talk(P::Found,12);
        Resume();Draw("Tab    Переключиться на Царёва");
        Step(0,true);assert(V.Now==P::Signal);
        Step(0,false,true);
        Talk(P::Distress,9);
        assert(V.Now==P::Choice && V.Radio()==Radio && V.Both()==Both);
        Resume();
        if (!Both) {Step(3);assert(V.Now==P::Choice);}
        const auto Menu=B.OptionsNow();
        assert(Menu.Count()==2+Both);
        for (int Pick=1;Pick<=Menu.Count();++Pick)
        {
            Draw("КОМУ БРОСИТЬ");
            for (int I=1;I<=Menu.Count();++I) assert(Canvas.Has(Menu.Label(I)));
            assert(Canvas.Has("3    ")==Both && Canvas.Has("Дежурный на связи")==Radio);
            assert(Canvas.Has("Второй катер")==Crew);
            assert(Canvas.Has("два свистка")==bool(Signal==3));
            assert(Canvas.Has("голос Царёва")==bool(Signal==1));
            ++Choices;
            Step(Pick);assert(V.Now==P::Aim);Resume();
            Cast();Step(0,false,true);Draw("КОМУ БРОСИТЬ");Step(Pick);
            Step(0,true);Draw("Мимо");
            for (int I=0;I<4*Hz;++I) {Cast();Step();}
            for (int I=0;I<Hz && !V.Window();++I) {Cast();Step();}
            Cast();assert(V.Window());Step(0,true);
            Talk(P::Pull,15);
            Resume();assert(V.Ready() && V.Pick==Pick);
            Draw("E    Подтвердить");
            assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has(Menu.Label(Pick)));
            assert(Canvas.Has(Pick==1 ? "ошейник":Pick==2 ? "до самого утра":
                              Radio ? "Дежурный осветил":"вместе вернулись"));
            ++Review;++Results;
            Step(0,false,true);assert(V.Now==P::Choice);
        }
        M.Motel={};
    }
    assert(B.Record(1,true) && B.Page==90);
    Canvas.Reset();Canvas.LandingDirection(M,Top,W,H);
    assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    assert(Results==35 && Choices==35 && Review==35 && Window>0 && Loads==177);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Trail,Aim,Window,Review,Loads,Arrows);
}
}

int main()
{
    std::puts("width,height,hz,frames,choices,trail,aim,window,review,loads,arrows");
    for (int Hz:{30,60,120})
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz);
}
