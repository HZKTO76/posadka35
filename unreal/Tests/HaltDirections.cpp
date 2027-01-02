#define P35_HALT_DIRECTIONS
#include "DawnDirections.cpp"
#include "HaltReview.h"
#include "PosadkaHaltSound.h"
#include "HaltHud.inl"

// От точки остановки у ДК после №78 до обочины за переездом.
// У перекрёстка проверяем обе половины разворота и боковой снос на метр.
static int HaltTrip(int Hz)
{
    namespace X=PosadkaHalt;
    static_assert(X::Route.front().X==PosadkaSpool::Venue.X && X::Route.front().Y==PosadkaSpool::Venue.Y);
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
    std::fprintf(stderr,"Halt: %d Hz, %.3f m, %d positions, worst %.3f rad\n",Hz,Metres,Count,Worst);
    return Count;
}

int main()
{
    namespace X=PosadkaHalt;
    using P=X::Phase;
    using Hero=PosadkaStory::Hero;
    std::puts("width,height,hz,route_samples,frames,window_frames,caught_frames,late_frames,choices,quiet,taps,review");
    for (int Hz:{30,60,120})
    {
        const int Samples=HaltTrip(Hz);
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
        {
            APosadkaMode M(1);
            APosadkaHud Canvas(W,H);
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Halt;
            auto& C=M.Auto;
            auto& O=M.HaltOrder;
            const float Top=Hz==120 ? 176.f:145.f;
            if (Hz==120) M.ChapterWarning="Журнал недоступен";
            int Frames=0,Prompt=0,Caught=0,Late=0,Choices=0,Quiet=0,Taps=0,Review=0;
            const auto Draw=[&](const char* Expected)
            {
                Canvas.Reset();Canvas.HaltDirection(M,V.Active() ? 0.f:Top,W,H);
                ++Frames;
                if (V.Now==P::Listen)
                {
                    assert(Canvas.Lines.empty() && Canvas.Boxes.empty());
                    if (Expected) {assert(Canvas.Messages.size()==1 && Canvas.Has(Expected));++Taps;}
                    else {assert(Canvas.Messages.empty());++Quiet;}
                    return;
                }
                if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
                assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
                assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
                if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("НИЧЕГО НЕ СКАЗАЛ"));
                else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
            };

            Canvas.HaltDirection(M,Top,W,H);assert(Canvas.Messages.empty());
            B=HaltReview::Book(true);
            Canvas.Map(M,W,H);
            assert(Canvas.Messages.size()==1 && Canvas.Has("Седьмая будка"));
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
            assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
            M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
            M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
            M.Car=nullptr;Draw("В гараже");M.Car=&C;
            M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
            C.Overturned=true;Draw("колёса");C.Overturned=false;
            M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
            for (const auto Lead:{Hero::Tsarev,Hero::Utyug})
            {
                M.Story.Lead=Lead;
                C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
                C.Forward={.02075,-.99978,0.};
                B=HaltReview::Book(false);Draw("Карта");assert(!Canvas.Has("3    Вызвать") && Canvas.Has("Tab    Передать"));
                B=HaltReview::Book(true);Draw("3    Вызвать");
                assert(Canvas.Lines.size()==3 && Canvas.Has("не меньше 75 м"));
                C.Location.X+=3000.;Draw("на маршрут");
                C.Speed.X=29.;Draw("Остановись");assert(!Canvas.Has("3    Вызвать"));C.Speed.X=0.;
                C.Location={100.*(X::Venue.X+X::CallDistance),100.*X::Venue.Y,0.};
                Draw("3    Вызвать");
                C.Location.X-=1.;Draw("За путями");assert(!Canvas.Has("3    Вызвать"));
                C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
                C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
                Draw("Войти");assert(Canvas.Lines.empty() && !Canvas.Has("3    Вызвать"));
                M.bHaltMissing=true;Draw("Проверь");M.bHaltMissing=false;
                O={true,false,false,3,Lead==Hero::Utyug};Draw("Врач уже");
                assert(Canvas.Has("Сбросить звонок") && Canvas.Has("Войти"));
                O={false,true,false,0,Lead==Hero::Utyug};Draw("Вернуться");assert(Canvas.Has("Начать заново"));
                O={};
            }

            // Все шесть планов, в том числе отказ от раннего звонка при
            // найденной метке. Проверяем подсказку на первом и последнем кадре окна.
            for (int Plan=1;Plan<=6;++Plan)
            {
                const int Pick=HaltReview::Choice(Plan);
                const bool Hit=HaltReview::Hit(Plan),Called=Pick==3;
                B=HaltReview::Book(Plan>2);
                M.Motel=HaltReview::Start(Plan);
                int Lift=0,Listen=0;
                for (int I=0;!V.Ready();++I)
                {
                    assert(I<42*Hz);
                    int Digit=0;
                    bool E=false;
                    if (V.Now==P::Choice)
                    {
                        Draw("АНТОН НА КОЙКЕ");
                        assert(!Called && Canvas.Has("Позвать врача") && Canvas.Has("Остаться с Антоном"));
                        assert(!Canvas.Has("Вызвать врача с дороги") && !Canvas.Has("3    "));
                        Digit=Pick;++Choices;
                    }
                    else if (V.Now==P::Lift)
                    {
                        const bool Window=Lift>=Hz && Lift<17*Hz/10;
                        assert(V.Window()==Window);
                        if (Window) {Draw("Поднять на выдохе");++Prompt;}
                        else if (V.Caught) {Draw("Держите вместе");++Caught;}
                        else if (Lift>=17*Hz/10) {Draw("подхватил");++Late;}
                        else Draw(V.Early>0. ? "Рано":"выдохе нажми");
                        assert(Canvas.Boxes.size()==(V.Caught ? 7u:6u));
                        E=Lift==Hz/2 || (Hit && Lift==17*Hz/10-1);
                        ++Lift;
                    }
                    else if (V.Now==P::Listen)
                    {
                        Draw(Called && 1000*Listen>=1470*Hz ? "Два удара в ладонь":nullptr);
                        ++Listen;
                    }
                    else
                    {
                        const auto Word=V.Say();
                        Draw(Word.Text);
                        assert(Canvas.Has(Word.Actor==X::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
                    }
                    V.Advance(1.f/Hz,Digit,E);
                }
                assert(V.Caught==Hit && V.Pick==Pick && Lift==36*Hz/10 && Listen==(Pick==1 ? 65*Hz/10:Lift));
                Draw(Called ? "дважды":Pick==1 ? "вернул":"остались");++Review;
                assert(Canvas.Has("Подтвердить") && Canvas.Has("Tab")==!Called);
                assert(Canvas.Has("Корешок цел")==Hit && Canvas.Has("Корешок порван")!=Hit);
                assert(Canvas.Has(Hit ? "можно пройти вдвоём":"Вдвоём в аппаратную не пустят"));
                V.Advance(1.f/Hz,0,false,true);
                if (Called) assert(V.Ready() && V.Pick==3);
                else {Draw("АНТОН НА КОЙКЕ");assert(!V.Pick);}
            }
            // При выпадении окна повторяем подъём вместе с подсказкой.
            M.Motel=HaltReview::Start(1);
            while (V.Now==P::Entry) V.Advance(1.f/Hz,0,false);
            V.Advance(2.,0,false);Draw("ПОВТОР");assert(!V.Window());
            V.Advance(1.,0,false);Draw("Поднять на выдохе");
            V.Advance(1.f/Hz,0,true);Draw("Держите вместе");
            assert(Choices==4 && Review==6 && Prompt==6*7*Hz/10 && Caught==3*19*Hz/10 && Late==Caught);
            assert(Taps==2*(36*Hz/10-int(std::ceil(1.47*Hz))) && Quiet+Taps==(4*36+2*65)*Hz/10);
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Samples,Frames,Prompt,Caught,Late,
                Choices,Quiet,Taps,Review);
        }
    }
}
