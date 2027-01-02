// №62. Реальная отрисовка карты и подсказок на подмене Canvas.
#define P35_TOUR_DIRECTIONS
#include "DawnDirections.cpp"
#include "TourHud.inl"
#include "TourReview.h"

int main()
{
    namespace X=PosadkaTour;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,press_frames,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Tour;
        auto& O=M.TourOrder;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.TourDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==62);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ТУР ЗА"));
            ++Frames;
        };
        const auto Pin=[&]()
        {
            Canvas.Map(M,W,H);
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const auto Q=PosadkaSuite::Venue;
            const FVector2D P0{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
            assert(Canvas.Messages.size()==1 && Canvas.Has("Север"));
            const auto& Way=PosadkaBankYard::Road::Approach;
            assert(Canvas.Lines.size()==std::size(Way) && Near(Canvas.Lines.back().A,P0) && Canvas.Occupied.Intersects(P0,{0.,0.}));
            for (size_t I=0;I+1<std::size(Way);++I)
            {
                const FVector2D A{(W-314.)*.5+(19200.-100.*Way[I].Y)*Scale,(H+8.)*.5+(12115.+100.*Way[I].X)*Scale};
                assert(Near(Canvas.Lines[I].A,A));
            }
            ++Pins;
        };
        Canvas.TourDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=TourReview::Book(1);Pin();
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Советской");assert(Canvas.Lines.size()==3);
        M.RightHero=false;Draw("Передай");M.RightHero=true;
        M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        C.Location={100.*PosadkaSuite::Venue.X,100.*PosadkaSuite::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти в ресторан");assert(Canvas.Lines.empty());
        M.bTourMissing=true;Draw("недоступна");M.bTourMissing=false;
        O={1,0,0,false};Draw("Продолжить");Pin();O={};
        M.Motel=TourReview::Start(1);V.Seen=3;V.Cut(P::Match);
        for (int Attempt:{1,2})
        {
            V.Advance(1./Hz,1,false);Draw("не туда");
            assert(Canvas.Has("Совпадение? Не думаю.")==(Attempt==1));
            assert(!V.Progress().Found);
            for (int J=0;J<12*Hz/5;++J) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);assert(V.Now==P::Match && !V.Scribble);
        }
        for (int Plan:{1,2,3})
        {
            B=TourReview::Book(Plan);M.Motel=TourReview::Start(Plan);
            for (int I=0;I<120*TourReview::Length;I+=120/Hz)
            {
                Draw(V.Audible() ? V.Say().Text:V.Ready() ? "К ДК":V.Now==P::Desk ? "Сверь":
                     V.Now==P::Match ? "строка":V.Now==P::Decide ? "Звать":"зелёной");
                if (V.Now==P::Decide) assert(Canvas.Has("вместе потребовать")==V.JointProof());
                if (V.Now==P::Stamp)
                {
                    ++Hits;Green+=V.OnBeat();
                    assert(Canvas.Boxes.size()==5);
                    const auto& Zone=Canvas.Boxes[3];const auto& Mark=Canvas.Boxes.back();
                    const bool Lit=Mark.X+2>=Zone.X-.001 && Mark.X+2<=Zone.X+Zone.W+.001;
                    assert(Lit==V.OnBeat());
                    if (!V.Pressed)
                    {
                        auto Press=V;
                        Press.Advance(1./Hz,0,true);
                        assert(Press.Hit==Lit);
                    }
                }
                TourReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==Plan && V.Slip==(Plan==2 ? 2:1));
        }
        assert(Hits==3*14*Hz/10 && Green>Hz);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
