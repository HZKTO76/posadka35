#define P35_GRACE_DIRECTIONS
#include "DawnDirections.cpp"
#include "GraceReview.h"
#include "GraceHud.inl"

namespace
{
namespace X=PosadkaGrace;
using P=X::Phase;
// В GraceRoad.py едем по дугам. Здесь отдельно проверяем саму ломаную
// карты, включая выезд задним ходом, и углы указателя при боковом сносе на метр.
int RouteSamples(int Hz)
{
    static_assert(X::Route.front().X==PosadkaWharf::Venue.X && X::Route.front().Y==PosadkaWharf::Venue.Y);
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
        const int Steps=int(std::ceil(Hz*Len/(I<=21 ? 1.65:50./3.6)));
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
                if (I>=22 && X::Distance(Px,Py)>X::Radius)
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
    auto& V=M.Motel.Grace;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Window=0,Hits=0,Review=0,Arrows=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.GraceDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("БАРСКАЯ МИЛОСТЬ"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.GraceDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=GraceReview::Book(0);
    Canvas.Map(M,W,H);
    assert(Canvas.Messages.size()==1 && Canvas.Has("Башня у «Севера»"));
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
        Draw("На Советскую");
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
    C.Forward={-.388057,-.921635,0.};Draw("Сдай назад");
    assert(Canvas.Has("5.4 м") && Canvas.Has("сзади"));
    C.Forward={1.,0.,0.};Draw("На Советскую");
    // Встречная полоса, отклонение от маршрута и стоянка у отеля без подсказки.
    C.Location={-37500.,-31590.,0.};
    C.Speed.X=50./.036;Draw("Сбавь до 22");
    C.Speed.X=22./.036;Draw("До 22");
    C.Forward.X=-1.;Draw("На Советскую");assert(!Canvas.Has("Стык"));
    C.Forward.X=1.;C.Location.Y+=1000.;Draw("БАРСКАЯ");assert(!Canvas.Has("Стык"));
    C.Speed.X=0.;C.Location={-30900.,-31160.,0.};Draw("На Советскую");
    assert(!Canvas.Has("Стык"));
    B=GraceReview::Book(1);
    C.Location={100.*(X::Venue.X-30.),100.*X::Venue.Y,0.};
    Draw("Вернись на маршрут");assert(Canvas.Has("записал признание") && Canvas.Has("30.0 м"));
    C.Location.X=100.*(X::Venue.X-X::Radius-.001);
    Draw("На Советскую");
    C.Location.X+=.2;
    M.Story.Lead=PosadkaStory::Hero::Utyug;
    Draw("Tab    Передать руль Царёву");assert(Canvas.Lines.empty());
    C.Speed.X=29.;Draw("Остановись");C.Speed.X=0.;
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.Location.X=100.*X::Venue.X;
    B=GraceReview::Book(2);
    Draw("Подняться в пентхаус");assert(Canvas.Has("Дежурный") && Canvas.Has("0.0 м"));
    M.bGraceMissing=true;Draw("Проверь");M.bGraceMissing=false;
    M.GraceOrder={true,true,false,2};
    Draw("Продолжить");assert(Canvas.Has("Лента пустая") && Canvas.Has("Начать заново"));
    C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
    M.GraceOrder.Matched=true;Draw("голос Гоши");
    M.GraceOrder={};
    for (int Plan=1;Plan<=GraceReview::Plans;++Plan)
    {
        B=GraceReview::Book(GraceReview::Signal(Plan));
        M.Motel=GraceReview::Start(Plan);
        for (int Tick=0;Tick<GraceReview::Ticks;Tick+=120/Hz)
        {
            assert(M.Story.Lead==PosadkaStory::Hero::Tsarev);
            assert(V.Signal==int(B.First(84))+2*int(B.PortWitness));
            if (V.Ready())
            {
                Draw("Подтвердить");
                assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has("розыск с обоих"));
                assert(Canvas.Has("предупреди")==GraceReview::Hit(Plan));
                ++Review;
            }
            else if (V.Now==P::Choice)
            {
                Draw("КАК ПРОВЕРИТЬ ГОШУ");
                const auto Menu=B.OptionsNow();
                assert(Menu.Count()==2 && Canvas.Has(Menu.Label(1)) && Canvas.Has(Menu.Label(2)));
                ++Choices;
            }
            else if (V.Now==P::Listen)
            {
                if (V.Matched) {Draw("Слушай, Утюг");++Hits;}
                else if (V.Window()) {Draw("Стоп!");++Window;}
                else if (V.CanRetry()) Draw("Перемотать");
                else Draw("жёлтая метка");
                const auto At=[&](double T){return (W-788.)*.5+766.*T/5.4;};
                const auto& K=Canvas.Boxes;
                const double First=V.Pick==1 ? 3.55:3.10;
                assert(K.size()==(V.Hit>=0. ? 7u:6u));
                assert(std::abs(K[3].X-At(First))<.001 && std::abs(K[3].X+K[3].W-At(First+.5))<.001);
                assert(std::abs(K.back().X+1.-At(V.Hit>=0. ? V.Hit:V.T))<.001);
                if (V.Hit>=0.) assert(std::abs(K[5].X+3.-At(V.Hit))<.001);
            }
            else
            {
                Draw(V.Say().Text);
                assert(Canvas.Has(V.Say().Actor==X::Voice::Gosha ? "ГОША":
                                  V.Say().Actor==X::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
                assert(Canvas.Has("ЗАПИСЬ НА ЛЕНТЕ")==(V.Now==P::After && V.Matched && !V.Part()));
            }
            GraceReview::Next(M.Motel,Plan,Tick,Hz);
        }
        assert(V.Ready());
        V.Advance(1./Hz,0,false,true);
        Draw("КАК ПРОВЕРИТЬ ГОШУ");
        assert(!Canvas.Has("Подтвердить") && !V.Matched);
    }
    // Длинный кадр и раннее нажатие не расходуют перемотку.
    for (int Plan:{1,9})
    {
        B=GraceReview::Book(GraceReview::Signal(Plan));
        M.Motel=GraceReview::At(Plan,34.);
        V.Advance(1./Hz,0,true);Draw("Рано");
        V.Advance(4.,0,false);Draw("ПОВТОР");
        for (int Try:{0,1})
        {
            for (int I=0;I<3*Hz;++I) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);
            Draw(!Try ? "Перемотать":"только шум");
            assert(Canvas.Has("ВТОРАЯ ПОПЫТКА")==bool(Try));
            assert(V.Hit>=0. && !V.Matched);
            V.Advance(1./Hz,0,false,true);
            assert(V.Retried && (V.Hit<0.)==!Try);
        }
    }
    M.Motel={};
    assert(B.Record(1,true) && B.Page==86);
    Canvas.Reset();Canvas.GraceDirection(M,Top,W,H);
    assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    assert(Review==48*Hz && Choices==48*Hz && Window>0 && Hits>0 && Arrows>0);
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
