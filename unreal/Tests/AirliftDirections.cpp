// Реальные команды карты и подсказок №69, без шрифтов и окна UE.
#define P35_AIRLIFT_DIRECTIONS
#include "DawnDirections.cpp"
#include "AirliftHud.inl"
#include "AirliftReview.h"

int main()
{
    namespace X=PosadkaAirlift;
    using P=X::Phase;
    std::puts("width,height,hz,frames,pins,beat_frames,valid");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Airlift;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Pins=0,Hits=0,Green=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.AirliftDirection(M,V.Active() && !V.Road() ? 0.f:Top,W,H);
            if (!Canvas.Has(Word)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Word);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word) && B.Page==69);
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("БЕЗ ПОСАДОЧНОГО"));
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
        Canvas.AirliftDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=AirliftReview::Book(1);
        Pin(X::Yard,"Автобаза",std::size(X::RouteYard));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.RightHero=false;Draw("Утюг");M.RightHero=true;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        Draw("Карта");assert(Canvas.Lines.size()==3);
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        C.Location={100.*X::Yard.X,100.*X::Yard.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Подобрать Бпанчика");assert(Canvas.Lines.empty());
        for (int Plan=1;Plan<=4;++Plan)
        {
            B=AirliftReview::Book(Plan);
            M.AirliftOrder={};V.Begin(B,{});
            for (int Step=0;Step<2;++Step)
            {
                for (int I=0;I<36*Hz/5;++I)
                {
                    assert(V.Road());
                    Draw(V.Say().Text);
                    V.Advance(1./Hz,0,false);
                }
                M.AirliftOrder=V.Progress();
                assert(!V.Active() && V.Aboard);
                Pin(X::Field,"Сосны",std::size(X::RouteField));
                if (!Step) V.Begin(B,M.AirliftOrder);
            }
            C.Location={100.*X::Field.X,100.*X::Field.Y,0.};
            M.AirliftOrder.Heard=false;Draw("Дослушай");assert(!Canvas.Has("К окну диспетчера"));
            M.AirliftOrder.Heard=true;
            M.bAirliftMissing=true;Draw("недоступна");M.bAirliftMissing=false;
            Draw("К окну диспетчера");
            M.Motel=AirliftReview::Start(Plan);
            for (int I=0;I<120*AirliftReview::Length;I+=120/Hz)
            {
                Draw(V.Now==P::Sweep ? "Гнездо":V.Ready() ? "Подтвердить":
                     V.Now==P::Choose ? "Промолчать":V.Say().Text);
                if (V.Now==P::Sweep)
                {
                    ++Hits;Green+=V.Window();
                    assert(Canvas.Has("Сейчас!")==V.Window() && Canvas.Boxes.size()==7);
                    auto Press=V;Press.Advance(1.f/Hz,0,true);
                    assert(Press.Copy==Canvas.Has("Сейчас!"));
                    const auto& Zone=Canvas.Boxes[5];const auto& Mark=Canvas.Boxes[6];
                    assert(V.Window()==(Mark.X+2>=Zone.X-.01 && Mark.X+2<=Zone.X+Zone.W+.01));
                }
                if (V.Now==P::Choose) assert(Canvas.Has("Показать копию")==V.Copy);
                AirliftReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==AirliftReview::Pick(Plan) && V.Copy==(Plan!=4));
            V.Begin(B,{true,true,true});V.Advance(1./Hz,0,true);
            assert(V.Now==P::Miss);Draw("Съехала");
            for (int J=0;J<12*Hz/5;++J) V.Advance(1./Hz,0,false);
            Draw("помочь");V.Advance(1./Hz,3,false);Draw("держит");
        }
        assert(Hits==5*Hz && Green>=4*Hz/5);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Pins,Hits,Green);
    }
}
