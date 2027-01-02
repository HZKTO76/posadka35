// №45. Команды игры для Canvas и метка на карте. Шрифт проверяется в UE.
#define P35_SPARE_DIRECTIONS
#include "DawnDirections.cpp"
#include "SpareHud.inl"

namespace
{
namespace X=PosadkaSpare;
using Phase=X::Phase;
void Run(int Hz,int Mom,int Gate,int Route,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Change;
    auto& C=M.Auto;
    B={};
    while (B.Page<41)
    {
        const int N=B.Page;
        assert(B.Record(N==34 ? 3:N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 ? 2:1,true));
    }
    assert(B.Record(1,true));B.JointCall=Mom==3;
    const bool Share=Mom==3 && Gate!=2;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Views=0,Frames=0,Signals=0,Help=0;
    constexpr auto Yard=X::Road::Yard;
    const auto Pin=[&]()
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Yard.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Yard.X)*Scale};
        assert(H.Messages.size()==1 && H.Has("Стол у бокса") && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.SpareDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==45 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
            assert(H.Has("Передумать")== (V.Now==Phase::Review));
            assert(H.Has("E    К Дюше")==V.Ready());
            assert(H.Has("Повторить")== (V.Now==Phase::Miss));
            assert(H.Has("1    Вручить")== (V.Now==Phase::Choose));
            assert(H.Has("3    Оставить")== (V.Now==Phase::Choose && Share));
            assert(H.Has("E    Послушать")== (V.Now==Phase::Choose && V.Recorded()));
            assert(H.Has("E    Передать Маме")== (V.Now==Phase::Table && V.Item));
            const bool Timer=V.Now==Phase::Roll && !V.Marked && !V.Assist;
            assert(H.Has("СЕЙЧАС")== (Timer && V.Window()));
            assert(H.Boxes.size()==(Timer ? 5u:2u));
            if (Timer)
            {
                const auto& Bar=H.Boxes[2];
                const auto& Goal=H.Boxes[3];
                const auto& Tick=H.Boxes[4];
                assert(std::abs(Goal.X+Goal.W-Bar.X-Bar.W)<.001);
                assert(std::abs(Goal.W/Bar.W-1./3.)<.001);
                const double X=Tick.X+Tick.W*.5;
                assert(std::abs((X-Bar.X)/Bar.W-V.T/1.2)<.001);
                assert((X+.001>=Goal.X)==V.Window());
            }
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("СДАЧА МЕЛОЧЬЮ"));
        ++Frames;
        assert(Frames<160*Hz);
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Стол у бокса"));
        H.Reset();H.SpareDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Boxes.empty());
    };
    assert(B.Record(Mom,true) && B.Record(1,true));
    OtherPage();assert(B.Record(Gate,true) && B.Page==45);
    assert(B.MayShareKey()==Share);Pin();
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
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("К столу"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Yard.X+X::Road::Radius)+.01,100.*Yard.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bSpareMissing=true;Draw("недоступна");M.bSpareMissing=false;
    Draw("К столу");assert(H.Has("Читка") && H.Has(Gate==2 ? "драки":"смену"));
    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.SpareOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        int Count=0;
        while (V.Now==Part)
        {
            Draw(V.Line());Step();
            ++Count;assert(Count<=Hz*6);
        }
        return Count;
    };
    const auto Resume=[&](Phase Part,const char* Hint)
    {
        assert(V.Now==Part && M.SpareOrder.Active());
        M.StopStarlet();Draw("Продолжить");assert(H.Has("Сбросить") && H.Has(Hint) && !H.Has("Читка"));
        Pin();V.Begin(B,M.SpareOrder);assert(V.Now==Part);
    };
    V.Begin(B,{});
    assert(Wait(Phase::Arrival)==6*Hz);
    Draw("Осмотри");assert(!H.Has("Связка") && !H.Has("от бокса"));
    Step(0,true);Draw("Сначала осмотри");
    for (int Item:{3,1,2})
    {
        Step(Item);
        assert(Wait(Phase::Inspect)==2*Hz);
        Draw("Передать Маме");
        if (Item==1) Resume(Phase::Table,"Вещи на столе");
        Step(0,true);
        if (Item!=2) Draw(Item==1 ? "Маме нужны ворота":"оставь");
    }
    assert(Wait(Phase::Return)==4*Hz);
    Resume(Phase::Offer,"диктофон");Draw("Раскрутить");
    if (!Route) Step(2);
    else
    {
        Step(1);
        // Первый оборот пропускаем, затем проверяем раннее нажатие.
        for (int I=0;I<Hz*6/5;++I)
        {
            Draw(I<Hz*4/5 ? "жёлтой зоне":"СЕЙЧАС");
            Signals+=V.Window();Step();
        }
        assert(Signals==Hz*4/10 && V.Now==Phase::Miss);
        Draw("Повторить");Step(0,true);Draw("[E");assert(Wait(Phase::Miss)==2*Hz-1);
        Step(0,true);Draw("Доверить");
        if (Route==1) {Step(1);Draw("[1");assert(Wait(Phase::Miss)==2*Hz-1);}
        else
        {
            const bool Auto=Route==2;
            Step(Auto ? 2:0,!Auto);Draw(Auto ? "[2":"[E");assert(Wait(Phase::Miss)==2*Hz-1);
            for (int I=0;I<Hz*4;++I)
            {
                assert(V.Now==Phase::Roll);
                Draw(V.Marked ? "Метка поставлена":Auto ? "Записывает":V.Line());
                Help+=V.Assist && !V.Marked;
                Step(0,!Auto && I==Hz*4/5);
            }
            assert(Help==(Auto ? Hz:0));
            assert(Wait(Phase::Listen)==4*Hz);
        }
    }
    assert(V.Recorded()==(Route>=2));
    Resume(Phase::Choose,"Запасной ключ");
    Draw("Вручить");
    Step(0,true);
    if (Route>=2) assert(Wait(Phase::Listen)==4*Hz);
    else assert(V.Now==Phase::Choose);
    if (!Share) {Step(3);Draw("Вручить");}
    for (int Attempt=0;Attempt<2;++Attempt)
    {
        Step(Attempt ? Pick:1);
        if (Attempt) Resume(Phase::Hand,"подтвердить");
        assert(Wait(Phase::Hand)==6*Hz);
        assert(Wait(Phase::Exit)==4*Hz);
        for (int I=0;I<Hz*4/5;++I) {Draw("Передумать");assert(!H.Has("К Дюше"));Step();}
        Draw("К Дюше");
        if (!Attempt) {Step(1);Draw("Вручить");}
    }
    assert(B.Record(Pick,true) && B.Page==46);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Mom,Gate,Route,Pick,
        Width,Height,Pins,Views,Frames,Signals,Help);
}
}
int main()
{
    std::puts("hz,mom42,gate44,route,pick,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (int Mom:{1,2,3}) for (int Gate:{1,2,3})
        for (int Route:{0,1,2,3}) for (int Pick=1;Pick<=2+(Mom==3 && Gate!=2);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Mom,Gate,Route,Pick,int(View.X),int(View.Y));
}
