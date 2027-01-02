// №63. Реальная отрисовка карты и подсказок на подмене Canvas.
#define P35_SOLO_DIRECTIONS
#include "DawnDirections.cpp"
#include "SoloHud.inl"
#include "SoloReview.h"

int main()
{
    namespace X=PosadkaSolo;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,press_frames,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Solo;
        auto& O=M.SoloOrder;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.SoloDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==63);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("СОЛЬНЫЙ"));
            ++Frames;
        };
        const auto Pin=[&]()
        {
            Canvas.Map(M,W,H);
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const auto Q=PosadkaSolo::Venue;
            const FVector2D P0{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
            assert(Canvas.Messages.size()==1 && Canvas.Has("ДК"));
            const auto& Way=PosadkaSolo::Route;
            assert(Canvas.Lines.size()==std::size(Way) && Near(Canvas.Lines.back().A,P0) && Canvas.Occupied.Intersects(P0,{0.,0.}));
            for (size_t I=0;I+1<std::size(Way);++I)
            {
                const FVector2D A{(W-314.)*.5+(19200.-100.*Way[I].Y)*Scale,(H+8.)*.5+(12115.+100.*Way[I].X)*Scale};
                assert(Near(Canvas.Lines[I].A,A));
            }
            ++Pins;
        };
        Canvas.SoloDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=SoloReview::Book(1);Pin();
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Энергетиков");assert(Canvas.Lines.size()==3);
        M.RightHero=false;Draw("Передай");M.RightHero=true;
        M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        C.Location={100.*PosadkaSolo::Venue.X,100.*PosadkaSolo::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Выйти на сцену");assert(Canvas.Lines.empty());
        M.bSoloMissing=true;Draw("недоступна");M.bSoloMissing=false;
        O={1,false,false,false};Draw("Продолжить");Pin();O={};
        M.Motel=SoloReview::At(3,17.6);V.Advance(1./Hz,0,true);
        assert(V.Now==P::Miss);Draw(V.Say().Text);
        for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
        assert(V.Now==P::Retry);Draw("Доверить");
        V.Advance(1./Hz,1,false);Draw("сам даст");
        for (int I=0;I<24*Hz/5;++I) V.Advance(1./Hz,0,false);
        Draw("автоматические");
        M.Motel=SoloReview::At(3,20.9-1./30);
        for (int I=0;I<2;++I)
        {
            V.Advance(1./Hz,0,true);
            assert(V.Now==P::Miss);Draw(V.Say().Text);
            assert(Canvas.Has("Ждуна")==!I);
            for (int J=0;J<12*Hz/5;++J) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);
            for (int J=0;J<57*Hz/10;++J) V.Advance(1./Hz,0,J==57*Hz/10-1);
            for (int J=0;J<24*Hz/10-1;++J) V.Advance(1./Hz,0,false);
        }
        for (int Plan:{1,2,3})
        {
            B=SoloReview::Book(Plan);M.Motel=SoloReview::Start(Plan);
            for (int I=0;I<120*SoloReview::Length;I+=120/Hz)
            {
                Draw(V.Audible() ? V.Say().Text:V.Ready() ? "К Виктории":V.Now==P::Choose ? "Продать":
                     V.Hits==0 ? "вступление":V.Hits==1 ? "Передай":V.Hits==2 ? "последней":"Слушай");
                if (V.Now==P::Choose) assert(Canvas.Has("Вернуть деньги")==V.Refund());
                if (V.Now==P::Live)
                {
                    ++Hits;Green+=V.Window();
                    assert(Canvas.Boxes.size()==7);
                    if (V.Hits==1) assert(Canvas.Has("Продолжай соло")==(Plan!=3));
                    if (V.Hits<3)
                    {
                        const auto& Zone=Canvas.Boxes[3+V.Hits];
                        const auto& Mark=Canvas.Boxes.back();
                        const bool Lit=Mark.X+2>=Zone.X-.001 && Mark.X+2<=Zone.X+Zone.W+.001;
                        assert(Lit==V.Window());
                        auto Press=V;
                        Press.Advance(1./Hz,0,V.Hits!=1,V.Hits==1);
                        assert((Press.Hits>V.Hits)==Lit);
                    }
                }
                SoloReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==Plan && V.Shared==(Plan!=1));
        }
        assert(Hits==3*36*Hz/5 && Green==9*Hz/5);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
