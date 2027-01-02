// Реальные команды карты и подсказок №66, без шрифтов и окна UE.
#define P35_SCORE_DIRECTIONS
#include "DawnDirections.cpp"
#include "ScoreHud.inl"
#include "ScoreReview.h"

int main()
{
    namespace X=PosadkaScore;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,press_frames,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Score;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.ScoreDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==66);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("СТАРЫЕ СЧЁТЫ"));
            ++Frames;
        };
        const auto Pin=[&](auto Q,const char* Title,size_t Count)
        {
            Canvas.Map(M,W,H);
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const FVector2D P0{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
            assert(Canvas.Messages.size()==1 && Canvas.Has(Title));
            assert(Canvas.Lines.size()==Count && Near(Canvas.Lines.back().A,P0) && Canvas.Occupied.Intersects(P0,{0.,0.}));
            ++Pins;
        };
        Canvas.ScoreDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=ScoreReview::Book(1);Pin(X::Venue,"Бокс Антона",std::size(X::Route));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.RightHero=false;Draw("Утюга");M.RightHero=true;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        Draw("Карта");assert(Canvas.Lines.size()==3);
        M.Walker=&M.Foot;Draw("Вернись");Pin(X::Venue,"Бокс Антона",std::size(X::Route));M.Walker=nullptr;
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти");assert(Canvas.Lines.empty());
        M.Walker=&M.Foot;M.Foot.Location=C.Location;Draw("продоёте");
        M.Foot.Location.X+=405.;Draw("Каменной");assert(!Canvas.Has("продоёте"));
        M.Foot.Location=C.Location;M.ScoreOrder.Missed=true;
        Draw("Вернись");assert(!Canvas.Has("продоёте"));M.Walker=nullptr;
        M.bScoreMissing=true;Draw("недоступна");M.bScoreMissing=false;
        Draw("Продолжить");
        M.Motel=ScoreReview::At(1,18.6);
        V.Advance(1./Hz,0,true);Draw("Мимо");
        for (int I=1;I<24*Hz/5;++I) V.Advance(1./Hz,0,false);
        assert(V.Now==P::Miss);Draw(V.Say().Text);
        for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
        Draw("Попросить");V.Advance(1./Hz,3,false);Draw("держит лампу");
        for (int Plan:{1,2})
        {
            B=ScoreReview::Book(Plan);M.Motel=ScoreReview::Start(Plan);
            for (int I=0;I<120*ScoreReview::Length;I+=120/Hz)
            {
                Draw(V.Ready() ? "Подтвердить":V.Now==P::Choose ? "Позвонить":
                    V.Now==P::Desk ? "ВЕРСТАК":V.Now==P::Sweep ? "ПЕРЕНОСКА":V.Say().Text);
                if (V.Now==P::Sweep)
                {
                    ++Hits;Green+=V.Window();
                    auto Press=V;
                    Press.Advance(1./Hz,0,true);
                    assert((!V.Hit && Press.Hit)==V.Window());
                    assert(Canvas.Boxes.size()==5);
                    const auto& Zone=Canvas.Boxes[3];const auto& Mark=Canvas.Boxes[4];
                    assert((!V.Pressed && Mark.X+2>=Zone.X-.001 && Mark.X+2<=Zone.X+Zone.W+.001)==V.Window());
                }
                ScoreReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==Plan && V.Seen==3);
        }
        assert(Hits==2*24*Hz/5 && Green==2*int(.25*Hz));
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
