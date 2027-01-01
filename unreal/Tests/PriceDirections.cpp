#define P35_PRICE_DIRECTIONS
#include "DawnDirections.cpp"
#include "PriceReview.h"
#include "PriceHud.inl"

int main()
{
    namespace X=PosadkaWharf;
    using P=PosadkaPrice::Phase;
    using Hero=PosadkaStory::Hero;
    std::puts("width,height,hz,frames,choices,window,matched,review");
    for (int Hz:{30,60,120})
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Price;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Choices=0,Window=0,Hits=0,Review=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.PriceDirection(M,V.Active() ? 0.f:Top,W,H);
            ++Frames;
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЦЕНА ПОРУЧЕНИЯ"));
            else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
        };
        Canvas.PriceDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=PriceReview::Book(0);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Кабинет Гоши"));
        const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
        const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Canvas.Lines.size()==1 && Near(Canvas.Lines.back().A,End));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        C.Forward={1.,0.,0.};
        C.Location={100.*X::Venue.X,100.*(X::Venue.Y-10.),0.};
        Draw("на карте");
        assert(Canvas.Has("10.0 м") && Canvas.Lines.size()==3 && Near(Canvas.Lines[0].B,{494.,Top+65.}));
        C.Location.Y=100.*(X::Venue.Y-X::Radius-.001);
        Draw("на карте");
        C.Location.Y+=.2;
        M.Story.Lead=Hero::Utyug;
        Draw("Tab    Передать руль Царёву");assert(Canvas.Lines.empty());
        C.Speed.X=29.;Draw("Остановись");C.Speed.X=0.;
        C.Location.Y=100.*X::Venue.Y;
        M.Story.Lead=Hero::Tsarev;
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Войти к Гоше");assert(Canvas.Lines.empty() && Canvas.Has("0.0 м"));
        M.bPriceMissing=true;Draw("Проверь");M.bPriceMissing=false;
        M.PriceOrder={true,false,false,1};Draw("Продолжить");assert(Canvas.Has("Начать заново"));
        C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
        M.PriceOrder.Heard=true;Draw("без дежурного");
        M.PriceOrder.Matched=true;Draw("Связь с причалом открыта");
        M.PriceOrder={};
        B=PriceReview::Book(1);Draw("Диск остался на виду");
        B=PriceReview::Book(2);Draw("готов записать Батю");
        for (int Plan=1;Plan<=PriceReview::Plans;++Plan)
        {
            B=PriceReview::Book(PriceReview::Signal(Plan));
            M.Motel=PriceReview::Start(Plan);
            for (int Tick=0;Tick<PriceReview::Ticks;Tick+=120/Hz)
            {
                assert(M.Story.Lead==Hero::Tsarev && V.Signal==B.WharfSignal);
                if (V.Ready())
                {
                    Draw("Подтвердить");
                    assert(Canvas.Has("Tab    Изменить выбор"));
                    assert(Canvas.Has("Доверие +1")==(B.WharfSignal==2 && V.Pick==1));
                    assert(Canvas.Has("Дежурный слышал")==PriceReview::Hit(Plan));
                    assert(Canvas.Has("БАТЯ УШЁЛ")==(PriceReview::Choice(Plan)==2));
                    ++Review;
                }
                else if (V.Now==P::Choice)
                {
                    Draw("Отпустить Батю");
                    assert(B.OptionsNow().Count()==2 && Canvas.Has(B.OptionsNow().Label(1)));
                    ++Choices;
                }
                else if (V.Now==P::Listen)
                {
                    if (V.Matched) {Draw(V.T<V.Hit+.12 ? "Соединяемся":"Линия открыта");++Hits;}
                    else if (V.Window()) {Draw("E    Открыть связь");++Window;}
                    else Draw(V.T+1.e-6>=4.10 ? "Вызов пропущен":V.Early>0. ? "Рано":"На втором звонке");
                    // Оба звонка и границы окна различимы с выключенным звуком.
                    const auto At=[&](double T){return (W-788.)*.5+766.*T/5.4;};
                    const auto& K=Canvas.Boxes;
                    assert(K.size()==(V.Matched ? 9u:8u));
                    assert(std::abs(K[3].X-At(3.25))<.001 && std::abs(K[3].X+K[3].W-At(4.10))<.001);
                    assert(std::abs(K[5].X+1.-At(1.05))<.001 && std::abs(K[6].X+1.-At(3.45))<.001);
                    assert(std::abs(K.back().X+1.-At(V.T))<.001);
                    if (V.Matched) assert(std::abs(K[7].X+3.-At(V.Hit))<.001);
                }
                else
                {
                    Draw(V.Say().Text);
                    assert(Canvas.Has(V.Say().Actor==PosadkaPrice::Voice::Batya ? "БАТЯ":
                           V.Say().Actor==PosadkaPrice::Voice::Gosha ? "ГОША":
                           V.Say().Actor==PosadkaPrice::Voice::Utug ? "УТЮГ":"ЦАРЁВ"));
                    assert(Canvas.Has("ПРИЧАЛ НА СВЯЗИ")==(V.Now==P::After && V.Matched && V.T<15.));
                }
                PriceReview::Next(M.Motel,Plan,Tick,Hz);
            }
            assert(V.Ready());
            V.Advance(1./Hz,0,false,true);
            Draw("Отпустить Батю");
            assert(!Canvas.Has("Подтвердить") && !V.Matched);
        }
        M.Motel=PriceReview::At(1,34.05);
        V.Advance(1./Hz,0,true);
        Draw("Рано");
        V.Advance(4.,0,false);
        Draw("ПОВТОР");
        M.Motel={};
        assert(B.Record(1,true) && B.Page==85);
        Canvas.Reset();Canvas.PriceDirection(M,Top,W,H);
        assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
        assert(Review==36*Hz && Choices==36*Hz && Window>0 && Hits>0);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Window,Hits,Review);
    }
}
