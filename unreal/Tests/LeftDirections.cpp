// Реальные команды карты и подсказок №68, без шрифтов и окна UE.
#define P35_LEFT_DIRECTIONS
#include "DawnDirections.cpp"
#include "LeftHud.inl"
#include "LeftReview.h"

int main()
{
    namespace X=PosadkaLeft;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,beat_frames,valid");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Left;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.LeftDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Word)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Word);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==68);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЛЕВЫЙ КАНАЛ"));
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
        Canvas.LeftDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=LeftReview::Book(1);Pin(X::Venue,"Студия БПАН в ДК",std::size(X::Route));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.RightHero=false;Draw("едет Царёв");M.RightHero=true;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        Draw("Карта");assert(Canvas.Lines.size()==3);
        M.Walker=&M.Foot;Draw("Вернись");Pin(X::Venue,"Студия БПАН в ДК",std::size(X::Route));M.Walker=nullptr;
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Открыть эфир");assert(Canvas.Lines.empty());
        M.bLeftMissing=true;Draw("недоступна");M.bLeftMissing=false;
        M.LeftOrder.Entered=true;Draw("Вернуться к пульту");
        C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};Draw("Восемь метров");
        M.Motel=LeftReview::At(1,7.4);V.Advance(1./Hz,0,true);Draw("нет Утюга");
        M.Motel=LeftReview::At(1,22.2);V.Advance(1./Hz,0,true);Draw("Рано");assert(Canvas.Has("автоматически"));
        M.Motel=LeftReview::Start(3);
        V.Cut(P::Choose);V.Both=V.Bell=true;V.Gate=false;
        Draw("Сменить и послушать");assert(Canvas.Has("звон бубенца"));
        V.Advance(1./Hz,0,true);
        Draw("Два стука по воротам");assert(!Canvas.Has("звон бубенца"));
        V.Advance(1./Hz,0,true);
        Draw("звон бубенца");assert(!Canvas.Has("Два стука по воротам"));
        for (int Plan:{1,2,3,4})
        {
            B=LeftReview::Book(Plan);M.Motel=LeftReview::Start(Plan);
            for (int I=0;I<120*LeftReview::Length;I+=120/Hz)
            {
                Draw(V.Ready() ? "Подтвердить":V.Now==P::Choose ? "куплет":V.Now==P::Desk ? "ЭФИР СХОДКИ":
                    V.Now==P::Beat ? "E    ":V.Say().Text);
                if (V.Now==P::Choose)
                {
                    assert(Canvas.Has("Два стука по воротам")==V.Gate);
                    assert(Canvas.Has("звон бубенца")==V.Bell);
                }
                if (V.Now==P::Desk) assert(Canvas.Has("Оставить друга")==V.Found());
                assert(Canvas.Has("на заниженном")== (V.Now==P::Verse && V.Pick==1 && V.Part()==1));
                if (V.Now==P::Beat)
                {
                    ++Hits;Green+=V.Window();
                    auto Press=V;
                    Press.Advance(1./Hz,0,true);
                    assert(Press.Sent==V.Window());
                    assert(Canvas.Boxes.size()==5);
                    const auto& Zone=Canvas.Boxes[3];const auto& Mark=Canvas.Boxes[4];
                    assert(Canvas.Has("Сейчас!")==V.Window());
                    assert(V.Window()==(Mark.X+2>=Zone.X-.01 && Mark.X+2<=Zone.X+Zone.W+.01));
                }
                LeftReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==LeftReview::Pick(Plan) && V.Sent);
        }
        assert(Hits==3*8*Hz/5 && Green>=3*Hz/7);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
