// №92. bash Tests/DawnDirections.sh Saved/Clash Clash
// Исполняем вставку DrawMap и штатный ClashDirection на записях после №91.
#define P35_CLASH_DIRECTIONS
#include "DawnDirections.cpp"
#include "DeskReview.h"
#ifndef UTF8_TO_TCHAR
#define UTF8_TO_TCHAR(X) (X)
#endif
#include "ClashHud.inl"

namespace
{
namespace Square=PosadkaPardon;
using P=PosadkaBend::Phase;
using Hero=PosadkaStory::Hero;

void Direction(int W,int H,int Hz)
{
    APosadkaMode M(1);
    APosadkaHud Canvas(W,H);
    auto& B=M.Chapters.Book;
    auto& C=M.Auto;
    auto& V=M.Motel.Clash;
    const auto A=Square::Venue;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Starts=0,Brace=0,Pull=0,Blocked=0,Jams=0,Done=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();
        Canvas.ClashDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        if (V.Active())
        {
            assert(Canvas.Has(V.WantsFriend() ? "УТЮГ":"ЦАРЁВ"));
            assert(Canvas.Has("R    Повторить") && Canvas.Has("I    Журнал") && Canvas.Has("Backspace"));
            assert(!Canvas.Has("Журнал недоступен"));
        }
        else
        {
            assert(Canvas.Has("ПОБЕГ ИЗ КОНВОЯ") && Canvas.Boxes.front().Y==Top);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        }
    };
    const auto Hidden=[&]()
    {
        Canvas.Reset();
        Canvas.ClashDirection(M,Top,W,H);
        assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    };
    const auto NoPin=[&]()
    {
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    };
    B=DeskReview::Book(1);
    Hidden();
    Canvas.Map(M,W,H);
    assert(Canvas.Has("Допрос") && Canvas.Lines.size()==1);
    const auto Old=Canvas.Lines.front().A;
    assert(B.Record(1,true) && B.Page==92);
    Canvas.Map(M,W,H);
    const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
    const FVector2D Pin{(W-314.)*.5+(19200.-100.*A.Y)*Scale,(H+8.)*.5+(12115.+100.*A.X)*Scale};
    assert(Canvas.Messages.size()==1 && Canvas.Messages.front()=="Побег из конвоя");
    assert(Canvas.Lines.size()==1 && Near(Canvas.Lines.front().A,Pin) && Near(Old,Pin));
    assert(Canvas.Boxes.size()==2 && Near({Canvas.Boxes[0].X+4.,Canvas.Boxes[0].Y+4.},Pin));
    assert(Canvas.Occupied.Intersects(Pin,{0.,0.}) && Canvas.Occupied.Intersects(Canvas.Lines.front().B,{0.,0.}));
    M.Chapters.Open=true;Hidden();NoPin();M.Chapters.Open=false;
    M.bChapters=false;NoPin();M.bChapters=true;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    M.Walker=&M.Foot;Draw("Вернись за руль");M.Walker=nullptr;
    for (double D:{-1.,1.})
    {
        C.Location={A.X*100.,A.Y*100.-D*100.*(Square::Radius+.001),0.};
        Draw("M    Найди стоянку");
        assert(!Canvas.Has("E    Разыграть"));
        C.Location.Y+=.2*D;
        Draw("E    Разыграть нападение Вити");
    }
    C.Location={100.*A.X,100.*A.Y,0.};
    C.Speed.X=29.;Draw("Останови Читырку");C.Speed.X=0.;
    M.bClashMissing=true;Draw("Проверь модели");M.bClashMissing=false;

    for (int Plan:{1,3,5,13,17,24}) for (bool Utug:{false,true}) for (bool Retry:{false,true})
    {
        B=DeskReview::Book(Plan);
        assert(B.Record(DeskReview::Choice(Plan),true));
        B.Answered=DeskReview::Path(Plan).Matched;
        M.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        M.Motel={};
        Draw(Utug ? "Утюг держит поручень":"Царёв держит поручень");
        assert(Canvas.Has("E    Разыграть") && Canvas.Has("I    Журнал") && Canvas.Has("0.0 м"));
        ++Starts;
        M.Motel.Number=92;M.Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,Utug);
        const auto& G=V.Game;
        assert(G.FirstUtug==Utug && G.Roma==B.Extra(86) && G.Protocol==B.Extra(91));
        for (int I=0;I<Hz*25;++I)
        {
            const auto State=G.Now;
            const char* Text=State==P::Idle ? "Слева догоняет":
                State==P::Pass && !V.Transfer() ? "Дождись остановки":
                State==P::Corner ? "слева от фургона":
                State==P::Done ? "Решение за вами":G.Action();
            Draw(Text);
            const bool Gauge=(State==P::Brace && !G.Tried && G.T<G.End()) || State==P::Pull;
            const auto& Bars=Canvas.Boxes;
            assert(Bars.size()==(Gauge ? 4u:1u));
            if (Gauge)
            {
                const auto& Base=Bars[1];
                const auto& Zone=Bars[2];
                const auto& Mark=Bars[3];
                const double ScaleX=Base.W/G.Span();
                assert(std::abs(Zone.X-Base.X-G.Start()*ScaleX)<.001);
                assert(std::abs(Zone.W-(G.End()-G.Start())*ScaleX)<.001);
                assert(std::abs(Mark.X+.5*Mark.W-Base.X-G.T*ScaleX)<.001);
                assert(Zone.X>=Base.X && Zone.X+Zone.W<=Base.X+Base.W);
                if (G.Window())
                {
                    assert(Mark.X+2.>=Zone.X-.001 && Mark.X+2.<Zone.X+Zone.W+.001);
                    if (State==P::Brace) ++Brace;
                    else ++Pull;
                }
            }
            if (V.Transfer())
            {
                if (Retry && !G.Blocked) {V.Switch(Utug);assert(G.Blocked);}
                else
                {
                    if (Retry) {assert(Canvas.Has("Ещё раз"));++Blocked;}
                    V.Switch(!Utug);
                    assert(G.Now==P::Pull && V.WantsFriend()!=Utug);
                    M.Story.Lead=Utug ? Hero::Tsarev:Hero::Utyug;
                }
                continue;
            }
            if (State==P::Jam) ++Jams;
            if (State==P::Done) {++Done;break;}
            const bool E=State==P::Brace ? !Retry && G.Window():
                State==P::Pull && (Retry && !G.Slipped ? G.T>.8:G.Window());
            V.Advance(1./Hz,E);
        }
        assert(G.Now==P::Done && G.Caught!=Retry && G.Slipped==Retry);
        auto& Q=M.Motel.Terms;
        Q.Begin(V,B);
        using S=PosadkaTerms::Scene;
        int Steps=0;
        while (Q.Now!=S::End)
        {
            assert(++Steps<50*Hz);
            Canvas.Reset();
            Canvas.ClashDirection(M,0.f,W,H);
            if (Q.Now==S::Choose)
            {
                assert(Canvas.Has("Принять сделку") && Canvas.Has("Застрелить Витю"));
                assert(Canvas.Has("3    ")!=Q.Asked && Canvas.Has("Выйти"));
            }
            else if (Q.Now==S::Confirm)
            {
                assert(Canvas.Has(Q.Pending==1 ? "Подтвердить сделку":"Выстрелить в Витю"));
                assert(Canvas.Has("Передумать"));
            }
            else if (Q.Speaker()>=0)
            {
                assert(Canvas.Has(Q.Cue().Text));
                assert(Canvas.Has(Q.Speaker()==2 ? "ВИТЯ":Q.Speaker()==1 ? "УТЮГ":"ЦАРЁВ"));
            }
            else assert(Canvas.Messages.empty());
            Q.Advance(1./Hz,Q.Asked ? 1+int(Retry):3,true);
        }
        M.Chapters.Open=true;Hidden();NoPin();M.Chapters.Open=false;
    }
    M.Motel={};
    assert(B.Record(1,true) && B.Page==93);
    Hidden();NoPin();
    assert(Starts==24 && Done==Starts && Blocked==12 && Jams>0 && Brace>0 && Pull>0);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Starts,Brace,Pull,Blocked,Jams,Done);
}
}

int main()
{
    std::puts("width,height,hz,frames,starts,brace_window,pull_window,blocked,jam,done");
    for (int Hz:{30,60,120})
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz);
}
