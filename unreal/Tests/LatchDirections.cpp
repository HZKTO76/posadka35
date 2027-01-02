// №44. Команды игры для Canvas и метка на карте. Шрифт проверяется в UE.
#define P35_LATCH_DIRECTIONS
#include "DawnDirections.cpp"
#include "LatchHud.inl"

namespace
{
namespace X=PosadkaLatch;
using Phase=X::Phase;
void Run(int Hz,int Mom,int Home,bool Edited,int Pick,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Knock;
    auto& C=M.Auto;
    B={};
    while (B.Page<41)
    {
        const int N=B.Page;
        assert(B.Record(N==34 ? Home:N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 ? 2:1,true));
    }
    assert(B.Record(1,true));B.JointCall=Mom==3;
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
        assert(H.Messages.size()==1 && H.Has("Ворота Мамы") && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.LatchDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==44 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert(H.Lines.empty() && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
            assert(H.Has("Передумать")== (V.Now==Phase::Review));
            assert(H.Has("Забрать связку")==V.Ready());
            assert(H.Has("Повторить")== (V.Now==Phase::Miss));
            assert(H.Has("1    Позвать соседей")== (V.Now==Phase::Choose));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ЧУЖИЕ КЛЮЧИ"));
        ++Frames;
        assert(Frames<160*Hz);
    };
    const auto OtherPage=[&]()
    {
        H.Map(M,H.W0,H.H0);assert(!H.Has("Ворота Мамы"));
        H.Reset();H.LatchDirection(M,Top,H.W0,H.H0);
        assert(H.Messages.empty() && H.Boxes.empty());
    };
    assert(B.Record(Mom,true));OtherPage();assert(B.Record(1,true) && B.Page==44);B.ShortCut=Edited;
    assert(B.Extra(34)==(Home==3));Pin();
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
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("К воротам"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Yard.X+X::Road::Radius)+.01,100.*Yard.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");assert(H.Lines.empty() && !H.Has("Читка"));C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.bLatchMissing=true;Draw("недоступна");M.bLatchMissing=false;
    Draw("К воротам");assert(H.Has("Читка") && H.Has(Edited ? "только Вайпер":"Дюша"));

    const auto Step=[&](int Key=0,bool Act=false)
    {
        V.Advance(1./Hz,Key,Act);
        M.LatchOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        for (int I=0;I<Hz*12 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    V.Begin(B,{});Wait(Phase::Arrival);
    Draw(Edited ? "без Дюши":"весь дубль");
    assert(H.Has("035")==(Home==3) && H.Has("соседку")==(Home==2));
    Step(0,true);Wait(Phase::Replay);
    Step(2);Draw("Отойти");assert(!H.Has("Ввязаться"));
    for (int I=0;I<Hz;++I) Step();
    Draw("Ввязаться");Step(1);Draw("Позвать");
    Step(Pick);
    if (Pick==1)
    {
        Draw("Стукнуть");Step(0,true);
        for (int I=0;V.Now==Phase::First && I<Hz;++I)
        {
            Draw(V.Line());assert(H.Has("СЕЙЧАС")==V.Window());Signals+=V.Window();Step();
        }
        assert(Signals==Hz*4/10);
        Draw("Помощь");Step(2);Draw("[2");Wait(Phase::Miss);
        for (;Help<6*Hz;++Help) {Draw("Стукнуть с Царёвым");Step();}
        Step(0,true);Wait(Phase::First);Wait(Phase::Second);
    }
    else if (Pick==2)
    {
        for (int I=0;I<Hz;++I) Step();
        Step(0,true);
    }
    assert(V.Now==Phase::Answer);
    M.StopStarlet();Draw("Продолжить");assert(H.Has("Сбросить"));Pin();
    V.Begin(B,M.LatchOrder);
    Wait(Phase::Answer);Wait(Phase::Tray);Wait(Phase::Exit);
    Draw("Передумать");
    for (int I=0;I<Hz;++I) {Draw("Передумать");Step();}
    Draw("Забрать связку");
    assert(B.Record(Pick,true) && B.Page==45);OtherPage();
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Mom,Home,Edited,Pick,
        Width,Height,Pins,Views,Frames,Signals,Help);
}
}

int main()
{
    std::puts("hz,mom42,home34,edited,pick,width,height,pins,bearings,frames,lit,assisted_frames");
    for (int Hz:{30,60,120}) for (int Mom:{1,2,3}) for (int Home:{1,2,3})
        for (bool Edited:{false,true}) for (int Pick=1;Pick<=(Home==1 ? 2:3);++Pick)
            for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Mom,Home,Edited,Pick,int(View.X),int(View.Y));
}
