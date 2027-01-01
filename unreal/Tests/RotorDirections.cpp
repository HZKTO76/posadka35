#define P35_ROTOR_DIRECTIONS
#include "DawnDirections.cpp"
#include "RotorReview.h"
#include "RotorHud.inl"

namespace
{
namespace X=PosadkaRotor;
using P=X::Phase;
// Повторяем путь №87 до той же стоянки. Геометрия дороги проверена в RoccoRoad.py.
static_assert(X::Route.back().X==PosadkaRocco::Venue.X && X::Route.back().Y==PosadkaRocco::Venue.Y);
void Direction(int W,int H,int Hz)
{
    APosadkaMode M(1);
    APosadkaHud Canvas(W,H);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Rotor;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Hover=0,Locked=0,Review=0,Arrows=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.RotorDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ВЕРТУШКА"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.RotorDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=RotorReview::Book(1);
    using Hero=PosadkaStory::Hero;
    M.Story.Lead=Hero::Tsarev;
    Canvas.Map(M,W,H);
    assert(Canvas.Messages.size()==1 && Canvas.Has("Поле у стадиона"));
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
    for (int Signal:{1,2,3})
    {
        B=RotorReview::Book(Signal);
        Draw(Signal==1 ? "голос Царёва":Signal==2 ? "после салюта":"два свистка");
        assert(Canvas.Has("940.9 м"));
    }
    C.Location={0.,20000.,0.};Draw("Вернись на маршрут");
    M.Story.Lead=Hero::Utyug;Draw("Tab    Передать руль Царёву");
    C.Speed.X=29.;Draw("Остановись и передай");C.Speed.X=0.;
    C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
    Draw("Tab    Передать руль Царёву");assert(!Canvas.Has("E    "));
    M.Story.Lead=Hero::Tsarev;
    C.Location.Y-=100.*(X::Radius+.001);
    Draw("К воротам");assert(!Canvas.Lines.empty());
    C.Location.Y+=.2;Draw("E    На поле к вертолёту");assert(Canvas.Lines.empty());
    C.Speed.X=29.;Draw("Останови Читырку");C.Speed.X=0.;
    M.bRotorMissing=true;Draw("Проверь модели");M.bRotorMissing=false;
    M.RotorOrder={P::Hover,0,false};Draw("E    Продолжить");
    assert(Canvas.Has("Backspace    Начать заново"));
    M.Story.Lead=Hero::Utyug;
    Draw("Tab    Передать руль Царёву");assert(!Canvas.Has("Продолжить"));
    M.Story.Lead=Hero::Tsarev;
    C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
    M.RotorOrder={};
    const auto Gauge=[&]()
    {
        const auto& K=Canvas.Boxes;
        assert(K.size()==6 && Canvas.Lines.empty());
        for (const auto& R:K) assert(R.Y>H*.6);
        const double Centre=W*.5-4.,Px=380./X::Reach;
        const auto Check=[&](int N,double Pos,double Span)
        {
            const auto& R=K[N];
            assert(std::abs((R.X+R.W*.5-Centre)-Px*Pos)<.001 && std::abs(R.W-Span)<.001);
        };
        Check(2,0.,760.);Check(3,0.,2.*Px*X::Margin);Check(4,V.Offset,4.);
        auto Roll=V;
        for (int I=0;I<8;++I) Roll.Trim(.5,0);
        Check(5,Roll.Offset,10.);
        assert(Canvas.Has("E    Выйти")==V.Locked() && Canvas.Has("С учётом выбега"));
        assert(Canvas.Has("Рано")==(!V.Locked() && V.Hint>0.));
    };
    int Radios=0;
    for (int Plan=1;Plan<=RotorReview::Plans;++Plan)
    {
        B=RotorReview::Book(RotorReview::Signal(Plan));
        M.Motel=RotorReview::Start(Plan);
        for (int Tick=0;Tick<RotorReview::Ticks;Tick+=120/Hz)
        {
            if (V.Ready())
            {
                Draw("Подтвердить");
                assert(V.Pick==RotorReview::Choice(Plan) && V.Smooth==RotorReview::Smooth(Plan));
                assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has(B.OptionsNow().Label(V.Pick)));
                assert(Canvas.Has("ТОЧНО В СТВОРЕ")==V.Smooth && Canvas.Has("завёлся")==(V.Pick==1));
                ++Review;
            }
            else if (V.Now==P::Choice)
            {
                Draw("ВТОРОЙ КАТЕР");
                const auto Menu=B.OptionsNow();
                assert(Menu.Count()==2 && Canvas.Has("пристани"));
                for (int I=1;I<=Menu.Count();++I) assert(Canvas.Has(Menu.Label(I)));
                ++Choices;
            }
            else if (V.Now==P::Hover)
            {
                Draw(V.Locked() ? "Створ удержан":"КУБЕНА");
                Gauge();
                if (V.Locked()) ++Locked;
                ++Hover;
            }
            else
            {
                const auto Cue=V.Say();
                Draw(Cue.Text);
                assert(Canvas.Has(Cue.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                                  Cue.Actor==X::Voice::Utug ? "УТЮГ":"РОМА"));
                if (Cue.Actor==X::Voice::Roma) {assert(Canvas.Has("ПО РАЦИИ"));++Radios;}
                else if (V.Now==P::Entry) assert(Canvas.Has(Cue.Actor==X::Voice::Utug ? "ПО ТЕЛЕФОНУ":"НА ПОЛЕ"));
                else assert(Canvas.Has("В КАБИНЕ"));
                if (V.Now==P::Board && !V.Part())
                    assert(Canvas.Has(V.Signal==1 ? "демки":V.Signal==2 ? "на место":"Свистнул"));
            }
            RotorReview::Next(M.Motel,Plan,Tick,Hz);
        }
        V.Advance(1./Hz,0,false,true);Draw("ВТОРОЙ КАТЕР");assert(V.Now==P::Choice);
    }
    // Ранний вызов, оба края, смена направления и потеря удержания.
    M.Motel=RotorReview::At(1,30.);
    V.Advance(1./Hz,0,true);Draw("Рано");Gauge();
    for (int Digit:{2,1})
    {
        for (int I=0;I<5*Hz;++I) V.Advance(1./Hz,Digit,false);
        assert(V.Edge && std::abs(V.Offset)==X::Reach);
        Draw(Digit==2 ? "Удерживай 1":"Удерживай 2");Gauge();
    }
    for (int I=0;I<3*Hz && V.Offset<-.7;++I) V.Advance(1./Hz,2,false);
    Draw("Отпусти");Gauge();
    for (int I=0;I<2*Hz;++I) V.Advance(1./Hz,0,false);
    Draw("Створ удержан");Gauge();
    V.Advance(1./Hz,1,false);Draw("Отпусти");Gauge();assert(!V.Locked());
    M.Motel={};
    assert(B.Record(1,true) && B.Page==89);
    Canvas.Reset();Canvas.RotorDirection(M,Top,W,H);
    assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    assert(Choices==24*Hz && Hover==84*Hz && Locked>0 && Review==60*Hz && Radios==144*Hz);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Hover,Locked,Review,Radios,Arrows);
}
}

int main()
{
    std::puts("width,height,hz,frames,choices,hover,locked,review,radio,arrows");
    for (int Hz:{30,60,120})
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz);
}
