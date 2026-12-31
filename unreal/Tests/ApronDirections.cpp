#define P35_APRON_DIRECTIONS
#include "DawnDirections.cpp"
#include "ApronHud.inl"
#include "ApronReview.h"

int main()
{
    namespace X=PosadkaApron;
    using P=X::Phase;
    std::puts("width,height,hz,frames,light_frames,valid,radio_frames");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Apron;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Lights=0,Green=0,Radio=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.ApronDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("МУЗЫКУ ВЫКЛЮЧИ"));
            ++Frames;
        };
        Canvas.ApronDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=ApronReview::Book(1);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Перрон «Сосен»"));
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
        M.ApronOrder={true};Draw("Вернуться");
        M.bApronMissing=true;Draw("Проверь");M.bApronMissing=false;
        for (int Plan=1;Plan<=4;++Plan)
        {
            M.ApronOrder={};
            B=ApronReview::Book(Plan);
            M.Motel=ApronReview::Start(Plan);
            for (int I=0;I<120*ApronReview::Length;I+=120/Hz)
            {
                Draw(V.Now==P::Choose ? (V.City ? "бригаду":"стоянке"):
                    V.Now==P::Guide ? V.Side ? "Проход закрыт":"Покажи":
                    V.Now==P::Turn ? "разворачивает":V.Now==P::Standby ? "наушники":
                    V.Now==P::Signal ? V.Window() ? "сейчас":V.T>=X::LightOff ? "тонет":"Следи":
                    V.Ready() ? "Подтвердить":V.Say().Text);
                if (V.Now==P::Signal)
                {
                    ++Lights;Green+=V.Window();
                    assert(Canvas.Has("сейчас")==V.Window());
                }
                if (V.Now==P::Choose)
                {
                    assert(Canvas.Has("колонну")==(V.Convoy() && V.Notice==1));
                    assert(Canvas.Has("в чат")==(V.Convoy() && V.Notice==2));
                }
                if (V.Ready()) assert(Canvas.Has("передать отцу")==(V.Mute==1));
                const auto Actor=V.Say().Actor;
                const bool OnRadio=Actor==X::Voice::Utug || Actor==X::Voice::Bpanchik;
                assert(Canvas.Has("РАЦИЯ")==OnRadio);
                Radio+=OnRadio;
                ApronReview::Next(M.Motel,Plan,I,Hz);
            }
            assert(V.Ready() && V.Pick==ApronReview::Pick(Plan) && V.Right());
        }
        assert(Green==2*(Hz*2/5+(21*Hz+19)/20) && Radio==336*Hz/5);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Lights,Green,Radio);
    }
}
