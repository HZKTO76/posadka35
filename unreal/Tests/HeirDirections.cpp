// Реальные команды карты и подсказок №65, без шрифтов и окна UE.
#define P35_HEIR_DIRECTIONS
#include "DawnDirections.cpp"
#include "HeirHud.inl"
#include "HeirReview.h"

int main()
{
    namespace X=PosadkaHeir;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,press_frames,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Heir;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.HeirDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==65);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("НАСЛЕДНИК"));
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
        Canvas.HeirDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=HeirReview::Book(1);Pin(X::Venue,"Съезд",std::size(X::Route));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.RightHero=false;Draw("Царёва");M.RightHero=true;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        Draw("Карта");assert(Canvas.Lines.size()==3);
        M.HeirBump.Step(1./Hz,-275.,-310.,-10.);
        Draw("Узбагойся");assert(M.HeirBump.Shown);
        for (int I=0;I<3*Hz;++I) M.HeirBump.Step(1./Hz,-275.,-310.,-10.);
        Draw("Рома ждёт");assert(!Canvas.Has("Узбагойся"));
        M.Walker=&M.Foot;Draw("Вернись");Pin(X::Venue,"Съезд",1);M.Walker=nullptr;
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Выйти");assert(Canvas.Lines.empty());
        M.Walker=&M.Foot;Pin(X::Meet,"Рома",1);
        M.Foot.Location=C.Location;
        Draw("вдоль моста");assert(Canvas.Lines.size()==3);
        M.Foot.Location={100.*X::Meet.X,100.*X::Meet.Y,0.};
        Draw("Дать Роме");assert(Canvas.Lines.empty());
        M.bHeirMissing=true;Draw("недоступна");M.bHeirMissing=false;
        M.HeirOrder.Missed=true;Draw("Продолжить");
        M.Motel=HeirReview::At(1,8.);
        V.Advance(1./Hz,0,true);Draw("Мимо");
        for (int I=1;I<24*Hz/5;++I) V.Advance(1./Hz,0,false);
        assert(V.Now==P::Miss);Draw(V.Say().Text);
        for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
        Draw("Попросить");V.Advance(1./Hz,1,false);Draw("подхватит");
        for (int Plan:{1,2,3})
        {
            B=HeirReview::Book(Plan);M.Motel=HeirReview::Start(Plan);
            for (int I=0;I<120*HeirReview::Length;I+=120/Hz)
            {
                Draw(V.Audible() ? V.Say().Text:V.Ready() ? "Подтвердить":V.Now==P::Choose ? "Забрать":"ДИКТОФОН");
                if (V.Now==P::Choose) assert(Canvas.Has("Сверить время")==(Plan==3));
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
                }
                HeirReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==Plan && V.Heard);
        }
        assert(Hits==3*24*Hz/5 && Green==3*int(.23*Hz));
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
