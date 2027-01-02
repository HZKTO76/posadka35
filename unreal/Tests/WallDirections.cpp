// №43. Команды игры для Canvas и метка на карте. Шрифт проверяется в UE.
#define P35_WALL_DIRECTIONS
#include "DawnDirections.cpp"
#include "WallHud.inl"

namespace
{
namespace X=PosadkaWall;
using Phase=X::Phase;
void Run(int Hz,int Mom,int First,bool Fire,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Dub;
    auto& C=M.Auto;
    B={};
    while (B.Page<41)
    {
        const int N=B.Page;
        assert(B.Record((N==34 && Fire) || N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 ? 2:1,true));
    }
    assert(B.Record(1,true));B.JointCall=Mom==3;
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
        assert(H.Messages.size()==1 && H.Has("Шиномонтаж") && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.WallDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==43 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
            assert(H.Has("Передумать")== (V.Now==Phase::Review));
            assert(H.Has("Завершить монтаж")==V.Ready());
            assert(H.Has("Перемотать")== (V.Now==Phase::Miss));
            assert(H.Has("1    Весь дубль")== (V.Now==Phase::Choose));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ЗА СТЕНКОЙ"));
        ++Frames;
        assert(Frames<160*Hz);
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Шиномонтаж"));
        H.Reset();H.WallDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Boxes.empty());
    };
    OtherPage();assert(B.Record(Mom,true) && B.Page==43);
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
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("К записям"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Yard.X+X::Road::Radius)+.01,100.*Yard.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bWallMissing=true;Draw("недоступна");M.bWallMissing=false;
    Draw("К записям");assert(H.Has("Читка") && H.Has(B.HonestWithMom() ? "за бокс":"соврал"));

    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.WallOrder=V.Progress();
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
        assert(H.Has("Шиномонтаж"));
        Draw("Продолжить запись");assert(H.Has("Сбросить выбор") && !H.Has("Читка"));
        M.bWallMissing=true;Draw("Сбрось выбор");M.bWallMissing=false;
        V.Begin(B,M.WallOrder);assert(V.Now==Expected);
    };
    const auto Meter=[&]()
    {
        assert(V.Listening());
        Draw(V.Channel==1 ? "Стена":V.Channel==2 ? "Труба":"Сведение");
        assert(H.Has("Готово")==V.Hit && H.Has("СЕЙЧАС")==(!V.Assist && V.Window()));
        assert(H.Has("Когда готов")== (V.Assist && !V.Hit));
        assert(H.Has("жёлтой зоне")==(!V.Assist && !V.Hit && !V.Window()));
        if (V.Hit) ++Holding;
        if (V.Assist)
        {
            assert(H.Boxes.size()==2 && H.Has("Без таймера") && H.Has("Утюг держит"));
            if (!V.Hit) ++Help;
            return;
        }
        if (V.Window()) ++Signals;
        assert(H.Boxes.size()==5);
        const auto& Bar=H.Boxes[2];
        const auto& Zone=H.Boxes[3];
        const auto& Cursor=H.Boxes[4];
        const double Cue=V.Channel==3 ? 3.1:2.1,End=5.;
        assert(std::abs((Zone.X-Bar.X)/Bar.W*End-(Cue-.20))<1.e-5);
        assert(std::abs(Zone.W/Bar.W*End-.50)<1.e-5);
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*End-(V.Hit ? V.Pressed:V.T))<1.e-5);
    };
    V.Begin(B,{});Wait(Phase::Arrival);
    const auto Select=[&](int Channel)
    {
        assert(V.Now==Phase::Select);
        Draw("1    Стена");
        assert(H.Has("2    Труба") && H.Has("3    Свести")== (V.Mask==3));
        assert(H.Has("Переслушать")== (V.Mask!=0));
        if (V.Mask!=3) {Step(3);assert(V.Now==Phase::Select);}
        Step(Channel);assert(V.Listening() && V.Channel==Channel && !V.Assist);
    };
    for (int Channel:{First,3-First,3})
    {
        // Без звука доступно то же полусекундное окно. Перемотка не меняет канал.
        Select(Channel);
        const int Before=Signals;
        while (V.Listening()) {Meter();Step();}
        assert(V.Now==Phase::Miss && Signals-Before==Hz/2);
        Draw("Без таймера");assert(H.Has("К каналам"));
        Step(0,true);Draw("[E");Wait(Phase::Miss);assert(V.Listening() && V.Channel==Channel && !V.Assist);
        const int End=int(std::ceil((V.CueTime()+.30)*Hz-1.e-6));
        for (int I=0;I<End;++I) {Meter();Step(0,I+1==End);}
        assert(V.Hit && Signals-Before==Hz);
        while (V.Listening()) {Meter();Step();}
        if (Channel==3) break;
        Resume(V.Mask==3 ? "Обе метки":Channel==1 ? "метка у стены":"метка у трубы",Phase::Select);
        // Повтор отмеченной дорожки и досрочный возврат не сбрасывают метки.
        const int Mask=V.Mask;
        Select(Channel);Step(0,true);Draw("Перемотать");Step(1);Draw("[1");Wait(Phase::Miss);
        assert(V.Mask==Mask && V.Now==Phase::Select);
    }
    Resume("Записи сведены",Phase::Voices);Wait(Phase::Voices);
    const auto Choose=[&]()
    {
        assert(V.Now==Phase::Choose);
        Draw("1    Весь дубль");
        assert(H.Has("2    Только угрозу") && H.Has("3    Переслушать"));
    };
    Choose();Step(3);Wait(Phase::Voices);Choose();
    // Начать с нуля, поменять порядок. Помощь действует на один канал.
    V.Begin(B,{});M.WallOrder={};Wait(Phase::Arrival);
    for (int Channel:{3-First,First,3})
    {
        Select(Channel);Step(0,true);Draw("Перемотать");Step(2);Draw("[2");Wait(Phase::Miss);
        assert(V.Listening() && V.Assist && V.Channel==Channel);
        for (int I=0;I<8*Hz;++I)
        {
            Meter();
            if (Channel==3)
            {
                if (I*100>=334*Hz && I*100<422*Hz) assert(H.Has("Справа"));
                if (I*100>=422*Hz && I<5*Hz) assert(H.Has("Слева"));
                if (I>=5*Hz) assert(H.Has("Подтверди метку") && !H.Has("Слева"));
            }
            Step();
        }
        Step(0,true);
        while (V.Listening()) {Meter();Step();}
    }
    assert(Help==24*Hz);Wait(Phase::Voices);Choose();
    Step(3-Pick);Resume("Копия для Утюга",Phase::Copy);
    Wait(Phase::Copy);Wait(Phase::Walk);
    for (int I=0;I<8*Hz/10;++I) {Draw("Передумать");Step();}
    Draw("Завершить монтаж");Step(1);Choose();assert(!V.Pick);
    Step(Pick);Wait(Phase::Copy);Wait(Phase::Walk);
    Draw("Проверить копию");Step(2);Draw("Телефон Утюга");Wait(Phase::Preview);
    for (int I=0;I<8*Hz/10;++I) Step();
    Draw("Завершить монтаж");assert(H.Has(Pick==1 ? "Полный дубль":"Без голоса Дюши"));
    assert(B.Record(1,true) && B.Page==44);B.ShortCut=V.Pick==2;M.StopStarlet();M.WallOrder={};
    OtherPage();assert(B.Undo() && B.Page==43 && !B.ShortCut);Pin();Draw("К записям");
    assert(B.Undo() && B.Page==42);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Mom,First,Fire,Pick,
        Width,Height,Pins,Views,Frames,Signals,Help,Holding);
}
}

int main()
{
    std::puts("hz,mom42,first_channel,fire34,pick,width,height,pins,bearings,frames,lit,assisted_frames,hold_frames");
    for (int Hz:{30,60,120}) for (int Mom:{1,2,3}) for (int First:{1,2})
        for (bool Fire:{false,true}) for (int Pick:{1,2})
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Mom,First,Fire,Pick,int(View.X),int(View.Y));
}
