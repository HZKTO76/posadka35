// №57. Проверяем карту, подсказки и совпадение окна удара с кнопкой E.
#define P35_EIGHT_DIRECTIONS
#include "DawnDirections.cpp"
#include "EightHud.inl"
#include "EightReview.h"

// Не теряем крайний зелёный кадр. Игра оценивает ввод по времени,
// которое игрок видел, до продвижения следующего тика.
static void CheckWindow(int Hz)
{
    using PosadkaEight::Phase;
    using PosadkaEight::Take;
    for (int Fails:{0,1}) for (int I=0;I<8;++I)
    {
        const double Mid=.375+.75*(I%4),Span=Fails ? .28:.20;
        const int Open=int(std::ceil((Mid-Span)*Hz-1.e-6));
        const int Close=int(std::floor((Mid+Span)*Hz+1.e-6));
        for (int Frame:{Open-1,Open,Close,Close+1})
        {
            Take V;
            V.Cut(Phase::Count);
            V.Bar=I/4;V.Hits=I%4;V.Misses=Fails;V.T=double(Frame)/Hz;
            const bool Accept=Frame>=Open && Frame<=Close;
            assert(V.Focus()==Accept);
            V.Advance(1.f/Hz,0,true);
            assert(V.Good==Accept && V.Broken!=Accept && V.Serial==1 && V.Last==I);
            assert(V.Total()==I+int(Accept));
            if (!Accept)
            {
                V.Advance(1.f/Hz,0,true);
                assert(!V.Good && V.Serial==1 && V.Progress().Resume==Phase::Slip);
            }
        }
        Take Silent;
        Silent.Cut(Phase::Count);
        Silent.Bar=I/4;Silent.Hits=I%4;Silent.Misses=Fails;Silent.T=double(Close)/Hz;
        Silent.Advance(1.f/Hz,0,false);
        assert(Silent.Broken && Silent.Serial==1 && !Silent.Good);
        const auto Retry=Silent.Progress();
        assert(Retry.Resume==Phase::Slip && Retry.Bar==I/4 && Retry.Misses==Fails+1);
    }
}

int main()
{
    for (int Hz:{30,60,120}) CheckWindow(Hz);
    namespace X=PosadkaEight;
    using P=X::Phase;
    static_assert(PosadkaChapters::Cards[57].Role=='T');
    std::puts("width,height,hz,warning,draws,signal,focused");
    for (auto Size:{std::pair{1024,768},std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,1080}})
    for (bool Warn:{false,true}) for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud H(Size.first,Size.second);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Eight;
        B.Page=57;
        if (Warn) M.ChapterWarning="Ошибка журнала";
        const float Top=Warn ? 176.f:145.f;
        int Draws=0,Signal=0,Ready=0;
        const auto Draw=[&](const char* Part)
        {
            H.Reset();H.EightDirection(M,Top,H.W0,H.H0);
            assert(H.Has("Ошибка журнала")==Warn && !H.Boxes.empty());
            if (*Part) assert(H.Has(Part));
            ++Draws;
            if (!V.Active()) return;
            const auto& Panel=H.Boxes.front();
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(H.Has("E    Подтвердить")==V.Ready());
            assert(H.Has("Дождаться Антона")== (V.Now==P::Choose));
            assert(H.Has("100 000")== (V.Ready() && V.Pick==2));
            assert(H.Has("E    Удар")==V.Focus());
            if (V.Now!=P::Count && V.Now!=P::Lead) {assert(H.Boxes.size()==2);return;}
            if (V.Now==P::Lead || V.Broken || V.Hits==4 || V.Misses==2) {assert(H.Boxes.size()==10);return;}
            assert(H.Boxes.size()==13 && H.Lines.empty());
            const auto& Band=H.Boxes[10];
            const auto& Zone=H.Boxes[11];
            const auto& Mark=H.Boxes[12];
            assert(Mark.X>=Band.X && Mark.X+Mark.W<=Band.X+Band.W);
            assert((Mark.X+.001>=Zone.X && Mark.X<=Zone.X+Zone.W+.001)==V.Focus());
            ++Signal;Ready+=V.Focus();
        };
        M.Auto.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        M.Story.Lead=PosadkaStory::Hero::Utyug;Draw("Передай руль Царёву");M.Story.Lead=PosadkaStory::Hero::Tsarev;Draw("Войти в банк");
        M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
        M.Auto.Location.X+=401.;Draw("Стоянка");assert(H.Lines.size()==3);
        H.Map(M,H.W0,H.H0);assert(H.Has("Банк «Рубеж»") && H.Lines.size()==1);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D Stop{(H.W0-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,
            (H.H0+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Near(H.Lines.front().A,Stop) && H.Occupied.Intersects(Stop,{0.,0.}));
        M.Auto.Location.X-=401.;M.EightOrder={P::Choose,0,1,0};Draw("Продолжить");
        M.bEightMissing=true;Draw("Повтори вход");M.bEightMissing=false;
        for (int Plan=1;Plan<=4;++Plan)
        {
            M.Motel=EightReview::Start(Plan);
            for (int I=0;I<EightReview::Length*Hz;++I)
            {
                Draw(V.Line());
                EightReview::Next(M.Motel,Plan,I*120/Hz,Hz);
            }
            assert(V.Ready());
        }
        M.Motel=EightReview::Start(4);
        V.Misses=2;
        V.Cut(P::Ready);Draw("без таймера");
        V.Cut(P::Count);
        for (int Tap=0;Tap<8;++Tap)
        {
            V.Advance(0.,0,true);
            assert(V.Total()==Tap);
            Draw("E    Удар");
            V.Advance(1./Hz,0,true);
        }
        assert(V.Now==P::Reply && V.Total()==8);
        B.Page=58;H.Reset();H.EightDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && Ready>0 && Signal>Ready);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Size.first,Size.second,Hz,Warn,Draws,Signal,Ready);
    }
}
