#define P35_REEL_DIRECTIONS
#include "DawnDirections.cpp"
#include "ReelReview.h"
#include "PosadkaReelProps.h"
#include "ReelHud.inl"

// От остановки у седьмой будки до стоянки у ДК.
// У перекрёстка проверяем обе половины разворота и боковой снос на метр.
static int ReelTrip(int Hz)
{
    namespace X=PosadkaReel;
    static_assert(X::Route.front().X==PosadkaHalt::Venue.X && X::Route.front().Y==PosadkaHalt::Venue.Y);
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
        const int Steps=int(std::ceil(Hz*Len/(I<=5 ? 4.:50./3.6)));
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
    std::fprintf(stderr,"Reel: %d Hz, %.3f m, %d positions, worst %.3f rad\n",Hz,Metres,Count,Worst);
    return Count;
}

int main()
{
    namespace X=PosadkaReel;
    using P=X::Phase;
    using Hero=PosadkaStory::Hero;
    std::puts("width,height,hz,route_samples,frames,seat_window,flash_window,caught_frames,shot_frames,choices,review");
    for (int Hz:{30,60,120})
    {
        const int Samples=ReelTrip(Hz);
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
        {
            APosadkaMode M(1);
            APosadkaHud Canvas(W,H);
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Reel;
            auto& C=M.Auto;
            auto& O=M.ReelOrder;
            const float Top=Hz==120 ? 176.f:145.f;
            if (Hz==120) M.ChapterWarning="Журнал недоступен";
            int Frames=0,Seat=0,Flash=0,Caught=0,Shot=0,Choices=0,Review=0;
            const auto Draw=[&](const char* Expected)
            {
                Canvas.Reset();Canvas.ReelDirection(M,V.Active() ? 0.f:Top,W,H);
                ++Frames;
                if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
                assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
                assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
                if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("МЕСТО НОМЕР ДВА"));
                else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
            };

            Canvas.ReelDirection(M,Top,W,H);assert(Canvas.Messages.empty());
            B=ReelReview::Book(true);
            Canvas.Map(M,W,H);
            assert(Canvas.Messages.size()==1 && Canvas.Has("Зал ДК"));
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
            assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
            M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
            M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
            M.Car=nullptr;Draw("В гараже");M.Car=&C;
            M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
            C.Overturned=true;Draw("колёса");C.Overturned=false;
            M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
            C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
            C.Forward={-.09444,.99553,0.};
            M.Story.Lead=Hero::Utyug;
            Draw("Tab    Передать руль Царёву");
            C.Speed.X=29.;Draw("Остановись");C.Speed.X=0.;
            M.Story.Lead=Hero::Tsarev;
            Draw("Развернись");assert(Canvas.Has("пустят двоих") && Canvas.Has("Карта") && Canvas.Lines.size()==3);
            B=ReelReview::Book(false);
            C.Location.X+=3000.;Draw("на маршрут");assert(!Canvas.Has("пустят двоих"));
            C.Location={100.*X::Venue.X,100.*(X::Venue.Y+10.),0.};
            Draw("вдоль бордюра");
            C.Location.Y-=1000.;
            C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
            M.Story.Lead=Hero::Utyug;
            Draw("Tab    Передать");assert(!Canvas.Has("Войти"));
            M.Story.Lead=Hero::Tsarev;
            Draw("Войти");assert(Canvas.Lines.empty() && !Canvas.Has("Начать заново"));
            M.bReelMissing=true;Draw("Проверь");M.bReelMissing=false;
            O={true,false,0};Draw("Продолжить");assert(Canvas.Has("Начать заново"));
            C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
            O={};

            // Два окна одинаковой длины с разными моментами начала. В каждом
            // нажимаем рано, затем по плану попадаем на последнем кадре или ждём.
            for (int Plan=1;Plan<=ReelReview::Plans;++Plan)
            {
                const int Pick=ReelReview::Choice(Plan);
                const bool Hit=ReelReview::Hit(Plan),Photo=ReelReview::Photo(Plan);
                B=ReelReview::Book(ReelReview::Stub(Plan));
                M.Motel=ReelReview::Start(Plan);
                int SearchFrames=0,FlashFrames=0;
                for (int I=0;!V.Ready();++I)
                {
                    assert(I<ReelReview::Length*Hz);
                    int Digit=0;
                    bool E=false;
                    if (V.Now==P::Choice)
                    {
                        Draw("У КОГО ОСТАНЕТСЯ ДИСК");
                        const auto Menu=B.OptionsNow();
                        for (int J=1;J<=Menu.Count();++J) assert(Canvas.Has(Menu.Label(J)));
                        assert(Canvas.Has("3    ")==V.Stub && V.Stub==B.SteadyLift);
                        Digit=Pick;++Choices;
                    }
                    else if (V.Now==P::Search || V.Now==P::Flash)
                    {
                        const bool Find=V.Now==P::Search,Taken=Find ? V.Caught:V.Shot;
                        const int Start=Find ? Hz:6*Hz/5,Stop=Start+4*Hz/5;
                        int& Frame=Find ? SearchFrames:FlashFrames;
                        const bool Window=Frame>=Start && Frame<Stop;
                        assert(V.Window()==Window);
                        if (Window)
                        {
                            Draw(Find ? "E    Достать диск":"E    Снять приказ");
                            ++(Find ? Seat:Flash);
                        }
                        else if (Taken)
                        {
                            Draw(Find ? "конверт целы":"Приказ снят");
                            ++(Find ? Caught:Shot);
                        }
                        else if (Frame>=Stop) Draw(Find ? "подхватил":"только сводка");
                        else Draw(V.Early>0. ? "Рано":Find ? "лоток выдвинется":"виде приказа");
                        assert(Canvas.Boxes.size()==(Taken ? 7u:6u));
                        const auto& Marker=Canvas.Boxes.back();
                        const auto& Zone=Canvas.Boxes[3];
                        assert(std::abs(Marker.X+1.-Canvas.Boxes[2].X-766.*V.T/3.6)<.001);
                        assert(std::abs(Zone.W-766.*.8/3.6)<.001);
                        E=Frame==Hz/2 || ((Find ? Hit:Photo) && Frame==Stop-1);
                        ++Frame;
                    }
                    else
                    {
                        const auto Word=V.Say();
                        Draw(Word.Text);
                        const bool Booth=Pick==3 && ((V.Now==P::Source && V.Part()>0) || V.Now==P::After);
                        assert(Canvas.Has("АППАРАТНАЯ")==Booth);
                        assert(Canvas.Has(Word.Actor==X::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
                    }
                    V.Advance(1.f/Hz,Digit,E);
                }
                assert(V.Caught==Hit && V.Shot==Photo && V.Pick==Pick && SearchFrames==36*Hz/10 && FlashFrames==SearchFrames);
                Draw(Photo ? "В №81 известен пост":"только сводка");++Review;
                assert(Canvas.Has("Подтвердить") && Canvas.Has("Tab"));
                assert(Canvas.Has(Hit ? "Уходите вместе":"На обрывке"));
                assert(Canvas.Has(Pick==1 ? "В ФУТЛЯРЕ":Pick==2 ? "У ЦАРЁВА":"АППАРАТНАЯ"));
                V.Advance(1.f/Hz,0,false,true);
                Draw("У КОГО ОСТАНЕТСЯ ДИСК");
                assert(!V.Pick && !V.Shot && V.Caught==Hit);
            }
            // Защитный повтор при потере половины окна. Вторая попытка
            // не должна ни сбросить диск, ни повторно использовать его маркер.
            M.Motel=ReelReview::Start(1);
            while (V.Now==P::Entry) V.Advance(1.f/Hz,0,false);
            V.Advance(2.,0,false);Draw("ПОВТОР");assert(!V.Window());
            V.Advance(1.,0,false);Draw("Достать диск");
            V.Advance(1.f/Hz,0,true);Draw("конверт целы");
            while (V.Now!=P::Flash) V.Advance(1.f/Hz,1,false);
            V.Advance(2.,0,false);Draw("ПОВТОР");assert(!V.Window() && V.Caught);
            V.Advance(1.2,0,false);Draw("Снять приказ");assert(Canvas.Boxes.size()==6);
            V.Advance(1.f/Hz,0,true);Draw("Приказ снят");assert(Canvas.Boxes.size()==7);
            assert(Choices==12 && Review==12 && Seat==12*4*Hz/5 && Flash==Seat);
            assert(Caught==6*18*Hz/10 && Shot==6*16*Hz/10);
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Samples,Frames,Seat,Flash,Caught,Shot,Choices,Review);
        }
    }
}
