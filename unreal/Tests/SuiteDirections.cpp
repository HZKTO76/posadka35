// №60. Реальная отрисовка карты и подсказок на подмене Canvas.
#define P35_SUITE_DIRECTIONS
#include "DawnDirections.cpp"
#include "SuiteHud.inl"
#include "SuiteReview.h"

int main()
{
    namespace X=PosadkaSuite;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,signals,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Suite;
        auto& O=M.SuiteOrder;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.SuiteDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==60);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЛЮКСА"));
            ++Frames;
        };
        const auto Pin=[&]()
        {
            Canvas.Map(M,W,H);
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const auto Q=X::Venue;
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
        Canvas.SuiteDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=SuiteReview::Book(1);Pin();
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Стрелка");assert(Canvas.Lines.size()==3 && Canvas.Has("Читка"));
        M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти вдвоём");assert(Canvas.Lines.empty());
        M.bSuiteMissing=true;Draw("недоступна");M.bSuiteMissing=false;
        O={1,0,true,0};Draw("вторая карта");Pin();
        O.Seen=3;Draw("Обе карты");O.Pick=1;Draw("на двоих");O.Pick=2;Draw("403 и 704");O={};
        for (int Plan:{1,2})
        {
            M.Motel=SuiteReview::Start(Plan);
            int KnockFrames=0;
            for (int I=0;I<120*SuiteReview::Length;I+=120/Hz)
            {
                const bool Lead=Plan==1 && V.Now==P::Support && V.T+1.e-6<.9;
                if (Lead) ++KnockFrames;
                Draw(Lead ? "Два стука":V.Audible() ? V.Say().Text:V.Ready() ? "К машине":V.Now==P::Desk ?
                    (V.Utug ? "Как Вика":"фамилию"):V.Now==P::Choose ? "Где ночуем":
                    V.Tapping ? "зелёной зоне":"Первый удар");
                assert(Canvas.Has("Два стука по столу")==Lead);
                if (Lead) assert(!Canvas.Has("Слышишь?") && !Canvas.Has("УТЮГ"));
                assert(Canvas.Has("Сменить номер")==(V.Now==P::Review));
                if (V.Now==P::Signal)
                {
                    assert(Canvas.Boxes.size()==5);
                    const auto& Band=Canvas.Boxes[3];const auto& Mark=Canvas.Boxes[4];
                    const bool Inside=Mark.X+2>=Band.X && Mark.X+2<=Band.X+Band.W;
                    assert(V.OnBeat()==Inside);
                    auto Press=V;
                    Press.Advance(1./Hz,0,true);
                    assert((Press.Now==P::Support && Press.Helped)==Inside);
                    Green+=Inside;
                }
                SuiteReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(KnockFrames==(Plan==1 ? Hz*9/10:0));
            const auto Ready=V;
            for (bool Switch:{false,true})
            {
                V=Ready;V.Cut(P::Review);
                V.Advance(1./Hz,Switch ? 0:1,false,Switch);
                Draw("После ответа");
                assert(Canvas.Has(Switch ? "Сменить номер":"Повторить ночь"));
                assert(Canvas.Has(V.Say().Text) && V.Progress()==Ready.Progress());
            }
            V=Ready;
            assert(V.Ready() && V.Helped && V.Pick==Plan && Green>0);++Hits;
            V.Advance(1./Hz,1,false);Draw(V.Say().Text);assert(!V.Reply);
            for (int K=0;K<8*Hz;++K) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);V.Advance(1./Hz,0,true);Draw("Повторить ритм");
            V.Advance(1./Hz,2,false);
            for (int K=0;K<13*Hz;++K) V.Advance(1./Hz,0,false);
            Draw("дату");V.Advance(1./Hz,0,false,true);Draw("Где ночуем");
            assert(!V.Reply && !V.Pick && !V.Helped && V.Seen==3);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
