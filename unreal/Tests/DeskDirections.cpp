#define P35_DESK_DIRECTIONS
#include "DawnDirections.cpp"
#include "DeskReview.h"
#include "DeskHud.inl"

namespace
{
namespace X=PosadkaDesk;
namespace Square=PosadkaPardon;
using P=X::Phase;
void Direction(int W,int H,int Hz)
{
    APosadkaMode M(1);
    APosadkaHud Canvas(W,H);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Desk;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Choices=0,Copy=0,Window=0,Hand=0,Loads=0,Review=0;
    const auto Draw=[&](const char* Expected)
    {
        Canvas.Reset();Canvas.DeskDirection(M,V.Active() ? 0.f:Top,W,H);
        ++Frames;
        if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
        assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
        assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ОДНО СВОБОДНОЕ МЕСТО"));
        else assert(Canvas.Has("Backspace") && Canvas.Has("R    Повторить"));
    };
    Canvas.DeskDirection(M,Top,W,H);assert(Canvas.Messages.empty());
    B=DeskReview::Book(1);
    using Hero=PosadkaStory::Hero;
    M.Story.Lead=Hero::Utyug;
    // Для входа после №90 достаточно одного маркера. Повторной дороги от стадиона нет.
    Canvas.Map(M,W,H);
    const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
    const auto A=Square::Venue;
    const FVector2D Pin{(W-314.)*.5+(19200.-100.*A.Y)*Scale,(H+8.)*.5+(12115.+100.*A.X)*Scale};
    assert(Canvas.Messages.size()==1 && Canvas.Has("Допрос"));
    assert(Canvas.Lines.size()==1 && Near(Canvas.Lines.front().A,Pin));
    M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=1;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
    C.Forward={1.,0.,0.};
    for (double D:{-1.,1.})
    {
        C.Location={A.X*100.,A.Y*100.-D*100.*(Square::Radius+.001),0.};
        Draw("M    Вернись к стоянке");
        assert(Canvas.Lines.size()==3 && Near(Canvas.Lines[0].B,{480.+14.*D,Top+65.}));
        C.Location.Y+=.2*D;Draw("E    Начать допрос");assert(Canvas.Lines.empty());
    }
    C.Location={100.*A.X,100.*A.Y,0.};
    C.Speed.X=29.;Draw("Останови Читырку");C.Speed.X=0.;
    M.bDeskMissing=true;Draw("Проверь модели");M.bDeskMissing=false;
    for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        B=DeskReview::Book(Plan);
        Draw(B.HasLawyerCall() ? "запись звонка":B.First(90) ? "предупредил Утюга":
             B.PardonClock ? "узнал часы":"не предупредил");
        assert(Canvas.Has("I    Журнал") && Canvas.Has("0.0 м"));
    }
    // В старой читке при выборе 2 Царёв мог не узнать бой часов.
    B=DeskReview::Book(1);B.PardonClock=false;
    Draw("не предупредил друга");
    for (size_t I=0;I<X::Order::Codes.size();++I)
    {
        const auto O=M.DeskOrder=X::Order::From(I);
        for (int Plan=1;Plan<=DeskReview::Plans && !O.Valid(B);++Plan) B=DeskReview::Book(Plan);
        assert(O.Valid(B) && O.WantsFriend());
        M.Story.Lead=Hero::Tsarev;
        Draw("Tab    Передать руль Утюгу");
        assert(!Canvas.Has("E    ") && Canvas.Has("Backspace    Начать заново"));
        C.Speed.X=29.;Draw("Остановись для передачи");C.Speed.X=0.;
        M.Story.Lead=Hero::Utyug;
        C.Speed.X=29.;Draw("Для сброса останови");C.Speed.X=0.;
        Draw("E    Продолжить допрос");assert(!Canvas.Has("I    Журнал"));
        ++Loads;
    }
    M.DeskOrder={};

    const float L=(W-788.f)*.5f;
    const auto Choice=[&]()
    {
        Draw("ОТВЕТ ПРОКУРОРУ");
        assert(Canvas.Has("Enter    Прослушать")==V.CanPlay());
        assert(Canvas.Has("3    ")==V.CopyHeld && Canvas.Has("нет записи")==bool(V.Hint>0.));
        for (int J=1;J<=B.OptionsNow().Count();++J) assert(Canvas.Has(B.OptionsNow().Label(J)));
        assert(Canvas.Has(V.Reply.Prompt())==V.Rhythm);
        assert(Canvas.Has("Сейчас, второй удар")==V.Reply.Window());
    };
    const auto Paper=[&]()
    {
        Draw("Удерживай E");
        assert(Canvas.Has("Tab    Изменить выбор"));
        const auto& K=Canvas.Boxes;
        assert(K.size()==(V.Turn>0. ? 4u:3u) && K[2].W==770. && K[2].X==L);
        if (V.Turn>0.) assert(K[3].X==L && std::abs(K[3].W-770.*V.Turn)<.001);
    };
    for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        B=DeskReview::Book(Plan);
        M.Motel=DeskReview::Start(Plan);
        for (int Tick=0;Tick<DeskReview::Ticks;Tick+=120/Hz)
        {
            assert(V.CopyHeld==B.HasLawyerCall() && V.Rhythm==B.CanReply());
            if (V.Now==P::Choice)
            {
                Choice();++Choices;
                Window+=V.Reply.Window();
            }
            else if (V.Now==P::Paper) {Paper();++Hand;}
            else if (V.Ready())
            {
                Draw("E    Подтвердить");
                assert(Canvas.Has("Tab    Изменить выбор") && Canvas.Has(B.OptionsNow().Label(V.Pick)));
                assert(Canvas.Has(V.Pick==3 ? "обе фамилии":V.Pick==2 ? "без Царёва":
                    V.Matched ? "стук Антона":V.Starlet ? "две доли":"ответил другу"));
                ++Review;
            }
            else
            {
                assert(V.Audible());
                const auto Cue=V.Say();
                Draw(Cue.Text);
                assert(Canvas.Has(Cue.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                    Cue.Actor==X::Voice::Utug ? "УТЮГ":
                    Cue.Actor==X::Voice::Ilya ? "ИЛЬЯ ЧЕРЕМНЫХ":"ПРОКУРОР"));
                assert(Canvas.Has("Enter    Остановить")==bool(V.Now==P::Copy));
                if (V.Now==P::Copy)
                {
                    const auto& K=Canvas.Boxes;
                    assert(V.CopyHeld && K.size()==(V.T>0. ? 4u:3u) && K[2].W==770.);
                    if (V.T>0.) assert(std::abs(K[3].W-770.*V.T/9.)<.001);
                    ++Copy;
                }
                if (V.Now==P::Exit) assert(Canvas.Has("Рома передал Дюше")==V.Roma);
            }
            DeskReview::Next(M.Motel,Plan,Tick,Hz);
        }
        assert(V.Ready());
        V.Advance(1./Hz,0,false,true);Choice();
        assert(!V.Pick && !V.Matched && !V.Reply.Active());
        if (!V.CopyHeld) {V.Advance(1./Hz,3,false);Choice();assert(V.Hint>0.);}
        else
        {
            V.Advance(1./Hz,0,false,false,true);Draw("Enter    Остановить");
            V.Advance(1./Hz,0,false,false,true);Choice();
        }
        if (V.Rhythm)
        {
            V.Advance(1./Hz,0,true);Choice();
            for (int J=0;J<Hz;++J) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);V.Advance(1./Hz,0,true);Choice();
            assert(Canvas.Has("Не тот ритм"));
        }
    }
    B=DeskReview::Book(24);
    for (bool CopyRequested:{false,true})
    {
        V.Begin(B,{P::Choice});
        const auto Tick=[&](bool E){V.Advance(1./Hz,0,E);};
        Tick(true);
        for (int I=0;I<Hz;++I) Tick(false);
        Tick(true);
        for (int I=1;I<Hz/3;++I) Tick(false);
        Tick(true);
        assert(V.Matched);
        V.Advance(1./Hz,CopyRequested ? 0:1,false,false,CopyRequested);
        assert(V.PendingCopy || V.PendingPick);
        Draw(CopyRequested ? "Слушаю запись звонка":B.OptionsNow().Label(1));
        assert(!Canvas.Has("Enter    Прослушать") && !Canvas.Has("2    ") && !Canvas.Has(V.Reply.Prompt()));
    }
    // В сохранённой развилке ритм уже принят. Enter не отменяет успех,
    // но вариант с записью не выдаёт бонус за стук и не обещает его на экране.
    B=DeskReview::Book(24);
    V.Begin(B,{P::Choice,0,true});
    Choice();assert(Canvas.Has("стук Антона") && Canvas.Has("Enter"));
    V.Advance(1./Hz,0,false,false,true);assert(V.Now==P::Copy && V.Matched);Draw("Enter    Остановить");
    V.Advance(1./Hz,0,false,false,true);Choice();
    V.Advance(1./Hz,3,false);
    assert(V.Now==P::Answer && V.Pick==3 && !V.Matched);
    Draw(V.Say().Text);
    // При обратном движении руки полоса убывает, Tab возвращает к выбору.
    B=DeskReview::Book(24);
    M.Motel=DeskReview::At(24,44.5);
    Paper();const double Held=V.Turn;
    V.Advance(1./Hz,0,false);Paper();assert(V.Turn<Held);
    for (int I=0;I<Hz;++I) V.Advance(1./Hz,0,false);
    Paper();assert(!V.Turn);
    V.Advance(1./Hz,0,false,true);Choice();
    M.Motel={};
    assert(B.Record(1,true) && B.Page==92);
    Canvas.Reset();Canvas.DeskDirection(M,Top,W,H);
    assert(Canvas.Messages.empty() && Canvas.Boxes.empty() && Canvas.Lines.empty());
    assert(Choices+Copy==24*12*Hz && Window>0 && Copy>0 && Hand==24*3*Hz && Review==24*3*Hz && Loads==21);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Choices,Copy,Window,Hand,Review,Loads);
}
}

int main()
{
    std::puts("width,height,hz,frames,choice,copy,beat_window,paper,review,loads");
    for (int Hz:{30,60,120})
        for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
            Direction(W,H,Hz);
}
