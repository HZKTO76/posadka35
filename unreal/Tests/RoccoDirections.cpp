#define P35_ROCCO_DIRECTIONS
#include "DawnDirections.cpp"
#include "RoccoReview.h"
#include "RoccoHud.inl"

namespace
{
namespace X=PosadkaRocco;
using P=X::Phase;
// В RoccoRoad.py едем по дугам. Здесь отдельно проверяем саму ломаную
// карты, от стоянки у отеля и углы указателя при боковом сносе на метр.
int RouteSamples(int Hz)
{
    static_assert(X::Route.front().X==PosadkaGrace::Venue.X && X::Route.front().Y==PosadkaGrace::Venue.Y);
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
        const int Steps=int(std::ceil(Hz*Len/(50./3.6)));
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
    auto& V=M.Motel.Rocco;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Window=0,Hits=0,Review=0,Arrows=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.RoccoDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("РОККО, КО МНЕ"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.RoccoDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=RoccoReview::Book(1);
    using Hero=PosadkaStory::Hero;
    M.Story.Lead=Hero::Utyug;
    Canvas.Map(M,W,H);
    assert(Canvas.Messages.size()==1 && Canvas.Has("Показ у стадиона"));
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
    C.Location={100.*X::Start.X,100.*X::Start.Y,0.};
    for (int Keys:{1,2,3})
    {
        B=RoccoReview::Book(Keys+4);
        Draw(Keys==1 ? "вернул Утюгу Читырку":Keys==2 ? "Ключи остались":"за Утюгом");
        assert(Canvas.Has("940.9 м") && Canvas.Has("два свистка"));
    }
    C.Location={0.,20000.,0.};Draw("Вернись на маршрут");
    M.Story.Lead=Hero::Tsarev;Draw("Tab    Передать руль Утюгу");
    C.Speed.X=29.;Draw("Остановись и передай");C.Speed.X=0.;
    C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
    Draw("Tab    Передать руль Утюгу");assert(!Canvas.Has("E    "));
    M.Story.Lead=Hero::Utyug;
    C.Location.Y-=100.*(X::Radius+.001);
    Draw("К воротам");assert(!Canvas.Lines.empty());
    C.Location.Y+=.2;Draw("E    Подойти к Рокко");assert(Canvas.Lines.empty());
    C.Speed.X=29.;Draw("Останови Читырку");C.Speed.X=0.;
    M.bRoccoMissing=true;Draw("Проверь модели");M.bRoccoMissing=false;
    M.RoccoOrder={P::Listen,3,false};Draw("E    Продолжить");
    assert(Canvas.Has("Backspace    Начать заново"));
    M.Story.Lead=Hero::Tsarev;
    Draw("Tab    Передать руль Утюгу");assert(!Canvas.Has("Продолжить"));
    M.Story.Lead=Hero::Utyug;
    C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
    M.RoccoOrder={};
    int Pairs=0;
    for (int Plan=1;Plan<=RoccoReview::Plans;++Plan)
    {
        B=RoccoReview::Book(RoccoReview::Signal(Plan));
        M.Motel=RoccoReview::Start(Plan);
        for (int Tick=0;Tick<RoccoReview::Ticks;Tick+=120/Hz)
        {
            if (V.Ready())
            {
                Draw("Подтвердить");
                assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has(B.OptionsNow().Label(V.Result())));
                assert(Canvas.Has("У ВЫХОДА")==!V.Matched);
                assert(V.Result()==(RoccoReview::Hit(Plan) ? RoccoReview::Choice(Plan):2));
                ++Review;
            }
            else if (V.Now==P::Choice)
            {
                Draw("КАК УВЕСТИ РОККО");
                const auto Menu=B.OptionsNow();
                for (int I=1;I<=Menu.Count();++I) assert(Canvas.Has(Menu.Label(I)));
                assert(Canvas.Has("Два свистка")==B.RoofSignal && Canvas.Has("3    ")==B.RoofSignal);
                ++Choices;
            }
            else if (V.Now==P::Listen)
            {
                if (V.Matched)
                {
                    Draw(V.Pair() ? "оба свистка":V.Pick==1 ? "узнал голос":"Поводок пристёгнут");
                    ++Hits;
                }
                else if (V.Failed()) Draw("Tab    Попробовать");
                else if (V.Window())
                {
                    Draw(V.Pair() ? V.Again() ? "E    Второй":"E    Первый":
                         V.Pick==1 ? "E    Останови плёнку":"E    Пристегни");
                    ++Window;
                }
                else Draw(V.Pair() ? V.Again() ? "на второй метке":"На каждой" : "на жёлтой метке");
                const auto& K=Canvas.Boxes;
                const auto At=[&](double T){return (W-788.)*.5+770.*T/X::ListenSeconds;};
                const auto Range=[&](int I,double Start,double End)
                {
                    assert(std::abs(K[I].X-At(Start))<.001 && std::abs(K[I].X+K[I].W-At(End))<.001);
                };
                Range(3,2.2,3.);
                if (V.Pair())
                {
                    Range(V.Hit>=0. ? 5:4,3.3,4.1);
                    assert(Canvas.Has(V.Again() ? "2 / 2":"1 / 2"));
                    ++Pairs;
                }
                if (V.Hit>=0.) assert(std::abs(K[4].X+3.-At(V.Hit))<.001);
                if (V.Second>=0.) assert(std::abs(K[6].X+3.-At(V.Second))<.001);
                const double Mark=V.Matched ? V.Pair() ? V.Second:V.Hit:V.T;
                assert(std::abs(K.back().X+1.-At(Mark))<.001);
            }
            else
            {
                const auto Cue=V.Say();
                Draw(Cue.Text);
                assert(Canvas.Has(Cue.Actor==X::Voice::Utug ? "УТЮГ":Cue.Actor==X::Voice::Roma ? "РОМА":"ЦАРЁВ"));
                assert(Canvas.Has("СТАРОЕ ДЕМО")==std::string_view(Cue.Id).ends_with("_demo"));
            }
            RoccoReview::Next(M.Motel,Plan,Tick,Hz);
        }
        assert(V.Ready() && V.Matched==RoccoReview::Hit(Plan));
        V.Advance(1./Hz,0,false,true);Draw("КАК УВЕСТИ РОККО");
        assert(!V.Matched && !V.Pick && !Canvas.Has("Подтвердить"));
    }
    // Промах на второй метке не должен оставить первый свисток при повторе.
    B=RoccoReview::Book(5);M.Motel=RoccoReview::At(9,23.);
    V.Advance(1./Hz,0,true);Draw("Рано");
    V.Advance(3.1,0,false);Draw("ПОВТОР");
    for (int Try:{0,1})
    {
        while (V.T<2.4) V.Advance(1./Hz,0,false);
        V.Advance(1./Hz,0,true);Draw("на второй метке");
        while (V.T<3.05) V.Advance(1./Hz,0,false);
        V.Advance(1./Hz,0,true);Draw(Try ? "побежал к выходу":"Tab    Попробовать");
        assert(Canvas.Has("ВТОРАЯ ПОПЫТКА")==bool(Try));
        V.Advance(1./Hz,0,false,true);
        assert(V.Retried && V.Failed()==bool(Try) && V.Again()==bool(Try));
    }
    M.Motel={};
    assert(B.Record(1,true) && B.Page==88);
    Canvas.Reset();Canvas.RoccoDirection(M,Top,W,H);
    assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    assert(Choices==60*Hz && Review==60*Hz && Window>0 && Hits>0 && Pairs==36*Hz);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Window,Hits,Review,Pairs,Samples,Arrows);
}
}

int main()
{
    std::puts("width,height,hz,frames,choices,window,matched,review,whistle_frames,route_samples,arrows");
    for (int Hz:{30,60,120})
    {
        const int Samples=RouteSamples(Hz);
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz,Samples);
    }
}
