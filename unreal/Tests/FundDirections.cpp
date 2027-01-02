// №59. Тот же блок карты и Canvas-команды, что в игровом модуле.
#define P35_FUND_DIRECTIONS
#include "DawnDirections.cpp"
#include "FundHud.inl"
#include "FundReview.h"

int main()
{
    namespace X=PosadkaFund;
    using Hero=PosadkaStory::Hero;
    static_assert(PosadkaChapters::Cards[59].Role=='T');
    std::puts("width,height,hz,frames,pins,signals,green");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Pool;
        auto& O=M.FundOrder;
        auto& S=M.FundSignal;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.FundDirection(M,V.Active() ? 0.f:Top,W,H);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==59);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ОБЩАК"));
            ++Frames;
        };
        const auto Pin=[&]()
        {
            Canvas.Map(M,W,H);
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            const auto Q=O.Trip ? X::Stadium:X::Venue;
            const FVector2D P{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
            assert(Canvas.Messages.size()==1 && Canvas.Has(O.Trip ? "Стадион":"Гараж БПАН"));
            const auto Way=X::Road::Path(O);
            assert(Canvas.Lines.size()==Way.size() && Near(Canvas.Lines.back().A,P) && Canvas.Occupied.Intersects(P,{0.,0.}));
            for (size_t I=0;I+1<Way.size();++I)
            {
                const FVector2D A{(W-314.)*.5+(19200.-100.*Way[I].Y)*Scale,(H+8.)*.5+(12115.+100.*Way[I].X)*Scale};
                assert(Near(Canvas.Lines[I].A,A));
            }
            ++Pins;
        };
        Canvas.FundDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=FundReview::Book(1);Pin();
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Стрелка");assert(Canvas.Lines.size()==3 && Canvas.Has("Читка"));
        M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Разделить");assert(Canvas.Lines.empty());
        O={3,1,0,false,true,0};Pin();Draw("Передай руль Утюгу");
        M.RightHero=false;M.Story.Lead=Hero::Utyug;Draw("Стрелка по маршруту");
        C.Location={X::Stadium.X*100.,X::Stadium.Y*100.,0.};
        Draw("Начать перекличку");assert(Canvas.Lines.empty());
        S.Step(O,1./Hz,0,true);S.Step(O,1./Hz,2,false);Draw("Повторить");
        S.Step(O,1./Hz,0,true);
        for (int J=0;J<3;++J)
        {
            const int Count=1+int(std::floor((S.Beat(J)+S.Window)*Hz));
            for (int F=0;F<Count;++F)
            {
                Draw("зелёной зоне");assert(Canvas.Boxes.size()==4);
                const auto& Band=Canvas.Boxes[2];const auto& Mark=Canvas.Boxes[3];
                if (Mark.X+2>=Band.X && Mark.X+2<=Band.X+Band.W)
                {
                    assert(S.OnBeat(J));++Green;
                }
                else assert(!S.OnBeat(J));
                auto Test=S;
                auto Order=O;
                assert(Test.Step(Order,1./Hz,S.Button(J),false)==S.OnBeat(J));
                const bool Last=F==Count-1;
                assert(S.Step(O,1./Hz,Last ? S.Button(J):0,false)==Last);
            }
            ++Hits;
        }
        assert(!O.Trip && O.Rally && Green>0);Pin();Draw("Передай руль Царёву");
        M.Story.Lead=Hero::Tsarev;M.RightHero=true;Draw("450 тыс.");
        for (int Plan=1;Plan<=3;++Plan)
        {
            M.Motel=FundReview::Start(Plan);
            for (int I=0;I<120*FundReview::Length;I+=120/Hz)
            {
                Draw(V.Audible() ? V.Say().Text:V.Ready() ? "Подтвердить":
                    V.Now==X::Phase::Bench ? "Осмотреть":V.Rally ? "Клуб со взносами":"За взносами");
                if (V.Ready()) assert(Canvas.Has(std::to_string(V.Amount()/1000).c_str()));
                assert(Canvas.Has("Передумать")==(V.Now==X::Phase::Review));
                FundReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready());
            M.Motel=FundReview::At(Plan,28.);
            assert(V.Now==X::Phase::Review && V.Audible());
            V.Advance(1./Hz,1,false);
            Draw("К выбору после ответа");
            assert(Canvas.Has(V.Say().Text) && !Canvas.Has("Передумать"));
        }
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
