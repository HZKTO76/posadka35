// Реальные команды карты и подсказок №67, без шрифтов и окна UE.
#define P35_MEET_DIRECTIONS
#include "DawnDirections.cpp"
#include "MeetHud.inl"
#include "MeetReview.h"

int main()
{
    namespace X=PosadkaMeet;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,dial_frames,valid");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Meet;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.MeetDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Word)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Word);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==67);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("НИЖЕ НЕКУДА"));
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
        Canvas.MeetDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=MeetReview::Book(1);Pin(X::Venue,"Сходка на Ворошилова",std::size(X::Route));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.RightHero=false;Draw("едет Утюг");M.RightHero=true;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        Draw("Карта");assert(Canvas.Lines.size()==3);
        M.Walker=&M.Foot;Draw("Вернись");Pin(X::Venue,"Сходка на Ворошилова",std::size(X::Route));M.Walker=nullptr;
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Заявить");assert(Canvas.Lines.empty());
        M.bMeetMissing=true;Draw("недоступна");M.bMeetMissing=false;
        M.MeetOrder.Entered=true;Draw("Вернуться на показ");
        M.Motel=MeetReview::At(1,10.);
        V.Advance(1./Hz,0,true);Draw("И так сойдёт");assert(V.Error==3);
        for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
        Draw("подскажет");V.Advance(1./Hz,1,false);V.Advance(1./Hz,0,true);
        Draw("Повтори");assert(!Canvas.Has("И так сойдёт"));
        for (int Plan:{1,2,3})
        {
            B=MeetReview::Book(Plan);M.Motel=MeetReview::Start(Plan);
            for (int I=0;I<120*MeetReview::Length;I+=120/Hz)
            {
                Draw(V.Ready() ? "Подтвердить":V.Now==P::Choose ? "Забрать приз":
                    V.Now==P::Dial ? "Ход кузова":V.Say().Text);
                if (V.Now==P::Choose) assert(Canvas.Has("В бокс Мамы")==V.Lift);
                if (V.Now==P::Dial)
                {
                    ++Hits;Green+=V.Window();
                    auto Press=V;
                    Press.Advance(1./Hz,0,true);
                    assert(Press.Measured==V.Window());
                    assert(Canvas.Boxes.size()==5);
                    const auto& Zone=Canvas.Boxes[3];const auto& Mark=Canvas.Boxes[4];
                    assert(Canvas.Has("фиксировать")==V.Window());
                    if (V.Window()) assert(Mark.X+2>=Zone.X-6 && Mark.X+2<=Zone.X+Zone.W+6);
                }
                MeetReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==Plan && V.Measured);
        }
        assert(Hits==3*27*Hz/5 && Green>3*Hz);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
