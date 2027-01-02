// №64. Реальная отрисовка карты и подсказок на подмене Canvas.
#define P35_CINEMA_DIRECTIONS
#include "DawnDirections.cpp"
#include "CinemaHud.inl"
#include "CinemaReview.h"

int main()
{
    namespace X=PosadkaCinema;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,press_frames,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Cinema;
        auto& O=M.CinemaOrder;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.CinemaDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==64);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЧЕЛОВЕК"));
            ++Frames;
        };
        const auto Pin=[&]()
        {
            Canvas.Map(M,W,H);
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const auto Q=PosadkaCinema::Venue;
            const FVector2D P0{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
            assert(Canvas.Messages.size()==1 && Canvas.Has("ДК"));
            assert(Canvas.Lines.size()==1 && Near(Canvas.Lines[0].A,P0) && Canvas.Occupied.Intersects(P0,{0.,0.}));
            ++Pins;
        };
        Canvas.CinemaDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=CinemaReview::Book(1);Pin();
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Энергетиков");assert(Canvas.Lines.empty());
        M.RightHero=false;Draw("Карта");M.RightHero=true;
        M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        C.Location={100.*PosadkaCinema::Venue.X,100.*PosadkaCinema::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Пройти в кинозал");assert(Canvas.Lines.empty());
        M.bCinemaMissing=true;Draw("недоступна");M.bCinemaMissing=false;
        O={1,1,false,0,0};Draw("Продолжить");Pin();O={};
        M.Motel=CinemaReview::At(1,8.);
        V.Advance(1./Hz,0,true);Draw("Мимо");
        for (int I=1;I<24*Hz/5;++I) V.Advance(1./Hz,0,false);
        assert(V.Now==P::Miss);Draw(V.Say().Text);
        for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
        Draw("помощью");V.Advance(1./Hz,1,false);Draw("подскажет");
        M.Motel=CinemaReview::At(3,18.5);
        for (int J=0;J<2;++J)
        {
            V.Advance(1./Hz,0,true);
            for (int I=0;I<24*Hz/5;++I) V.Advance(1./Hz,0,false);
            assert(V.Now==P::Miss);Draw(V.Say().Text);
            assert(Canvas.Has("пруфы")==!J && V.Seen==1 && V.Missed==2);
            for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
        }
        M.Motel=CinemaReview::At(3,29.);
        V.Advance(1./Hz,0,true);
        for (int I=0;I<24*Hz/5;++I) V.Advance(1./Hz,0,false);
        Draw("Прежний дубль");assert(!V.Missed && V.Seen==3);
        for (int Plan:{1,2,3})
        {
            M.Story.Lead=Plan==2 ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
            B=CinemaReview::Book(Plan);M.Motel=CinemaReview::Start(Plan);
            for (int I=0;I<120*CinemaReview::Length;I+=120/Hz)
            {
                Draw(V.Audible() ? V.Say().Text:V.Ready() ? "Принять копию":V.Friend ? "Зеркало":"Звук");
                if (V.Ready()) assert(Canvas.Has("передай руль")==(Plan==2));
                if (V.Now==P::Desk) assert(Canvas.Has("скрыть лица")==(V.Clean==3));
                if (V.Now==P::Play)
                {
                    ++Hits;Green+=V.Window();
                    assert(Canvas.Boxes.size()==5);
                    const auto& Zone=Canvas.Boxes[3];const auto& Mark=Canvas.Boxes[4];
                    assert((!V.Pressed && Mark.X+2>=Zone.X-.001 && Mark.X+2<=Zone.X+Zone.W+.001)==V.Window());
                    if (!V.Pressed)
                    {
                        auto Hit=V;
                        Hit.Advance(1./Hz,0,true);
                        assert(Hit.Pressed && Hit.Hit==V.Window());
                    }
                    if (V.Audible()) assert(Canvas.Has("МЭР"));
                }
                CinemaReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==Plan && V.Clean==3);
        }
        assert(Hits==6*24*Hz/5 && Green==6*int(.22*Hz));
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
