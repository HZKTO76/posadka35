#define P35_GIFT_DIRECTIONS
#include "DawnDirections.cpp"
#include "GiftReview.h"
#include "GiftHud.inl"

int main()
{
    namespace X=PosadkaLine;
    using P=PosadkaGift::Phase;
    using Hero=PosadkaStory::Hero;
    std::puts("width,height,hz,frames,choices,window,matched,review");
    for (int Hz:{30,60,120})
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Gift;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Choices=0,Window=0,Hits=0,Review=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.GiftDirection(M,V.Active() ? 0.f:Top,W,H);
            ++Frames;
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ГОСТИНЕЦ ОТ БАТИ"));
            else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
        };
        Canvas.GiftDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=GiftReview::Book(true,false,0);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Привал"));
        const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
        const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Canvas.Lines.size()==1 && Near(Canvas.Lines.back().A,End));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        M.Story.Lead=Hero::Tsarev;
        Draw("Tab    Передать руль Утюгу");
        C.Speed.X=29.;Draw("Остановись");C.Speed.X=0.;
        M.Story.Lead=Hero::Utyug;
        C.Forward={1.,0.,0.};
        C.Location={100.*X::Venue.X,100.*(X::Venue.Y-10.),0.};
        Draw("на карте");
        assert(Canvas.Has("10.0 м") && Canvas.Lines.size()==3 && Near(Canvas.Lines[0].B,{494.,Top+65.}));
        C.Location.Y+=1000.;
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Подойти к окну");assert(Canvas.Lines.empty());
        M.bGiftMissing=true;Draw("Проверь");M.bGiftMissing=false;
        M.GiftOrder={true,false,false,1};Draw("Продолжить");assert(Canvas.Has("Начать заново"));
        C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
        M.GiftOrder={};
        for (int Plan=1;Plan<=GiftReview::Plans;++Plan)
        {
            B=GiftReview::Book(GiftReview::Tape(Plan),GiftReview::Sample(Plan),GiftReview::Road(Plan));
            M.Motel=GiftReview::Start(Plan);
            for (int Tick=0;Tick<GiftReview::Ticks;Tick+=120/Hz)
            {
                if (V.Ready())
                {
                    Draw("Подтвердить");
                    assert(Canvas.Has("Доверие +1")==GiftReview::Hit(Plan));
                    ++Review;
                }
                else if (V.Now==P::Choice)
                {
                    Draw("Оставить Рому");
                    assert(Canvas.Has("Передать Роме")==V.Tape);++Choices;
                }
                else if (V.Now==P::Listen)
                {
                    if (V.Matched) {Draw("погоди");++Hits;}
                    else if (V.Window()) {Draw("Отметить");++Window;}
                    else Draw(V.T<3.52 ? "звякнет":"Не разобрать");
                }
                else
                {
                    Draw(V.Say().Text);
                    assert(Canvas.Has(V.Say().Actor==PosadkaGift::Voice::Batya ? "БАТЯ":
                           V.Say().Actor==PosadkaGift::Voice::Roma ? "РОМА":
                           V.Say().Actor==PosadkaGift::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
                }
                GiftReview::Next(M.Motel,Plan,Tick,Hz);
            }
        }
        assert(Review==30*Hz && Choices==30*Hz && Window>0 && Hits>0);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Window,Hits,Review);
    }
}
