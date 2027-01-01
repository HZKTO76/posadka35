#define P35_ROOF_DIRECTIONS
#include "DawnDirections.cpp"
#include "RoofReview.h"
#include "PosadkaRoofStage.h"
#include "RoofHud.inl"

int main()
{
    namespace X=PosadkaGrace;
    using P=PosadkaRoof::Phase;
    using Hero=PosadkaStory::Hero;
    std::puts("width,height,hz,frames,choices,window,matched,review,flag_checks");
    for (int Hz:{30,60,120})
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Roof;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Choices=0,Window=0,Hits=0,Review=0,Flags=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.RoofDirection(M,V.Active() ? 0.f:Top,W,H);
            ++Frames;
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ВЫШЕ ТОЛЬКО КРЫША"));
            else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
        };
        Canvas.RoofDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=RoofReview::Book(0);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Крыша башни"));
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
        for (auto Driver:{Hero::Tsarev,Hero::Utyug})
        {
            M.Story.Lead=Driver;
            Draw(Driver==Hero::Utyug ? "E    На крышу за Утюга":"E    На крышу за Царёва");
            assert(Canvas.Lines.empty() && Canvas.Has(Driver==Hero::Utyug ? "сядет Царёв":"сядет Утюг"));
            C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        }
        C.Location.Y=100.*X::Venue.Y;
        M.bRoofMissing=true;Draw("Проверь");M.bRoofMissing=false;
        M.RoofOrder={true,true,true,false,false,0};Draw("Продолжить");
        assert(Canvas.Has("Начать заново") && Canvas.Has("0.0 м"));
        C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
        M.RoofOrder.Heard=true;Draw("Порыв заглушил");
        M.RoofOrder.Matched=true;Draw("расслышать разговор");
        M.RoofOrder={};
        B=RoofReview::Book(1);Draw("Рому можно предупредить");
        for (int Plan=1;Plan<=RoofReview::Plans;++Plan)
        {
            B=RoofReview::Book(RoofReview::Signal(Plan));
            M.Motel=RoofReview::Start(Plan);
            M.Story.Lead=V.Partner ? Hero::Utyug:Hero::Tsarev;
            for (int Tick=0;Tick<RoofReview::Ticks;Tick+=120/Hz)
            {
                assert((M.Story.Lead==Hero::Utyug)==V.Partner && V.Signal==RoofReview::Signal(Plan));
                if (V.Ready())
                {
                    Draw("Подтвердить");
                    assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has("два коротких свистка")==RoofReview::Hit(Plan));
                    assert(Canvas.Has("Доверие +1")==(V.Pick==3) && Canvas.Has("ПОД БАШНЕЙ")==(V.Pick==2));
                    ++Review;
                }
                else if (V.Now==P::Choice)
                {
                    Draw("КЛЮЧИ ОТ ЧИТЫРКИ");
                    assert(Canvas.Has(V.Partner ? "УТЮГ":"ЦАРЁВ"));
                    const auto Menu=B.OptionsNow();
                    assert(Menu.Count()==2+int(B.GraceTape));
                    for (int I=1;I<=Menu.Count();++I) assert(Canvas.Has(Menu.Label(I)));
                    assert(Canvas.Has("3    ")==B.GraceTape);
                    ++Choices;
                }
                else if (V.Now==P::Listen)
                {
                    if (V.Matched) {Draw("Люк держится");++Hits;}
                    else if (V.Window()) {Draw("E    Прижми фиксатор сейчас");++Window;}
                    else if (V.CanRetry()) Draw("Поймать порыв");
                    else Draw("Лента вытянется");
                    const auto At=[&](double T){return (W-788.)*.5+600.*T/5.4;};
                    const auto& K=Canvas.Boxes;
                    assert(K.size()==(V.Hit>=0. ? 9u:8u));
                    assert(std::abs(K[3].X-At(3.3))<.001 && std::abs(K[3].X+K[3].W-At(4.1))<.001);
                    assert(std::abs(K[K.size()-3].X+1.-At(V.Hit>=0. ? V.Hit:V.T))<.001);
                    if (V.Hit>=0.) assert(std::abs(K[5].X+3.-At(V.Hit))<.001);
                    const auto& Flag=Canvas.Lines;
                    assert(Flag.size()==6 && Near(Flag.front().A,{K[K.size()-2].X+2.,K[K.size()-2].Y+9.}));
                    for (size_t I=1;I<Flag.size();++I) assert(Near(Flag[I-1].B,Flag[I].A));
                    const auto D=Flag.back().B-Flag.front().A;
                    assert(std::abs(std::hypot(D.X,D.Y)-120.)<.0001);
                    assert(std::abs(std::atan2(-D.Y,D.X)*180./std::numbers::pi-PosadkaRoof::Pitch(V,PosadkaRoof::Streamer))<.0001);
                    if (V.Window()) assert(std::abs(D.Y)<12.);
                    ++Flags;
                }
                else
                {
                    Draw(V.Say().Text);
                    using Voice=PosadkaRoof::Voice;
                    const auto Who=V.Say().Actor;
                    assert(Canvas.Has(Who==Voice::Gosha ? "ГОША":Who==Voice::LugMug ? "ЛУГ МУГ":
                                      Who==Voice::Utug ? "УТЮГ":Who==Voice::Roma ? "РОМА":"ЦАРЁВ"));
                    assert(Canvas.Has("ПО ТЕЛЕФОНУ")==(Who==Voice::Roma));
                }
                RoofReview::Next(M.Motel,Plan,Tick,Hz);
            }
            assert(V.Ready() && V.Matched==RoofReview::Hit(Plan));
            V.Advance(1./Hz,0,false,true);
            Draw("КЛЮЧИ ОТ ЧИТЫРКИ");
            assert(!Canvas.Has("Подтвердить") && V.Matched==RoofReview::Hit(Plan) && !V.Pick);
        }
        // Один длинный кадр не расходует повтор. Повтор после ручного промаха только один.
        for (int Plan:{1,19})
        {
            B=RoofReview::Book(RoofReview::Signal(Plan));
            M.Motel=RoofReview::At(Plan,18.);
            M.Story.Lead=V.Partner ? Hero::Utyug:Hero::Tsarev;
            V.Advance(1./Hz,0,true);Draw("Рано");
            V.Advance(4.,0,false);Draw("ПОВТОР");
            for (int Try:{0,1})
            {
                for (int I=0;I<3*Hz;++I) V.Advance(1./Hz,0,false);
                V.Advance(1./Hz,0,true);
                Draw(!Try ? "Поймать порыв":"ничего не слышно");
                assert(Canvas.Has("ВТОРАЯ ПОПЫТКА")==bool(Try));
                assert(V.Hit>=0. && !V.Matched);
                V.Advance(1./Hz,0,false,true);
                assert(V.Retried && (V.Hit<0.)==!Try);
            }
        }
        M.Motel={};
        assert(B.Record(1,true) && B.Page==87);
        Canvas.Reset();Canvas.RoofDirection(M,Top,W,H);
        assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
        assert(Review==40*Hz && Choices==40*Hz && Window>0 && Hits>0 && Flags==108*Hz);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Window,Hits,Review,Flags);
    }
}
