// №42. Команды игры для Canvas и метка на карте. Шрифт проверяется в UE.
#define P35_LETTER_DIRECTIONS
#include "DawnDirections.cpp"
#include "LetterHud.inl"

namespace
{
namespace X=PosadkaMothersYard;
using Phase=X::Phase;
void Run(int Hz,int Show,bool Joint,bool Fire,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Visit;
    auto& C=M.Auto;
    B={};
    while (B.Page<41)
    {
        const int N=B.Page;
        assert(B.Record((N==34 && Fire) || N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 ? 2:1,true));
    }
    B.MaskedVoices=Show==3;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Views=0,Frames=0,Signals=0,Help=0,Holding=0;
    constexpr auto Yard=X::Road::Yard;
    const auto Pin=[&]()
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Yard.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Yard.X)*Scale};
        assert(H.Messages.size()==1 && H.Has("Двор Мамы") && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.LetterDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==42 && !H.Boxes.empty() && H.Has(Word));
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
            assert(H.Has("Передумать")== (V.Now==Phase::Review));
            assert(H.Has("Завершить встречу")==V.Ready());
            assert(H.Has("Повторить")== (V.Now==Phase::Miss));
            assert(H.Has("1    Сказать правду")== (V.Now==Phase::Choose));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("МАМ, ЭТО Я"));
        ++Frames;
        assert(Frames<120*Hz);
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Двор Мамы"));
        H.Reset();H.LetterDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Boxes.empty());
    };
    OtherPage();assert(B.Record(Show,true) && B.Page==42);B.JointCall=Joint;
    assert(B.Extra(34)==Fire);Pin();
    constexpr auto DK=PosadkaDuet::Road::DK;
    C.Location={100.*DK.X,100.*DK.Y,0.};
    M.RightHero=false;Draw("Передай руль Утюгу");
    assert(!H.Has("Читка") && H.Has(FString::Printf("%.1f м",X::Distance(DK.X,DK.Y)).c_str()));
    C.Speed.X=29.;Draw("Стрелка");assert(!H.Has("Tab") && !H.Has("Читка"));C.Speed.X=0.;
    M.RightHero=true;M.Story.Lead=PosadkaStory::Hero::Utyug;
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Yard.X-2680.*std::cos(Yaw+Angle),100.*Yard.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Ворошилова");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("К калитке"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Yard.X+X::Road::Radius)+.01,100.*Yard.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bLetterMissing=true;Draw("недоступна");M.bLetterMissing=false;
    Draw("К калитке");assert(H.Has("Читка") && H.Has(Joint ? "обещал":"ответил Маме сам"));

    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.LetterOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        for (int I=0;I<Hz*12 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    const auto Resume=[&](const char* Word,Phase Expected)
    {
        M.StopStarlet();Draw(Word);Pin();
        assert(H.Has("Двор Мамы"));
        Draw("Продолжить встречу");assert(H.Has("Сбросить выбор") && !H.Has("Читка"));
        M.bLetterMissing=true;Draw("Сбрось выбор");M.bLetterMissing=false;
        V.Begin(B,M.LetterOrder);assert(V.Now==Expected);
    };
    const auto Meter=[&]()
    {
        assert(V.Fixing());
        const bool Lift=V.Now==Phase::Lift;
        Draw(Lift ? "1 / 2":"2 / 2");
        assert(H.Has("Готово")==V.Hit && H.Has("СЕЙЧАС")==(!V.Assist && V.Window()));
        assert(H.Has("Когда готов")== (V.Assist && !V.Hit));
        assert(H.Has("жёлтой зоне")==(!V.Assist && !V.Hit && !V.Window()));
        if (V.Hit) ++Holding;
        if (V.Assist)
        {
            assert(H.Boxes.size()==2 && H.Has("Без таймера") && H.Has("Мама держит"));
            if (!V.Hit) ++Help;
            return;
        }
        if (V.Window()) ++Signals;
        assert(H.Boxes.size()==5);
        const auto& Bar=H.Boxes[2];
        const auto& Zone=H.Boxes[3];
        const auto& Cursor=H.Boxes[4];
        const double Cue=Lift ? 1.5:2.1,End=Cue+1.1;
        assert(std::abs((Zone.X-Bar.X)/Bar.W*End-(Cue-.25))<1.e-5);
        assert(std::abs(Zone.W/Bar.W*End-.60)<1.e-5);
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*End-(V.Hit ? V.Pressed:V.T))<1.e-5);
    };
    V.Begin(B,{});Wait(Phase::Arrival);
    for (Phase Part:{Phase::Lift,Phase::Pin})
    {
        // Дождаться пропуска и повторить эту фазу. На следующей попытке
        // принять действие в последний разрешённый кадр, проверить фиксацию.
        const int Before=Signals;
        while (V.Now==Part) {Meter();Step();}
        assert(V.Now==Phase::Miss && Signals-Before==6*Hz/10);
        Draw("С Мамой без таймера");Step(0,true);Wait(Phase::Miss);
        assert(V.Now==Part && !V.Assist);
        const int End=int(std::ceil((V.CueTime()+.35)*Hz-1.e-6));
        for (int I=0;I<End;++I) {Meter();Step(0,I+1==End);}
        assert(V.Hit && Signals-Before==12*Hz/10);
        while (V.Now==Part) {Meter();Step();}
        if (Part==Phase::Lift) Resume("Осталось вставить",Phase::Pin);
        else Resume("Калитка исправна",Phase::Open);
    }
    // Раннее нажатие, затем два длинных ожидания в помощи.
    V.Begin(B,{});Wait(Phase::Arrival);Step(0,true);Draw("Повторить");Step(2);Wait(Phase::Miss);
    for (Phase Part:{Phase::Lift,Phase::Pin})
    {
        assert(V.Now==Part && V.Assist);
        for (int I=0;I<8*Hz;++I) {Meter();Step();}
        Step(0,true);
        while (V.Now==Part) {Meter();Step();}
    }
    assert(Help==16*Hz);
    Wait(Phase::Open);Wait(Phase::Ask);
    const auto Choose=[&]()
    {
        assert(V.Now==Phase::Choose && V.Methods==2+int(Joint));
        Draw(V.Method(1));
        for (int I=1;I<=V.Methods;++I)
            assert(H.Has(FString::Printf("%d    %s",I,V.Method(I)).c_str()));
        assert(H.Has("3    Прочитать письмо")==Joint);
        Step(V.Methods+1);assert(!V.Pick && V.Now==Phase::Choose);
    };
    Choose();Step(Pick);
    Resume("Ответ Маме выбран",Phase::Talk);
    Wait(Phase::Talk);Wait(Phase::Key);Wait(Phase::Leave);
    for (int I=0;I<8*Hz/10;++I) {Draw("Передумать");Step();}
    Draw("Завершить встречу");Step(1);Choose();
    assert(B.Record(Pick,true) && B.Page==43);M.StopStarlet();M.LetterOrder={};
    OtherPage();assert(B.Undo() && B.Page==42);Pin();Draw("К калитке");
    assert(B.Undo() && B.Page==41);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Show,Joint,Fire,Pick,
        Width,Height,Pins,Views,Frames,Signals,Help,Holding);
}
}

int main()
{
    std::puts("hz,show41,joint,fire34,pick,width,height,pins,bearings,frames,lit,assisted_frames,hold_frames");
    for (int Hz:{30,60,120}) for (int Show:{1,2,3}) for (bool Joint:{false,true})
        for (bool Fire:{false,true}) for (int Pick=1;Pick<=2+int(Joint);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Show,Joint,Fire,Pick,int(View.X),int(View.Y));
}
