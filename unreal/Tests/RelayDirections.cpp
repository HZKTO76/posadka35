// Подсказки на маршруте, вызов по рации и подтверждение сигнала.
#define P35_RELAY_DIRECTIONS
#include "DawnDirections.cpp"
#include "RelayHud.inl"
#include "RelayReview.h"

int main()
{
    namespace X=PosadkaRelay;
    using P=X::Phase;
    std::puts("width,height,hz,frames,light_frames,valid,radio_frames");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Relay;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Lights=0,Green=0,Radio=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.RelayDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("СЛИШКОМ ГРОМКО"));
            ++Frames;
        };
        Canvas.RelayDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=RelayReview::Book(1);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Проходная «Сосен»"));
        const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
        const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.Story.Lead=PosadkaStory::Hero::Utyug;Draw("Царёву");M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
        Draw("Карта");assert(Canvas.Lines.size()==3);
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти");assert(Canvas.Lines.empty());
        M.RelayOrder={true,false,false,false,0};Draw("Вернуться");
        M.bRelayMissing=true;Draw("Проверь");M.bRelayMissing=false;
        for (int Plan=1;Plan<=4;++Plan)
        {
            M.RelayOrder={};
            B=RelayReview::Book(Plan);
            M.Motel=RelayReview::Start(Plan);
            for (int I=0;I<120*RelayReview::Length;I+=120/Hz)
            {
                Draw(V.Now==P::Dial ? "Поймай":V.Now==P::Choose ? "Перебить":
                    V.Now==P::Listen ? V.Auto ? "настраивает":V.Band!=V.Code ? "Прервать приём":V.Window() ? "Ответить":"Подтвердить":
                    V.CanRetry() ? "Выбрать":V.Ready() ? "Подтвердить":V.Say().Text);
                if (V.Now==P::Listen)
                {
                    ++Lights;Green+=V.Window();
                    assert(Canvas.Has("сейчас")==(!V.Auto && V.Window()));
                    auto Press=V;Press.Advance(1.f/Hz,0,true);
                    assert((Press.Locked && !Press.Assisted)==Canvas.Has("сейчас"));
                    assert(Canvas.Has("Помехи")==(V.Band!=V.Code));
                    assert(Canvas.Has("Два стука")==(V.Band==V.Code && V.T>=1.4-1.e-6));
                }
                const auto Actor=V.Say().Actor;
                const bool OnRadio=Actor==X::Voice::Anton || Actor==X::Voice::Bpanchik;
                assert(Canvas.Has("РАЦИЯ")==OnRadio);
                Radio+=OnRadio;
                RelayReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==RelayReview::Pick(Plan) && V.Assisted==(Plan==3));
        }
        assert(Green==6*Hz/5+1 && Radio==264*Hz/5);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Lights,Green,Radio);
    }
}
