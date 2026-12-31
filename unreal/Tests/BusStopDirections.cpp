// №54. Проверяем карту, подсказки и совпадение окна фокуса с кнопкой E.
#define P35_BUSSTOP_DIRECTIONS
#include "DawnDirections.cpp"
#include "BusStopHud.inl"
#include "BusStopReview.h"

int main()
{
    namespace X=PosadkaBusStop;
    using P=X::Phase;
    static_assert(PosadkaChapters::Cards[54].Role=='T');
    std::puts("width,height,hz,warning,draws,signal,focused");
    for (auto Size:{std::pair{1024,768},std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,1080}})
    for (bool Warn:{false,true}) for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud H(Size.first,Size.second);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.BusStop;
        B.Page=54;
        if (Warn) M.ChapterWarning="Ошибка журнала";
        const float Top=Warn ? 176.f:145.f;
        int Draws=0,Signal=0,Ready=0;
        const auto Draw=[&](const char* Part)
        {
            H.Reset();H.BusStopDirection(M,Top,H.W0,H.H0);
            assert(H.Has("Ошибка журнала")==Warn && !H.Boxes.empty());
            if (*Part) assert(H.Has(Part));
            ++Draws;
            if (!V.Active()) return;
            const auto& Panel=H.Boxes.front();
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(H.Has("E    Подтвердить")==V.Ready());
            assert(H.Has("3    Показать")== (V.Now==P::Choose && V.Call));
            assert(H.Has("3    Предъявить")== (V.Now==P::Choose && !V.Call && V.Seal));
            if (V.Now!=P::Signal) {assert(H.Boxes.size()==2);return;}
            assert(H.Boxes.size()==5 && H.Lines.size()==8);
            for (const auto& Edge:H.Lines)
                assert(Edge.A.Y<Panel.Y && Edge.B.Y<Panel.Y);
            const auto& Band=H.Boxes[2];
            const auto& Zone=H.Boxes[3];
            const auto& Mark=H.Boxes[4];
            assert(Mark.X>=Band.X && Mark.X+Mark.W<=Band.X+Band.W);
            assert((Mark.X+.001>=Zone.X && Mark.X<=Zone.X+Zone.W+.001)==V.Focus());
            assert(H.Has("E    Снять")==V.Focus());
            ++Signal;Ready+=V.Focus();
        };
        M.Auto.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        M.RightHero=false;Draw("Передай руль Царёву");M.RightHero=true;Draw("Выйти к остановке");
        M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
        M.Auto.Location.X+=401.;Draw("Стоянка");assert(H.Lines.size()==3);
        H.Map(M,H.W0,H.H0);assert(H.Has("Школьный рейс") && H.Lines.size()==1);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D Stop{(H.W0-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,
            (H.H0+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Near(H.Lines.front().A,Stop) && H.Occupied.Intersects(Stop,{0.,0.}));
        M.Auto.Location.X-=401.;M.BusStopOrder={P::Choose};Draw("Продолжить");
        M.bBusStopMissing=true;Draw("Повтори вход");M.bBusStopMissing=false;
        for (int Plan=1;Plan<=5;++Plan)
        {
            M.Motel=BusStopReview::Start(Plan);
            for (int I=0;I<BusStopReview::Length*Hz;++I)
            {
                Draw(V.Line());
                BusStopReview::Next(M.Motel,Plan,I*120/Hz,Hz);
            }
            assert(V.Ready());
        }
        V.Now=P::Signal;V.Misses=2;V.T=4.;Draw("без таймера");
        B.Page=55;H.Reset();H.BusStopDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && Ready>0 && Signal>Ready);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Size.first,Size.second,Hz,Warn,Draws,Signal,Ready);
    }
}
