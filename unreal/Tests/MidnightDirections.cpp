// Подсказки на маршруте, два героя, адрес, расходы и шкала микрофона.
#define P35_MIDNIGHT_DIRECTIONS
#include "DawnDirections.cpp"
#include "MidnightHud.inl"
#include "MidnightReview.h"

int main()
{
    namespace X=PosadkaMidnight;
    using P=X::Phase;
    std::puts("width,height,hz,frames,light_frames,valid,phone_frames");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Midnight;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Lights=0,Green=0,Phone=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.MidnightDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЗАЯВКИ ДО ПОЛУНОЧИ"));
            ++Frames;
        };
        Canvas.MidnightDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=MidnightReview::Book(1);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Гараж БПАН"));
        const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
        const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Утюгу");M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
        Draw("Карта");assert(Canvas.Lines.size()==3);
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти");assert(Canvas.Lines.empty());
        M.MidnightOrder={3,2,0,true,false,0};
        Draw("Царёву");M.Story.Lead=PosadkaStory::Hero::Tsarev;Draw("Вернуться");
        M.bMidnightMissing=true;Draw("Проверь");M.bMidnightMissing=false;
        for (int Plan=1;Plan<=4;++Plan)
        {
            M.MidnightOrder={};
            B=MidnightReview::Book(Plan);
            M.Motel=MidnightReview::Start(Plan);
            for (int I=0;I<120*MidnightReview::Length;I+=120/Hz)
            {
                M.Story.Lead=V.Tsarev ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
                Draw(V.Now==P::Desk ? "Сверь":V.Now==P::Switch ? "Передать":
                    V.Now==P::Choose ? "полосы":V.Now==P::Count ? "голосовое":
                    V.CanRetry() ? "помочь":V.Ready() ? "Подтвердить":V.Say().Text);
                if (V.Now==P::Choose)
                    assert(Canvas.Has(V.Club!=1 ? "свой клуб":V.Warned ? "за счёт":"50 000"));
                if (V.Now==P::Count)
                {
                    ++Lights;Green+=V.Window();
                    assert(Canvas.Has("Сейчас")==(!V.Auto && V.Window()));
                    auto Press=V;Press.Advance(1.f/Hz,0,true);
                    assert((Press.Sent==1)==Canvas.Has("Сейчас"));
                }
                Phone+=Canvas.Has("ГРОМКАЯ СВЯЗЬ");
                MidnightReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==MidnightReview::Pick(Plan) && V.Sent==MidnightReview::Sent(Plan));
        }
        B=MidnightReview::Book(2);B.Choice[69]=1;
        V.Begin(B,{3,2,0,true,false,0});
        for (int F=0;F<8*Hz;++F) V.Advance(1./Hz,0,false);
        Draw("за счёт");
        M.bMidnightMissing=true;
        V.Begin(B,{3,2,0,false,false,0});Draw("Tab    Повторить передачу");
        V.Begin(B,{3,2,1,true,false,1});
        for (int F=0;F<12*Hz;++F) V.Advance(1./Hz,0,false);
        assert(V.Ready());Draw("E    Подтвердить");
        assert(Phone==12*Hz/5 && Green>=4*Hz/5);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Lights,Green,Phone);
    }
}
