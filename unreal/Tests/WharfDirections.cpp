#define P35_WHARF_DIRECTIONS
#include "DawnDirections.cpp"
#include "WharfReview.h"
#include "WharfHud.inl"

namespace
{
namespace X=PosadkaWharf;
using P=X::Phase;
// В WharfRoad.py едем по дугам. Здесь отдельно проверяем саму ломаную
// карты, включая разворот, и углы указателя при боковом сносе на метр.
int RouteSamples(int Hz)
{
    static_assert(X::Route.front().X==PosadkaLine::Venue.X && X::Route.front().Y==PosadkaLine::Venue.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y);
    int Count=0,Entries=0;
    bool Park=false;
    double Left=1.e6,Travel=0.;
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto A=X::Route[I-1],B=X::Route[I];
        const double DX=B.X-A.X,DY=B.Y-A.Y,Len=std::hypot(DX,DY);
        assert(Len>0.);
        Travel+=Len;
        const double FX=DX/Len,FY=DY/Len;
        const int Steps=int(std::ceil(Hz*Len/(I<=6 ? 4.:50./3.6)));
        for (int J=0;J<Steps;++J)
        {
            const double U=double(J)/Steps,X0=A.X+U*DX,Y0=A.Y+U*DY;
            const bool Inside=X::Distance(X0,Y0)<=X::Radius;
            if (Inside!=Park) {++Entries;Park=Inside;}
            for (double S:{-1.,0.,1.})
            {
                const double Px=X0-FY*S,Py=Y0+FX*S;
                const auto G=X::Guide(Px,Py,FX,FY);
                assert(std::isfinite(G.Metres) && std::isfinite(G.Angle));
                if (S==0.) {assert(G.Metres<=Left+.001);Left=G.Metres;}
                if (X::Distance(Px,Py)>X::Radius)
                    assert(G.OnRoute && std::abs(G.Angle)<std::numbers::pi/2.);
            }
            ++Count;
        }
    }
    const auto A=X::Route.front();
    assert(Entries==1 && Park && Left<X::Radius);
    assert(std::abs(X::Guide(A.X,A.Y).Metres-Travel)<.001);
    assert(X::Guide(X::Venue.X,X::Venue.Y).Metres==0.);
    return Count;
}

void Direction(int W,int H,int Hz,int Samples)
{
    APosadkaMode M(1);
    APosadkaHud Canvas(W,H);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Wharf;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Window=0,Hits=0,Review=0,Arrows=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.WharfDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЧУЖАЯ БРОНЗА"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.WharfDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=WharfReview::Book(false,false,1);
    Canvas.Map(M,W,H);
    assert(Canvas.Messages.size()==1 && Canvas.Has("Судоходство"));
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
        Draw("Дорога к Кубене");
        assert(Canvas.Has("Tab") && Canvas.Lines.size()==3);
        const FVector2D Base(480.,Top+65.),F(std::sin(G.Angle),-std::cos(G.Angle)),N(-F.Y,F.X);
        assert(Near(Canvas.Lines[0].A,Base-F*12.) && Near(Canvas.Lines[0].B,Base+F*14.));
        for (int J=1;J<=2;++J)
        {
            assert(Near(Canvas.Lines[J].A,Canvas.Lines[0].B));
            assert(Near(Canvas.Lines[J].B,Base+F*3.+N*(J==1 ? -7.:7.)));
        }
        ++Arrows;
    }
    B=WharfReview::Book(true,false,1);
    C.Location={100.*(X::Venue.X-30.),100.*X::Venue.Y,0.};
    Draw("Вернись на маршрут");assert(Canvas.Has("оттиск") && Canvas.Has("30.0 м"));
    C.Location.X+=3000.;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    for (auto Lead:{PosadkaStory::Hero::Tsarev,PosadkaStory::Hero::Utyug})
    {
        M.Story.Lead=Lead;
        Draw("Войти вдвоём");assert(Canvas.Lines.empty() && Canvas.Has("перстне"));
    }
    M.bWharfMissing=true;Draw("Проверь");M.bWharfMissing=false;
    M.WharfOrder={true,true,false,true,2};
    Draw("Продолжить");assert(Canvas.Has("Гоша вышел") && Canvas.Has("Начать заново"));
    C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
    M.WharfOrder={};
    for (int Plan=1;Plan<=WharfReview::Plans;++Plan)
    {
        B=WharfReview::Book(WharfReview::Tape(Plan),WharfReview::Sample(Plan),WharfReview::Road(Plan));
        M.Motel=WharfReview::Start(Plan);
        for (int Tick=0;Tick<WharfReview::Ticks;Tick+=120/Hz)
        {
            if (V.Ready())
            {
                Draw("Подтвердить");
                assert(Canvas.Has(V.Pick==1 ? "ПТИЦА":V.Pick==2 ? "НА ОКЛИК":"СОВПАЛИ"));
                assert(Canvas.Has(V.Matched ? "Диск у Царёва":V.Passed ? "Утюг вступил в разговор. Диск на виду":"Царёв заговорил сам. Диск на виду"));
                assert(Canvas.Has("Изменить выбор") && Canvas.Has("украл у Гоши"));
                ++Review;
            }
            else if (V.Now==P::Choice)
            {
                Draw("КАК ПРОВЕРИТЬ БАТЮ");
                const auto Menu=B.OptionsNow();
                for (int J=1;J<=Menu.Count();++J) assert(Canvas.Has(Menu.Label(J)));
                assert(Canvas.Has("3    ")==V.Tape);++Choices;
            }
            else if (V.Now==P::Listen)
            {
                if (V.Matched) {Draw("Диск у Царёва");++Hits;}
                else if (V.Window()) {Draw("Подтяни диск");++Window;}
                else Draw(V.T+1.e-6>=X::Take::Last ? "Поздно":V.Passed ? "Когда Гоша":"Передать слово");
                assert(Canvas.Boxes.size()==(V.Matched ? 7u:6u));
                const auto& Zone=Canvas.Boxes[3];
                const auto& Cursor=Canvas.Boxes.back();
                const double Pixels=766./X::ListenSeconds;
                assert(std::abs(Zone.W-Pixels*(X::Take::Last-X::Take::First))<.001);
                assert(std::abs(Cursor.X+1.-Canvas.Boxes[2].X-Pixels*V.T)<.001);
                if (V.Matched) assert(std::abs(Canvas.Boxes[5].X+3.-Canvas.Boxes[2].X-Pixels*V.Hit)<.001);
            }
            else
            {
                const auto Q=V.Say();
                Draw(Q.Text);
                assert(Canvas.Has(Q.Actor==X::Voice::Gosha ? "ГОША":Q.Actor==X::Voice::Batya ? "БАТЯ":
                           Q.Actor==X::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
                assert(Canvas.Has(Q.Actor==X::Voice::Gosha ? "В ДВЕРЯХ":Q.Actor==X::Voice::Batya ?
                    "ЗА СТЕКЛОМ":"ДОМ СУДОХОДСТВА"));
            }
            WharfReview::Next(M.Motel,Plan,Tick,Hz);
        }
        assert(V.Ready() && V.Passed==WharfReview::Pass(Plan) && V.Matched==WharfReview::Hit(Plan));
        V.Advance(1./Hz,0,false,true);Draw("КАК ПРОВЕРИТЬ БАТЮ");
        assert(!V.Pick && !V.Matched && !V.Passed);
    }
    assert(Review==36*Hz && Choices==36*Hz && Window>0 && Hits>0);
    V.Cut(P::Listen);
    V.Advance(4.,0,false);Draw("ПОВТОР");
    V.Advance(.1,0,false,true);V.Advance(.05,0,true);Draw("Рано");
    V.Advance(2.1,0,false);Draw("Подтяни диск");
    V.Advance(.03,0,true);Draw("Диск у Царёва");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Samples,Arrows,Frames,Choices,Window,Hits,Review);
}
}
int main()
{
    std::puts("width,height,hz,route_samples,arrows,frames,choices,window,matched,review");
    for (int Hz:{30,60,120})
    {
        const int Samples=RouteSamples(Hz);
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz,Samples);
    }
}
