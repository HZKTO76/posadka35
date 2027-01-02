// №41. Настоящие команды HUD и проекция карты, без Canvas и шрифтов UE.
#define P35_DUET_DIRECTIONS
#include "DawnDirections.cpp"
#include "DuetHud.inl"
#include "LetterHud.inl"

namespace
{
namespace X=PosadkaDuet;
using Phase=X::Phase;
struct Case {int Clue,Offer,Method;bool Mark,Masked;};
void Run(int Hz,Case Facts,bool Utug,int Pick,int Edit,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Showcase;
    auto& C=M.Auto;
    M.Story.Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    B={};
    while (B.Page<37)
        assert(B.Record(1,true));
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Views=0,Frames=0,Signals=0,Help=0;
    const auto Pin=[&](X::Road::Point Goal,const char* Name)
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has(Name) && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.DuetDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==41 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            using Action=PosadkaChapters::RetryLine::Action;
            assert(H.Has("[E    Повторить]")== (V.Retry.Pending==Action::Repeat));
            assert(H.Has("[2    ")== (V.Retry.Pending==Action::Assist));
            assert(H.Has("[1    ")== (V.Retry.Pending==Action::Change));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("БЕЗ АВТОРСКИХ"));
        ++Frames;
        assert(Frames<125*Hz);
    };
    constexpr auto Station=PosadkaProof::Road::Bay;
    constexpr auto Bay=X::Road::DK;
    assert(B.Record(Facts.Clue,true) && B.Record(Facts.Offer,true) && B.Record(1,true) && B.Page==40);
    B.ScaleMark=Facts.Mark;
    Pin(Station,"Вокзал · Зал ожидания");
    H.Reset();H.DuetDirection(M,Top,H.W0,H.H0);
    assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Record(Facts.Method,true) && B.Page==41);
    B.MaskedVoices=Facts.Masked;
    Pin(Bay,"ДК · Без авторских");assert(!H.Has("Вокзал") && !H.Has("Показ"));
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    C.Location={100.*Station.X,100.*Station.Y,0.};
    Draw(Facts.Masked ? "Голоса клиентов скрыты":Facts.Clue==2 ? "Оба чека":
        Facts.Method==3 || (Facts.Offer==1 && Facts.Method==2) ? "Оттиск":"Три записи");
    assert(H.Has(FString::Printf("%.1f м",std::hypot(Station.X-Bay.X,Station.Y-Bay.Y)).c_str()));
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Bay.X-2680.*std::cos(Yaw+Angle),100.*Bay.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Стрелка");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("Войти в ДК"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Bay.X+X::Road::Radius)+.01,100.*Bay.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bDuetMissing=true;Draw("недоступна");M.bDuetMissing=false;
    Draw("Войти в ДК");assert(H.Lines.empty() && H.Has("Читка") && !H.Has("Передай руль"));

    const auto Step=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        M.DuetOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        for (int I=0;I<Hz*12 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    V.Begin(B,{},Utug);
    assert(V.Now==Phase::Arrival && V.Partner==Utug);
    Draw(Utug ? "УТЮГ":"ЦАРЁВ");
    Wait(Phase::Arrival);
    const auto Choose=[&]()
    {
        assert(V.Now==Phase::Choose && V.Methods==2+int(Facts.Clue==2 || Facts.Masked || Facts.Method!=1));
        Draw(V.Method(1));
        for (int I=1;I<=V.Methods;++I)
            assert(H.Has(FString::Printf("%d    %s",I,V.Method(I)).c_str()));
        if (V.Methods==2) assert(!H.Has("3    "));
        else
        {
            const char* Word=V.Receipt ? "возврат":V.Masked ? "показания":
                V.Mark ? "оттиск":V.Chime ? "звон":"копии";
            assert(std::string_view(V.Method(3)).find(Word)!=std::string_view::npos);
        }
        assert(H.Has("Голоса клиентов скрыты")==Facts.Masked);
        Step(V.Methods+1);
        assert(!V.Pick && V.Now==Phase::Choose);
    };
    Choose();Step(Pick);M.StopStarlet();Draw("План встречи сохранён");
    assert(H.Has("Продолжить встречу") && H.Has("Сбросить выбор") && !H.Has("Читка"));
    Pin(Bay,"ДК · Без авторских");
    M.bDuetMissing=true;Draw("Сбрось выбор");M.bDuetMissing=false;
    // До входа меняем водителя. Заявка сохранена, первый голос меняется.
    M.Story.Lead=Utug ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
    Draw("Продолжить встречу");assert(!H.Has("Передай руль"));
    V.Begin(B,M.DuetOrder,!Utug);Draw(Utug ? "УТЮГ":"ЦАРЁВ");
    M.StopStarlet();M.Story.Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    V.Begin(B,M.DuetOrder,Utug);Draw(Utug ? "ЦАРЁВ":"УТЮГ");Wait(Phase::Brief);
    int Holding=0;
    const auto Meter=[&]()
    {
        assert(V.Now==Phase::Start && V.Hits>=0 && V.Hits<=3);
        Draw(FString::Printf("%d / 3",std::min(V.Hits+1,3)).c_str());
        assert(!H.Has("4 / 3"));
        if (V.Assist)
        {
            ++Help;
            assert(H.Boxes.size()==2 && H.Has("Без таймера") && H.Has(V.Hits==3 ? "Сигналы приняты":"Когда готов"));
            assert(H.Has(Utug ? "Царёв помогает":"Утюг помогает"));
            assert(!H.Has("СЕЙЧАС") && !H.Has("цветной зоне"));
            return;
        }
        assert(H.Boxes.size()==7);
        const auto& Bar=H.Boxes[2];
        const auto& Cursor=H.Boxes[6];
        for (int I=0;I<3;++I)
        {
            const auto& Zone=H.Boxes[3+I];
            assert(std::abs((Zone.X-Bar.X)/Bar.W*3.9-(.8+1.3*I))<1.e-5);
            assert(std::abs(Zone.W/Bar.W*3.9-.5)<1.e-5 && (Zone.H==4.)==(I<V.Hits));
        }
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*3.9-std::min(3.9,V.T))<1.e-5);
        assert(H.Has("СЕЙЧАС")==V.Window());
        if (V.Hits==3)
        {
            ++Holding;
            assert(H.Has("Сигналы приняты") && !H.Has("цветной зоне"));
        }
        else if (H.Has("СЕЙЧАС")) ++Signals;
    };
    if (Pick!=1)
    {
        Step(0,true);Draw("Вдвоём без таймера");assert(H.Has("Повторить") && H.Has("Другой способ"));
        Step(1);Wait(Phase::Miss);Choose();Step(Pick);Wait(Phase::Brief);
        while (V.Now==Phase::Start) {Meter();Step();}
        assert(V.Now==Phase::Miss && Signals==Hz/2);
        Step(0,true);Wait(Phase::Miss);
        for (int I=0;I<48*Hz/10;++I)
        {
            Meter();
            bool Hit=false;
            for (int Beat=0;Beat<3;++Beat)
                if (I==(13+13*Beat)*Hz/10-1) Hit=true;
            Step(0,Hit);
        }
        assert(V.Now==Phase::Play && Signals==2*Hz && Holding==9*Hz/10);
        // Независимый дубль с помощью напарника без отсчёта и без таймера.
        V.Begin(B,{Pick,false,0},Utug);Wait(Phase::Brief);Step(0,true);Step(2);Wait(Phase::Miss);
        for (int Beat=0;Beat<3;++Beat)
        {
            for (int I=0;I<5*Hz;++I) {Meter();Step();}
            assert(V.Hits==Beat && V.Window());Step(0,true);
        }
        assert(Help==15*Hz);
        while (V.Now==Phase::Start) {Meter();Step();}
        assert(Help==159*Hz/10-1);
    }
    assert(V.Now==Phase::Play && V.Passed);
    M.StopStarlet();Draw(Pick==1 ? "Встреча в фойе":"Сигналы приняты");
    V.Begin(B,M.DuetOrder,Utug);Wait(Phase::Play);
    for (int I=0;I<32*Hz/10;++I)
    {
        Draw("Входящий звонок");
        assert(V.Now==Phase::Call && H.Has("МАМА") && !H.Has("Ответить Маме") && !H.Has("ответить самому"));
        Step(Edit);
    }
    assert(V.Now==Phase::Call && !V.Edit);
    Draw("Ответить Маме вдвоём");assert(H.Has("Дать Утюгу ответить самому") && !H.Has("Входящий звонок"));
    Step(Edit);M.StopStarlet();Draw("Ответ Маме выбран");
    V.Begin(B,M.DuetOrder,Utug);Wait(Phase::Close);
    for (int I=0;I<8*Hz/10;++I) {Draw("Другой способ");assert(!H.Has("Завершить встречу"));Step();}
    assert(V.Ready());Draw("Завершить встречу");assert(H.Has(Edit==1 ? "Ответят вдвоём":"Ответит Утюг"));
    Step(1);Choose();
    assert(B.Record(Pick,true) && B.Page==42);
    M.StopStarlet();M.DuetOrder={};
    B.JointCall=Edit==1;
    H.Map(M,H.W0,H.H0);
    assert(H.Has("Двор Мамы") && !H.Has("ДК · Без авторских") && !H.Has("Вокзал · Зал ожидания"));
    H.Reset();H.DuetDirection(M,Top,H.W0,H.H0);assert(H.Messages.empty() && H.Boxes.empty());
    const auto Next=[&](const char* Word)
    {
        H.Reset();H.LetterDirection(M,Top,H.W0,H.H0);
        assert(H.Has(Word) && H.Has("МАМ, ЭТО Я") && !H.Has("Без авторских"));
    };
    M.RightHero=false;M.Story.Lead=PosadkaStory::Hero::Tsarev;Next("Передай руль Утюгу");
    assert(!H.Has("К калитке") && !H.Has("Читка"));
    M.RightHero=true;M.Story.Lead=PosadkaStory::Hero::Utyug;Next("Стрелка");
    assert(H.Has(Edit==1 ? "обещал":"ответил Маме сам"));
    const auto Yard=PosadkaMothersYard::Road::Yard;
    C.Location={100.*Yard.X,100.*Yard.Y,0.};
    C.Speed.X=29.;Next("Останови Читырку");C.Speed.X=0.;
    M.Variant=0;Next("В гараже");M.Variant=PosadkaLineup::Torp;
    M.Walker=&M.Foot;Next("Садись");M.Walker=nullptr;
    Next("К калитке");
    C.Location={100.*Bay.X,100.*Bay.Y,0.};
    M.Story.Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    assert(B.Undo() && B.Page==41 && B.MaskedVoices==Facts.Masked);
    Pin(Bay,"ДК · Без авторских");Draw("Войти в ДК");
    assert(B.Undo() && B.Page==40);Pin(Station,"Вокзал · Зал ожидания");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        Hz,Facts.Clue,Facts.Offer,Facts.Method,Facts.Mark,Facts.Masked,Utug,Pick,Edit,Width,Height,
        Pins,Views,Frames,Signals,Help,Holding);
}
}

int main()
{
    std::puts("hz,clue,offer,method,scale_mark,masked,utug,pick,edit,width,height,pins,bearings,frames,lit,assisted_frames,hold_frames");
    constexpr Case Paths[]={{1,1,1,false,false},{1,1,1,false,true},{2,2,2,false,false},{2,1,1,false,true},
        {1,1,2,true,false},{1,2,2,false,false},{3,3,2,false,false},{1,2,3,true,false},{3,3,3,true,true}};
    for (int Hz:{30,60,120}) for (const auto& Facts:Paths) for (bool Utug:{false,true})
        for (int Pick=1;Pick<=2+int(Facts.Clue==2 || Facts.Masked || Facts.Method!=1);++Pick)
            for (int Edit:{1,2}) for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Facts,Utug,Pick,Edit,int(View.X),int(View.Y));
}
