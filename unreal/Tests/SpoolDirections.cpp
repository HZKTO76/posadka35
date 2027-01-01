#define P35_SPOOL_DIRECTIONS
#include "DawnDirections.cpp"
#include "SpoolReview.h"
#include "SpoolHud.inl"

// От точки остановки в №77 с прежним курсом до студии №51.
// У перекрёстка проверяем обе половины разворота и боковой снос на метр.
static int StudioTrip(int Hz)
{
    namespace X=PosadkaSpool;
    static_assert(X::Route.front().X==PosadkaLot::Venue.X && X::Route.front().Y==PosadkaLot::Venue.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y);
    int Count=0,Entries=0;
    double Metres=0.,Remaining=1.e6,Worst=0.;
    bool WasNear=false;
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto A=X::Route[I-1],B=X::Route[I];
        const double DX=B.X-A.X,DY=B.Y-A.Y,Len=std::hypot(DX,DY);
        assert(Len>0.);
        const double FX=DX/Len,FY=DY/Len;
        const int Steps=int(std::ceil(Hz*Len/(I<=10 ? 4.:50./3.6)));
        for (int J=0;J<Steps;++J)
        {
            const double U=double(J)/Steps;
            const auto X0=A.X+U*DX,Y0=A.Y+U*DY;
            const bool NearGoal=X::Distance(X0,Y0)<=X::Radius;
            if (NearGoal!=WasNear) {++Entries;WasNear=NearGoal;}
            for (const double Side:{0.,-1.,1.})
            {
                const double Px=X0-Side*FY,Py=Y0+Side*FX;
                const auto G=X::Guide(Px,Py,FX,FY);
                assert(std::isfinite(G.Metres) && std::isfinite(G.Angle));
                if (Side==0.)
                {
                    assert(G.Metres<=Remaining+.001);
                    Remaining=G.Metres;
                }
                if (X::Distance(Px,Py)>X::Radius)
                {
                    assert(G.OnRoute && std::abs(G.Angle)<std::numbers::pi/2.);
                    Worst=std::max(Worst,std::abs(G.Angle));
                }
            }
            ++Count;
        }
        Metres+=Len;
    }
    const auto Start=X::Route.front();
    assert(Entries==1 && WasNear && Remaining<X::Radius);
    assert(std::abs(X::Guide(Start.X,Start.Y).Metres-Metres)<.001);
    assert(!X::Guide(Start.X+30.,Start.Y).OnRoute);
    assert(X::Guide(X::Venue.X,X::Venue.Y).Metres==0.);
    std::fprintf(stderr,"Spool: %d Hz, %.3f m, %d positions, worst %.3f rad\n",Hz,Metres,Count,Worst);
    return Count;
}

int main()
{
    namespace X=PosadkaSpool;
    using P=X::Phase;
    std::puts("width,height,hz,route_samples,frames,window_frames,caught_frames,late_frames,choices,review");
    for (int Hz:{30,60,120})
    {
        const int Samples=StudioTrip(Hz);
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
        {
            APosadkaMode M(1);
            APosadkaHud Canvas(W,H);
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Spool;
            auto& C=M.Auto;
            const float Top=Hz==120 ? 176.f:145.f;
            if (Hz==120) M.ChapterWarning="Журнал недоступен";
            int Frames=0,Prompt=0,Caught=0,Late=0,Choices=0,Review=0;
            const auto Draw=[&](const char* Expected)
            {
                Canvas.Reset();Canvas.SpoolDirection(M,V.Active() ? 0.f:Top,W,H);
                if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
                assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
                assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
                if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ПОСЛЕДНИЙ ДУБЛЬ"));
                else assert(Canvas.Has("Backspace") && Canvas.Has("R    С начала"));
                ++Frames;
            };
            Canvas.SpoolDirection(M,Top,W,H);assert(Canvas.Messages.empty());
            B=SpoolReview::Book(true,false);
            Canvas.Map(M,W,H);
            assert(Canvas.Messages.size()==1 && Canvas.Has("Студия в ДК"));
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
            assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
            M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
            M.Story.Lead=PosadkaStory::Hero::Tsarev;Draw("Утюгу");M.Story.Lead=PosadkaStory::Hero::Utyug;
            M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
            M.Car=nullptr;Draw("В гараже");M.Car=&C;
            C.Overturned=true;Draw("колёса");C.Overturned=false;
            M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
            C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
            Draw("Карта");assert(Canvas.Lines.size()==3 && Canvas.Has("считалку"));
            C.Location.X+=3000.;Draw("на маршрут");
            C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
            C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
            Draw("Войти");assert(Canvas.Lines.empty());
            M.SpoolOrder.Entered=true;Draw("Вернуться");M.SpoolOrder={};
            M.bSpoolMissing=true;Draw("Проверь");M.bSpoolMissing=false;
            for (bool Recorded:{false,true}) for (bool Engineer:{false,true})
            for (bool Hit:{false,true}) for (int Pick=1;Pick<=2+Engineer;++Pick)
            {
                B=SpoolReview::Book(Recorded,Engineer);
                V.Begin(B,{});
                int Time=0;
                for (int I=0;!V.Ready();++I)
                {
                    assert(I<40*Hz);
                    int Digit=0;
                    bool E=false;
                    if (V.Now==P::Choice)
                    {
                        Draw("ГДЕ ИСКАТЬ");
                        assert(Canvas.Has("кассету") && Canvas.Has("Позвонить Дюше"));
                        assert(Canvas.Has("звукачом")==Engineer);
                        Digit=Pick;++Choices;
                    }
                    else if (V.Now==P::Listen)
                    {
                        if (V.Window()) {Draw("Поставить метку");++Prompt;}
                        else if (V.Caught) {Draw("Метка стоит");++Caught;}
                        else if (Time>=22*Hz/10) {Draw("заглушил");++Late;}
                        else Draw(V.Early>0. ? "Рано":"колёса стихнут");
                        assert(Canvas.Boxes.size()==(V.Caught ? 7u:6u));
                        E=Time==Hz || (Hit && Time==22*Hz/10-1);
                        ++Time;
                    }
                    else
                    {
                        const auto Word=V.Say();
                        Draw(Word.Text);
                        if (Word.Actor==X::Voice::Anton) assert(Canvas.Has(Pick==3 ? "Левый канал":"Сторона Б"));
                        if (Word.Actor==X::Voice::Engineer || Word.Actor==X::Voice::Dyusha)
                            assert(Canvas.Has("Громкая связь"));
                    }
                    V.Advance(1.f/Hz,Digit,E);
                }
                assert(V.Caught==Hit && V.Pick==Pick);
                Draw(Hit ? "врача заранее":"прослушать заново");++Review;
                V.Advance(1.f/Hz,0,false,true);
                Draw("ГДЕ ИСКАТЬ");assert(!V.Caught && !V.Pick);
            }
            // Потерянная при задержке пауза переигрывается один раз.
            V.Advance(1.f/Hz,1,false);
            while (V.Now==P::Source) V.Advance(1.f/Hz,0,false);
            V.Advance(2.5,0,false);Draw("ПОВТОР");
            assert(V.Now==P::Listen && V.Repeated && !V.Window() && !V.Caught);
            V.Advance(1.5,0,false);Draw("Поставить метку");
            assert(V.Window());V.Advance(1.f/Hz,0,true);Draw("Метка стоит");
            assert(Choices==20 && Review==20 && Prompt==20*7*Hz/10 && Caught==10*18*Hz/10 && Late==Caught);
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Samples,Frames,Prompt,Caught,Late,Choices,Review);
        }
    }
}
