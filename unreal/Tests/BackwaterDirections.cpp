#define P35_BACKWATER_DIRECTIONS
#include "DawnDirections.cpp"
#include "BackwaterHud.inl"
#include "BackwaterReview.h"

int main()
{
    namespace X=PosadkaBackwater;
    using P=X::Phase;
    std::puts("width,height,hz,frames,light_frames,valid,radio_frames");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Backwater;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Lights=0,Green=0,Radio=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.BackwaterDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ВМЕСТО ВЗЛЁТА"));
            ++Frames;
        };
        Canvas.BackwaterDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=BackwaterReview::Book(1);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Борт Антона"));
        const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
        const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.Story.Lead=PosadkaStory::Hero::Tsarev;Draw("Утюгу");M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
        Draw("Карта");assert(Canvas.Lines.size()==3);
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти");assert(Canvas.Lines.empty());
        M.BackwaterOrder={true};Draw("Вернуться");
        M.bBackwaterMissing=true;Draw("Проверь");M.bBackwaterMissing=false;
        for (int Plan=1;Plan<=4;++Plan)
        {
            M.BackwaterOrder={};
            B=BackwaterReview::Book(Plan);
            M.Motel=BackwaterReview::Start(Plan);
            for (int I=0;I<120*BackwaterReview::Length;I+=120/Hz)
            {
                Draw(V.Now==P::Course ? (V.Side ? "крыши":"от домов"):
                    V.Now==P::Level ? (V.Aligned() ? "Зафиксируй":V.Roll>0. ? "Удерживай 1":"Удерживай 2"):
                    V.Now==P::Brace ? (V.Braced ? "ниже":V.Window() ? "сейчас":"Следи"):
                    V.Ready() ? "Подтвердить":V.Say().Text);
                if (V.Now==P::Brace)
                {
                    ++Lights;Green+=V.Window();
                    assert(Canvas.Has("сейчас")==(!V.Braced && V.Window()));
                    assert(Canvas.Has("Колонна")==V.Convoy);
                }
                if (V.Ready()) assert(Canvas.Has("спасательный круг")==(V.Pick==2));
                const bool OnRadio=V.Say().Actor==X::Voice::Tsarev;
                assert(Canvas.Has("РАЦИЯ")==OnRadio);
                Radio+=OnRadio;
                BackwaterReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==(Plan%2 ? 1:2) && V.Right());
        }
        const auto FramesAt=[&](int Ms){return (Ms*Hz+999)/1000;};
        assert(Green==2*(2*FramesAt(1450)-FramesAt(450)-FramesAt(650)) && Radio==144*Hz/5);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Lights,Green,Radio);
    }
}
