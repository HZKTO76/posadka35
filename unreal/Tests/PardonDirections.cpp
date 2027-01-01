#define P35_PARDON_DIRECTIONS
#include "DawnDirections.cpp"
#include "PardonReview.h"
#include "PardonHud.inl"

namespace
{
namespace X=PosadkaPardon;
using P=X::Phase;
// Начинаем с остановки у стадиона. Кинематика и зазоры проверены в PardonRoad.py.
static_assert(X::Route.front().X==PosadkaRocco::Venue.X && X::Route.front().Y==PosadkaRocco::Venue.Y);
void Direction(int W,int H,int Hz)
{
    APosadkaMode M(1);
    APosadkaHud Canvas(W,H);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Pardon;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Scan=0,Hand=0,Clues=0,Raid=0,Loads=0,Review=0,Arrows=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.PardonDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЗВОНОК БЕЗ СИРЕН"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.PardonDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=PardonReview::Book(1);
    using Hero=PosadkaStory::Hero;
    M.Story.Lead=Hero::Tsarev;
    Canvas.Map(M,W,H);
    assert(Canvas.Messages.size()==1 && Canvas.Has("Октябрьская площадь"));
    const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
    const auto Project=[&](const auto& Q)
    {
        return FVector2D{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,(H+8.)*.5+(12115.+100.*Q.X)*Scale};
    };
    assert(Canvas.Lines.size()==X::Route.size() && Near(Canvas.Lines.back().A,Project(X::Venue)));
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto& L=Canvas.Lines[I-1];
        assert(Near(L.A,Project(X::Route[I-1])) && Near(L.B,Project(X::Route[I])));
    }
    M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
    M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
    // Сопоставляем проекцию стрелки реального HUD и Guide на каждом участке.
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto A=X::Route[I-1],D=X::Route[I];
        const double Len=std::hypot(D.X-A.X,D.Y-A.Y);
        C.Location={A.X*100.,A.Y*100.,0.};
        C.Forward={(D.X-A.X)/Len,(D.Y-A.Y)/Len,0.};
        const auto G=X::Guide(A.X,A.Y,C.Forward.X,C.Forward.Y);
        if (X::Distance(A.X,A.Y)<=X::Radius) continue;
        Draw("К Октябрьской площади");
        assert(Canvas.Lines.size()==3);
        const FVector2D Base(480.,Top+65.),F(std::sin(G.Angle),-std::cos(G.Angle)),N(-F.Y,F.X);
        assert(Near(Canvas.Lines[0].A,Base-F*12.) && Near(Canvas.Lines[0].B,Base+F*14.));
        for (int J=1;J<=2;++J)
        {
            assert(Near(Canvas.Lines[J].A,Canvas.Lines[0].B));
            assert(Near(Canvas.Lines[J].B,Base+F*3.+N*(J==1 ? -7.:7.)));
        }
        ++Arrows;
    }
    C.Location={100.*X::Route.front().X,100.*X::Route.front().Y,0.};
    for (int Plan:{1,9,17,25})
    {
        B=PardonReview::Book(Plan);
        Draw(Plan==1 ? "ошейник":Plan==9 ? "ждёт шкипера":Plan==17 ? "выбрались на берег":"Дежурный");
        assert(Canvas.Has("476.0 м") && Canvas.Has("I    Журнал"));
    }
    C.Location={0.,20000.,0.};Draw("Вернись на маршрут");
    M.Story.Lead=Hero::Utyug;Draw("Tab    Передать руль Царёву");
    C.Speed.X=29.;Draw("Остановись для передачи");C.Speed.X=0.;
    C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
    Draw("Tab    Передать руль Царёву");assert(!Canvas.Has("E    "));
    M.Story.Lead=Hero::Tsarev;
    C.Location.Y-=100.*(X::Radius+.001);
    Draw("К Октябрьской площади");assert(!Canvas.Lines.empty());
    C.Location.Y+=.2;Draw("E    Ответить адвокату");assert(Canvas.Lines.empty());
    C.Speed.X=29.;Draw("Останови Читырку");C.Speed.X=0.;
    M.bPardonMissing=true;Draw("Проверь модели");M.bPardonMissing=false;

    // После паузы проверяем смену водителя по всем 29 кодам сохранения.
    for (auto Code:X::Order::Codes)
    {
        const auto O=M.PardonOrder=X::Order::From(X::Order::Codes.find(Code));
        const bool Friend=O.Now==P::Raid || O.Now==P::Review;
        assert(O.Valid(B) && O.WantsFriend()==Friend);
        M.Story.Lead=Friend ? Hero::Tsarev:Hero::Utyug;
        Draw(Friend ? "Tab    Передать руль Утюгу":"Tab    Передать руль Царёву");
        assert(!Canvas.Has("E    ") && Canvas.Has("Backspace    Начать заново"));
        M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
        C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
        Draw("E    Продолжить сцену");
        assert(!Canvas.Has("Tab    Передать") && !Canvas.Has("I    Журнал"));
        V.Begin(B,O);
        assert(V.Progress()==O && V.WantsFriend()==Friend);
        V={};M.PardonOrder={};++Loads;
    }
    const float L=(W-788.f)*.5f;
    const auto Playback=[&]()
    {
        Draw("ЗАПИСЬ ЗВОНКА");
        assert(Canvas.Has("1    Предыдущий") && Canvas.Has("2    Следующий") && Canvas.Has("3    Пропустить"));
        assert(Canvas.Has("Не совпало")==bool(V.Hint>0. && V.Sample!=2));
        assert(Canvas.Has("Совпадение? Не думаю.")==bool(V.Hint>0. && V.Sample==2));
        assert(Canvas.Has(V.Sample==0 ? "1 / 3":V.Sample==1 ? "2 / 3":"3 / 3"));
        const auto& K=Canvas.Boxes;
        const auto Seen=size_t(std::min(1.,V.T/X::Seconds)*V.Peaks.size());
        const auto Bars=std::count_if(V.Peaks.begin(),V.Peaks.begin()+Seen,[](float Ht){return Ht>0.f;});
        assert(K.size()==6+size_t(Bars) && Canvas.Lines.empty());
        for (int I=0;I<3;++I) assert(K[2+I].X==L+260.*I && K[2+I].W==250.);
        const double At=L+260.*V.Sample+250.*std::fmod(V.T+1.e-6,3.)/3.;
        assert(std::abs(K.back().X+K.back().W*.5-At)<.001);
    };
    const auto Pass=[&]()
    {
        Draw("Удерживай E");
        assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has(B.OptionsNow().Label(V.Pick)));
        const auto& K=Canvas.Boxes;
        assert(K.size()==(V.Held>0. ? 4u:3u) && K[2].W==770. && K[2].X==L);
        if (V.Held>0.) assert(K[3].X==L && std::abs(K[3].W-770.*V.Held)<.001);
    };
    for (int Plan=1;Plan<=PardonReview::Plans;++Plan)
    {
        const auto D=PardonReview::Path(Plan);
        B=PardonReview::Book(Plan);
        M.Motel=PardonReview::Start(Plan);
        for (int Tick=0;Tick<PardonReview::Ticks;Tick+=120/Hz)
        {
            M.Story.Lead=Tick>=60*120 ? Hero::Utyug:Hero::Tsarev;
            assert(V.Rescue==D.Rescue && V.Roma==D.Roma);
            if (V.Now==P::Scan) {Playback();++Scan;}
            else if (V.Now==P::Choice)
            {
                Draw("ПЕРЕДАЧА ДИСКА");
                assert(Canvas.Has("часы Гоши")==D.Heard);
                for (int I=1;I<=2;++I) assert(Canvas.Has(B.OptionsNow().Label(I)));
                ++Choices;
            }
            else if (V.Now==P::Pass) {Pass();++Hand;}
            else if (V.Now==P::Switch) Draw("Tab    Переключиться на Утюга");
            else if (V.Ready())
            {
                Draw("E    Подтвердить");
                assert(V.Pick==D.Pick && V.Heard==D.Heard && Canvas.Has("Tab    Изменить выбор"));
                assert(Canvas.Has(B.OptionsNow().Label(D.Pick)));
                assert(Canvas.Has(D.Roma ? "сообщит Дюше":D.Pick==2 ? "не дождался":
                                  D.Heard ? "сохранил запись":"Утюг знал"));
                ++Review;
            }
            else
            {
                const auto Cue=V.Say();
                assert(V.Audible());
                Draw(Cue.Text);
                assert(Canvas.Has(Cue.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                                  Cue.Actor==X::Voice::Utug ? "УТЮГ":
                                  Cue.Actor==X::Voice::Ilya ? "ИЛЬЯ ЧЕРЕМНЫХ":
                                  Cue.Actor==X::Voice::Gosha ? "ГОША":"ПОЛИЦИЯ"));
                if (V.Now==P::Call && !V.Part()) assert(Canvas.Has(D.Rescue==1 ? "ошейник":
                    D.Rescue==2 ? "у воды":D.Rescue==3 ? "Пёс и шкипер":"за свет"));
                if (V.Now==P::Message) assert(Canvas.Has(D.Pick==1 ? "ЗВОНОК УТЮГУ":"ГОЛОСОВОЕ"));
                if (V.Now==P::Clue) {assert(D.Heard && Canvas.Has("ЗАПИСЬ ЗВОНКА"));++Clues;}
                if (V.Now==P::Raid) {assert(Canvas.Has("ПЕНТХАУС"));++Raid;}
            }
            PardonReview::Next(M.Motel,Plan,Tick,Hz);
        }
        V.Advance(1./Hz,0,false,true);Draw("ПЕРЕДАЧА ДИСКА");
        assert(V.Now==P::Choice && V.Heard==D.Heard && !V.Pick);
    }
    // Промах, обратная перемотка через границу, ранний ответ.
    B=PardonReview::Book(1);
    M.Motel=PardonReview::At(1,18.);
    V.Advance(1./Hz,0,true);Playback();assert(V.Hint>0.);
    V.Advance(1./Hz,1,false);Playback();assert(V.Sample==2 && !V.Hint);
    V.Peaks.fill(1.f);
    V.Advance(1./Hz,0,true);Playback();assert(V.Hint>0.);
    for (int I=0;I<3*Hz;++I) V.Advance(1./Hz,0,false);
    Playback();assert(!V.Hint && Canvas.Boxes.size()==66);
    V.Advance(1./Hz,1,false);V.Advance(1./Hz,0,true);Playback();assert(V.Sample==1 && V.Hint>0.);
    for (int I=0;I<4*Hz;++I) {V.Advance(1./Hz,0,false);Playback();}
    V.Advance(1./Hz,0,true);assert(V.Now==P::Clue);
    // Отпустили диск до конца движения. Шкала возвращается вместе с рукой.
    M.Motel=PardonReview::At(1,44.5);Pass();
    const auto Held=V.Held;
    V.Advance(1./Hz,0,false);Pass();assert(V.Held<Held);
    for (int I=0;I<Hz;++I) V.Advance(1./Hz,0,false);
    Pass();assert(V.Held==0.);
    V.Advance(1./Hz,0,false,true);Draw("ПЕРЕДАЧА ДИСКА");
    M.Motel={};
    assert(B.Record(1,true) && B.Page==91);
    Canvas.Reset();Canvas.PardonDirection(M,Top,W,H);
    assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    assert(Scan==192*Hz && Choices==192*Hz && Hand==96*Hz && Review==96*Hz);
    assert(Raid==384*Hz && Clues==96*Hz && Loads==29);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Scan,Clues,Choices,Hand,Raid,Review,Loads,Arrows);
}
}

int main()
{
    std::puts("width,height,hz,frames,scan,clue,choices,pass,raid,review,loads,arrows");
    for (int Hz:{30,60,120})
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz);
}
