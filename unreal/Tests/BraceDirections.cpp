// №56. Проверяем карту, подсказки и совпадение окна захвата с кнопкой E.
#define P35_BRACE_DIRECTIONS
#include "DawnDirections.cpp"
#include "BraceHud.inl"
#include "BraceReview.h"

int main()
{
    namespace X=PosadkaBrace;
    using P=X::Phase;
    static_assert(PosadkaChapters::Cards[56].Role=='U');
    std::puts("width,height,hz,warning,draws,signal,focused");
    for (auto Size:{std::pair{1024,768},std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,1080}})
    for (bool Warn:{false,true}) for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud H(Size.first,Size.second);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Brace;
        B.Page=56;
        if (Warn) M.ChapterWarning="Ошибка журнала";
        const float Top=Warn ? 176.f:145.f;
        int Draws=0,Signal=0,Ready=0;
        const auto Draw=[&](const char* Part)
        {
            H.Reset();H.BraceDirection(M,Top,H.W0,H.H0);
            assert(H.Has("Ошибка журнала")==Warn && !H.Boxes.empty());
            if (*Part) assert(H.Has(Part));
            ++Draws;
            if (!V.Active()) return;
            const auto& Panel=H.Boxes.front();
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(H.Has("E    Подтвердить")==V.Ready());
            assert(H.Has("Сначала кассира")== (V.Now==P::Choose));
            assert(H.Has("Позвать ")== (V.Now==P::Next));
            assert(H.Has("50 000")== (V.Ready() && V.Lost()));
            if (V.Now==P::Lift)
            {
                assert(H.Has("Удерживай") && H.Boxes.size()==(V.Held>0. ? 4:3));
                return;
            }
            if (V.Now!=P::Fall || V.Pick) {assert(H.Boxes.size()==2);return;}
            assert(H.Boxes.size()==5 && H.Lines.empty());
            const auto& Band=H.Boxes[2];
            const auto& Zone=H.Boxes[3];
            const auto& Mark=H.Boxes[4];
            assert(Mark.X>=Band.X && Mark.X+Mark.W<=Band.X+Band.W);
            assert((Mark.X+.001>=Zone.X && Mark.X<=Zone.X+Zone.W+.001)==V.Focus());
            assert(H.Has("E    Подхватить")==V.Focus());
            ++Signal;Ready+=V.Focus();
        };
        M.Auto.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        M.Story.Lead=PosadkaStory::Hero::Tsarev;Draw("Передай руль Утюгу");M.Story.Lead=PosadkaStory::Hero::Utyug;Draw("Войти в банк");
        M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
        M.Auto.Location.X+=401.;Draw("Стоянка");assert(H.Lines.size()==3);
        H.Map(M,H.W0,H.H0);assert(H.Has("Банк «Рубеж»") && H.Lines.size()==1);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D Stop{(H.W0-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,
            (H.H0+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Near(H.Lines.front().A,Stop) && H.Occupied.Intersects(Stop,{0.,0.}));
        M.Auto.Location.X-=401.;M.BraceOrder={P::Choose,1};Draw("Продолжить");
        M.bBraceMissing=true;Draw("Повтори вход");M.bBraceMissing=false;
        for (int Plan=1;Plan<=4;++Plan)
        {
            M.Motel=BraceReview::Start(Plan);
            for (int I=0;I<BraceReview::Length*Hz;++I)
            {
                Draw(V.Line());
                BraceReview::Next(M.Motel,Plan,I*120/Hz,Hz);
            }
            assert(V.Ready());
        }
        B.Page=57;H.Reset();H.BraceDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && Ready>0 && Signal>Ready);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Size.first,Size.second,Hz,Warn,Draws,Signal,Ready);
    }
}
