// node tools/test/unreal-style.mjs ./SamaraShop
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaFleetOrbit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaSamaraStyle.h"

namespace
{
using namespace PosadkaStyle;
using namespace PosadkaRail;
struct Part
{
    Node Stop;
    const char *Key,*Title,*Tab;
    int Axle=-1;
    const char* Name(int Id) const
    {
        if (Stop==Kit && Id==22) return "Комплекты Tico SX";
        if (Stop==Kit && Id==23) return "Комплекты Lanos";
        if (Stop==Kit && Id==21) return "Комплекты «Тройки»";
        if (Stop==Kit && Id==1) return "Комплекты «Шестёрки»";
        if (Stop==Hood && (Id==1 || Id==21)) return "Круглые фары";
        if (Stop==Kit && Id==10) return "Комплекты «Пятёрки»";
        if (Stop==Kit && Id==11) return "Комплекты «Семёрки»";
        if (Stop==Kit && Id==PosadkaLineup::Priora) return "Комплекты «Приоры»";
        if (Stop==Kit && Id==PosadkaLineup::Kalina) return "Комплекты «Калины»";
        if (Stop==Kit && Id==PosadkaLineup::Twelve) return "Комплекты «Двенашки»";
        if (Stop==Kit && Id==PosadkaLineup::Eleven) return "Комплекты «Универсала»";
        return Stop==Kit && Id==PosadkaLineup::Ten ? "Комплекты «Десятки»" : Title;
    }
};
constexpr Part Places[]={
    {Kit,"kit","Комплекты «Самары»","Обвесы"},
    {Bumper,"fbumper","Передний бампер","Перед"},
    {Headlight,"grille","Решётка радиатора","Решётка"},
    {RearBumper,"rbumper","Задний бампер","Зад"},
    {FrontRim,"rims","Передние колёса","",0},
    {RearRim,"rims","Задние колёса","",1}
};
constexpr Part Pair{Hood,"headlights","Блок-фары","Фары"};
constexpr Part Wing{Spoiler,"spoiler","Спойлер","Спойлер"};
const auto Skip=[](auto&&...){};

// Берём центры реально нарисованных кнопок. Название, команда и адрес
// категории проверяются независимо друг от друга.
struct Screen
{
    Card UI;
    Catalog& C;
    bool Label(const std::string& Name,Action A=Action::None,int Row=-1) const
    {
        bool Found=false;
        UI.Draw(C,{},Skip,[&](const std::string& Text,float X,float Y,float,unsigned,float Limit,bool Center)
        {
            // У спойлера заголовок и вкладка подписаны одинаково.
            if (C.QuickParts() && Y>=UI.Height-136 && Y<UI.Height-80) return;
            if (Text!=Name || (Name==Wing.Tab && Center!=(A==Action::Open))) return;
            assert(!Found && Y>0 && Y<UI.Height);
            assert(X>=(Center ? Limit/2 : 0) && X+(Center ? Limit/2 : Limit)<=UI.Width);
            Found=true;
            if (A==Action::None) return;
            auto Pointer=UI;
            Pointer.X=X;
            Pointer.Y=Y;
            const auto H=Pointer.Pick(C);
            assert(H.Command==A && H.Row==Row);
        },Skip);
        return Found;
    }
    void Click(const std::string& Name,Action A,int Row=-1)
    {
        assert(Label(Name,A,Row));
        C.Do(A,Row);
    }
};

void KitViews(Screen S)
{
    auto& C=S.C;
    assert(C.SamaraKit() && !C.RearKitView);
    const int Id=S.UI.VehicleIndex;
    const bool Sedan=Id==13;
    // Крайние точки запечённых углов заднего бампера и сплиттера
    // «Спринт» в двух ракурсах. Фиксируем знаки Y даже на дальнем борту.
    using Marks=std::vector<PosadkaPins::Anchor>;
    const double Shift=Id==PosadkaLineup::Eleven ? -2. : Id==PosadkaLineup::Twelve ? 9.5 : 0.;
    const auto Corners=Id==22 ? Marks{
        {0,-1,{-166.96,70.44,54.4},true},{0,-1,{-166.96,-70.44,13.97},true},
        {0,-1,{167.,-70.34,15.94},true},{0,-1,{167.,70.34,15.94},true}
    } : Id==23 ? Marks{
        {0,-1,{-203.7,83.9,59.24},true},{0,-1,{-203.7,-83.9,18.8},true},
        {0,-1,{203.7,-83.9,15.86},true},{0,-1,{203.7,83.9,15.86},true}
    } : Id==21 ? Marks{
        {0,-1,{-204.4,84.75,54.34},true},{0,-1,{-201.28,-85.63,16.84},true},
        {0,-1,{207.2,-85.35,18.8},true},{0,-1,{207.2,85.35,18.8},true}
    } : Id==1 ? Marks{
        {0,-1,{-212.26,87.77,53.72},true},{0,-1,{-212.26,-87.77,16.82},true},
        {0,-1,{214.3,-86.47,21.},true},{0,-1,{214.3,86.47,21.},true}
    } : PosadkaLineup::ClassicSedan(Id) ? Marks{
        {0,-1,{-210.,86.03,52.},true},{0,-1,{-210.,-86.03,17.},true},
        {0,-1,{213.55,-86.03,16.8},true},{0,-1,{213.55,86.03,16.8},true}
    } : Id==PosadkaLineup::Kalina ? Marks{
        {0,-1,{-202.,80.,55.},true},{0,-1,{-202.,-74.,55.},true},
        {0,-1,{202.,-75.,16.},true},{0,-1,{200.,84.,16.},true}
    } : Id==PosadkaLineup::Priora ? Marks{
        {0,-1,{-216.,80.,50.},true},{0,-1,{-218.4,-74.,50.},true},
        {0,-1,{216.6,-75.,16.},true},{0,-1,{211.,84.,16.},true}
    } : PosadkaLineup::TenFamily(Id) ? Marks{
        {0,-1,{-211.+Shift,80.,50.},true},{0,-1,{-213.+Shift,-74.,50.},true},
        {0,-1,{213.5,-75.,16.},true},{0,-1,{208.,84.,16.},true}
    } : Id==PosadkaLineup::Fifteen ? Marks{
        {0,-1,{-214.3,79.5,50.},true},{0,-1,{-217.8,-74.,50.},true},
        {0,-1,{216.,-75.,14.},true},{0,-1,{208.,82.,14.},true}
    } : Id==PosadkaLineup::Torp ? Marks{
        {0,-1,{-193.5,79.5,50.},true},{0,-1,{-197.,-74.,50.},true},
        {0,-1,{216.,-75.,14.},true},{0,-1,{208.,82.,14.},true}
    } : Marks{
        {0,-1,{Sedan ? -206.70 : -186.78,78.92,50.26},true},
        {0,-1,{Sedan ? -211.07 : -191.15,-73.94,50.26},true},
        {0,-1,{207.31,-75.03,17.65},true},{0,-1,{201.74,81.38,17.65},true}
    };
    PosadkaOrbit::Camera Rig;
    PosadkaOrbit::SetVehicle(Rig,Id,true);
    Rig.ShowCard(true);
    const auto Check=[&](bool Rear)
    {
        assert(C.RearKitView==Rear);
        const auto Plan=C.View();
        assert((Plan.T.Z<0.)==Rear);
        Rig.Look(Plan);
        const auto Shot=Rig.Tick(2.,S.UI.Width/S.UI.Height,true);
        assert(!Rig.Flying() && (Shot.Eye.X<0.)==Rear);
        // Активные привязки проецируются без отсечения скрытых кузовом
        // точек. Вся машина должна оставаться правее карточки 84 + 340.
        const auto Edges=PosadkaPins::Project(Corners,Shot,S.UI.Width,S.UI.Height,0,-1,false,Id);
        assert(Edges.size()==Corners.size());
        for (const auto& M:Edges) assert(M.X>424. && M.X<S.UI.Width-23.);
    };
    const auto Stock=C.Installed;
    Check(false);
    for (int I:{1,2})
    {
        S.Click(">",Action::NextOption);
        assert(C.Index==I && C.Pending());
        const auto Draft=C.Draft;
        S.Click("Tab    Вид сзади",Action::NextView);
        Check(true);
        assert(C.Index==I && C.Visible()==Draft && C.Installed==Stock);
        S.Click("<",Action::PrevOption);
        assert(C.Index==I-1 && C.RearKitView);
        S.Click(">",Action::NextOption);
        assert(C.Index==I && C.Visible()==Draft && C.RearKitView);
        C.Comparing=true;
        assert(!S.Label("Tab    Вид спереди") && C.Visible()==Stock);
        C.Do(Action::NextView);
        C.Do(Action::Apply);
        assert(C.Installed==Stock && C.Visible()==Stock);
        Check(true);
        C.Comparing=false;
        assert(C.Visible()==Draft && C.Index==I);
        S.Click("L    Список деталей",Action::List);
        assert(!S.Label("Tab    Вид спереди"));
        C.Do(Action::NextView);
        assert(C.Listing && C.RearKitView && C.Draft==Draft);
        S.Click("Backspace    Назад",Action::List);
        S.Click("Tab    Вид спереди",Action::NextView);
        Check(false);
        assert(C.Visible()==Draft && C.Index==I && C.Pending());
    }
    S.Click("Tab    Вид сзади",Action::NextView);
    S.Click("Перед",Action::Open,C.SectionOf("fbumper"));
    assert(!C.RearKitView && !C.Pending() && !S.Label("Tab    Вид сзади"));
    S.Click("Обвесы",Action::Open,C.BodyKitSection());
    Check(false);
    S.Click("Tab    Вид сзади",Action::NextView);
    S.Click("Backspace    Назад",Action::Close);
    assert(!C.Editing && !C.RearKitView && C.Installed==Stock);
}

void Cards(Screen S)
{
    const int Id=S.UI.VehicleIndex;
    const char* Open=Id==22 ? "Enter    Тюнинг Tico SX" : Id==23 ? "Enter    Тюнинг Lanos" :
        Id==21 ? "Enter    Тюнинг «Тройки»" : Id==1 ? "Enter    Тюнинг «Шестёрки»" :
        Id==10 ? "Enter    Тюнинг «Пятёрки»" : Id==11 ? "Enter    Тюнинг «Семёрки»" :
        Id==PosadkaLineup::Twelve ? "Enter    Тюнинг «Двенашки»" :
        Id==PosadkaLineup::Priora ? "Enter    Тюнинг «Приоры»" :
        Id==PosadkaLineup::Kalina ? "Enter    Тюнинг «Калины»" :
        Id==PosadkaLineup::Eleven ? "Enter    Тюнинг «Универсала»" :
        Id==PosadkaLineup::Ten ? "Enter    Тюнинг «Десятки»" : "Enter    Тюнинг «Самары»";
    auto& C=S.C;
    S.Click(Open,Action::Open,C.SectionOf("kit"));
    assert(C.Editing && C.Section==C.BodyKitSection());
    KitViews(S);
    S.Click(Open,Action::Open,C.SectionOf("kit"));
    // Своя сборка. При примерке меняется только подсветка отличий.
    const auto CheckAssembly=[&](bool Preview)
    {
        int Count=0;
        S.UI.Draw(C,{},Skip,[&](const std::string& Text,float X,float Y,float,unsigned Tint,float,bool)
        {
            if (Y!=521) return;
            const auto I=Count++;
            assert(I<3 && X==150+I*104);
            assert(Text==(I==0 ? "ЛИНИЯ" : I==1 ? "ЗАВОД" : "СПРИНТ"));
            assert(Tint==(Preview && I==2 ? Card::Sky : Card::White));
        },Skip);
        assert(Count==3);
    };
    S.Click("Перед",Action::Open,C.SectionOf("fbumper"));
    C.Pick(1);
    C.Do(Action::Apply);
    S.Click("Зад",Action::Open,C.SectionOf("rbumper"));
    C.Pick(2);
    CheckAssembly(true);
    C.Do(Action::Apply);
    S.Click("Обвесы",Action::Open,C.SectionOf("kit"));
    assert(C.Index<0 && S.Label("Индивидуальная сборка"));
    CheckAssembly(false);
    C.Pick(0);
    C.Do(Action::Apply);
    for (const auto& P:Places)
    {
        if (P.Axle>=0) continue;
        const int Row=C.SectionOf(P.Key);
        S.Click(P.Tab,Action::Open,Row);
        assert(C.Section==Row && !C.Pending() && C.Index==0 && S.Label(P.Name(Id)));
        for (const auto& To:Places) if (To.Axle<0)
            assert(S.Label(To.Tab,Action::Open,C.SectionOf(To.Key)));
        assert(S.Label("Заводской вариант") && !S.Label("Реснички"));
        assert(S.Label(Pair.Tab,Action::Open,C.SectionOf(Pair.Key))==PosadkaSamara::Paired(Id));
        assert(S.Label(Wing.Tab,Action::Open,C.SectionOf(Wing.Key))==PosadkaSamara::HasSpoiler(Id));
        S.Click("L    Список деталей",Action::List);
        assert(C.Listing);
        for (const auto& To:Places) if (To.Axle<0)
        {
            const int I=C.SectionOf(To.Key);
            const auto Prefix=(I<9 ? "0" : "")+std::to_string(I+1);
            assert(S.Label(Prefix+"    "+To.Name(Id),Action::Open,I));
        }
        S.Click("Backspace    Назад",Action::List);
        assert(!C.Listing && C.Section==Row);
        S.Click(">",Action::NextOption);
        assert(C.Pending() && C.Index==1 && S.Label("Линия"));
        assert(S.Label("Пробел    Сравнить",Action::Compare));
        C.Comparing=true; // В игре удержание пробела обрабатывается в PosadkaWorkshop.
        assert(S.Label("УСТАНОВЛЕНО") && !S.Label("Enter    Установить"));
        C.Comparing=false;
        S.Click(">",Action::NextOption);
        assert(C.Pending() && C.Index==2 && S.Label("Спринт"));
        S.Click("<",Action::PrevOption);
        assert(C.Index==1);
        S.Click("Enter    Установить",Action::Apply);
        assert(!C.Pending() && C.Index==1);
        S.Click("Del    Заводской вариант",Action::PickOption,0);
        assert(C.Pending() && C.Index==0);
        S.Click("Enter    Установить",Action::Apply);
        assert(!C.Pending() && C.Index==0);
        C.Do(Action::NextSlot);
        assert(C.Section==(Row+1)%int(C.Slots.size()));
        C.Do(Action::PrevSlot);
        assert(C.Section==Row);
    }
    S.Click("Backspace    Назад",Action::Close);
    assert(!C.Editing);
}

void IndependentPreset(Catalog Presets,const Part& P)
{
    Presets.Preset=Presets.Find("kit")->Options[1].Kit;
    Presets.TogglePreset();
    Presets.Do(Action::Open,Presets.SectionOf(P.Key));
    Presets.Pick(2);
    Presets.Do(Action::Apply);
    Presets.TogglePreset();
    assert(Presets.Installed.at(P.Key)==2 && Presets.Installed.at("grille")==0);
    Presets.TogglePreset();
    assert(Presets.Installed.at(P.Key)==2 && Presets.Installed.at("grille")==1);
}

void Headlights(Screen S)
{
    const int Id=S.UI.VehicleIndex;
    auto& C=S.C;
    const int Row=C.SectionOf(Pair.Key);
    if (!PosadkaSamara::Paired(Id))
    {
        assert(Row<0 && !C.PairedHeadlights());
        return;
    }
    const auto Stock=C.Installed;
    assert(C.PairedHeadlights() && Row>=0 && C.Installed.at(Pair.Key)==0);
    C.Do(Action::Open,C.BodyKitSection());
    S.Click(Pair.Tab,Action::Open,Row);
    assert(S.Label(Pair.Name(Id)) && S.Label("Заводские") && !C.Pending());
    S.Click("L    Список деталей",Action::List);
    S.Click(std::to_string(Row+1)+"    "+Pair.Name(Id),Action::Open,Row);
    assert(!C.Listing && C.Section==Row && C.Current().Options.size()==3);
    const auto Check=[&](int N)
    {
        assert(C.Visible().at(Pair.Key)==N);
        for (int K:{5,6})
        {
            const char* Model=Id==22 ? "tico" : Id==23 ? "lanos" : Id==21 ? "vaz2103" : Id==1 ? "klassik" : Id==4 ? "partner" : Id==5 ? "granit" : Id==7 ? "vaz2111" :
                Id==10 ? "vaz2105" : Id==11 ? "vaz2107" : Id==14 ? "vaz2110" : "vaz2112";
            const auto Name=std::string("panel_")+Model+"_"+std::to_string(K)+
                (N ? "_style"+std::to_string(N) : "");
            assert(PosadkaSamara::InstalledAsset(Id,K,C.Visible())==Name);
            if (K==5) assert(C.Current().Options[N].Mesh==Name);
        }
    };
    Check(0);
    S.Click(">",Action::NextOption);
    Check(1);
    assert(S.Label("Хрусталь") && C.Pending() && C.Installed==Stock);
    S.Click("I    Рассмотреть",Action::Magnify);
    S.Click(">",Action::NextOption);
    Check(2);
    assert(C.Magnified && S.Label("Графит") && C.View().Dist<C.NormalView().Dist);
    S.Click("I    К карточке",Action::Magnify);
    C.Comparing=true;
    Check(0);
    C.Do(Action::Apply);
    assert(C.Installed==Stock && S.Label("УСТАНОВЛЕНО") && !S.Label("Enter    Установить"));
    C.Comparing=false;
    Check(2);
    S.Click("Enter    Установить",Action::Apply);
    S.Click("Обвесы",Action::Open,C.BodyKitSection());
    assert(C.Index==0);
    for (int N:{1,2,0})
    {
        C.Pick(N);
        assert(C.Visible().at(Pair.Key)==2 && C.Selected().Kit.size()==3);
        S.Click("Enter    Установить",Action::Apply);
        assert(C.Installed.at(Pair.Key)==2 && C.Index==N);
    }
    S.Click(Pair.Tab,Action::Open,Row);
    assert(C.Index==2);
    S.Click("<",Action::PrevOption);
    Check(1);
    S.Click("Backspace    Назад",Action::Close);
    assert(!C.Editing && C.Installed.at(Pair.Key)==2);
    C.Do(Action::Open,Row);
    S.Click("Del    Заводские фары",Action::PickOption,0);
    Check(0);
    S.Click("Enter    Установить",Action::Apply);
    S.Click("Backspace    Назад",Action::Close);
    assert(C.Installed==Stock);
    IndependentPreset(C,Pair);
}

// Внешние границы обоих вариантов на каждой модели, в сантиметрах UE.
struct WingLimits {double Rear,Front,Bottom,Top;};
WingLimits Limits(int Id)
{
    return Id==21 ? WingLimits{-193.,-169.34,93.61,108.97} :
        PosadkaLineup::ClassicStyle(Id) ? WingLimits{-200.70,-177.04,Id==1 ? 93.32 : 95.01,108.97} :
        Id==4 ? WingLimits{-206.,-180.,96.,112.} :
        Id==5 ? WingLimits{-199.,-174.,98.,116.} : Id==13 ? WingLimits{-210.,-188.,88.,107.} :
        WingLimits{-206.,-178.,94.,112.};
}

void Wings(Screen S)
{
    const int Id=S.UI.VehicleIndex;
    auto& C=S.C;
    const int Row=C.SectionOf(Wing.Key);
    if (Id!=1 && Id!=4 && Id!=5 && Id!=10 && Id!=11 && Id!=13 && Id!=14 && Id!=21)
    {
        assert(Row<0 && !C.SedanSpoiler() && !C.Installed.contains(Wing.Key));
        return;
    }
    const auto Stock=C.Installed;
    assert(Row>=0 && C.SedanSpoiler() && Stock.at(Wing.Key)==0);
    C.Do(Action::Open,C.SectionOf("rbumper"));
    S.Click(">",Action::NextOption);
    assert(C.Pending());
    S.Click(Wing.Tab,Action::Open,Row);
    assert(C.Section==Row && !C.Pending() && C.Visible()==Stock && S.Label(Wing.Title));
    S.Click("L    Список деталей",Action::List);
    S.Click(std::to_string(Row+1)+"    "+Wing.Title,Action::Open,Row);
    assert(!C.Listing && C.Section==Row && C.Current().Options.size()==3);
    const auto Strip=[&](int N)
    {
        assert(C.QuickParts());
        auto Mouse=S.UI;
        Mouse.X=Mouse.QuickLeft(C)+Mouse.QuickWidth(C)*(N+.5f);
        Mouse.Y=Mouse.Height-107;
        const auto Pressed=Mouse.Pick(C);
        assert(Mouse.OverQuickParts(C) && Pressed.Command==Action::PickOption && Pressed.Row==N);
        C.Do(Pressed.Command,Pressed.Row);
        assert(C.Index==N && C.IsFitted(N)==(C.Installed.at(Wing.Key)==N));
        C.Comparing=true;
        assert(!Mouse.OverQuickParts(C) && Mouse.Pick(C).Command==Action::None);
        C.Comparing=false;
    };
    for (int N:{2,1,0}) Strip(N);
    const auto [Rear,Front,Bottom,Top]=Limits(Id);
    const auto Check=[&](int N)
    {
        const auto Name=std::string("panel_")+(Id==4 ? "partner" : Id==5 ? "granit" :
            Id==21 ? "vaz2103" : Id==1 ? "klassik" : Id==10 ? "vaz2105" : Id==11 ? "vaz2107" : Id==13 ? "vaz21099" : "vaz2110")+
            "_14"+(N ? "_style"+std::to_string(N) : "");
        const auto& Item=C.Selected();
        assert(C.Index==N && C.Visible().at(Wing.Key)==N && Item.Mesh==Name && Item.Price==0);
        assert(Item.Pin.X>=Rear && Item.Pin.X<=Front && Item.Pin.Y==0.);
        assert(Item.Pin.Z>=Bottom && Item.Pin.Z<=Top);
        assert(PosadkaSamara::InstalledAsset(Id,14,C.Visible())==Name);
        assert(S.Label(N==1 ? "Кромка" : N==2 ? "На опорах" : "Без спойлера"));
        assert(S.Label("Совместим с любым обвесом") && S.Label("Бесплатно")==C.Pending());
        assert(!S.Label("Enter    Купить") && S.Label("ПРИМЕРКА")==C.Pending());
        assert(S.Label("Пробел    Сравнить",Action::Compare));
    };
    Check(0);
    for (int N:{1,2})
    {
        const auto Previous=C.Installed;
        S.Click(">",Action::NextOption);
        Check(N);
        assert(C.Pending() && C.Installed==Previous);
        C.Comparing=true;
        C.Do(Action::Apply);
        assert(C.Visible()==Previous && C.Installed==Previous && S.Label("УСТАНОВЛЕНО"));
        C.Comparing=false;
        S.Click("Enter    Установить",Action::Apply);
        Check(N);
        auto Expected=Stock;
        Expected[Wing.Key]=N;
        assert(C.Installed==Expected && !C.Pending());
    }
    S.Click("Обвесы",Action::Open,C.BodyKitSection());
    for (int N:{1,2,0})
    {
        C.Pick(N);
        assert(C.Visible().at(Wing.Key)==2 && C.Selected().Kit.size()==3);
        S.Click("Enter    Установить",Action::Apply);
        assert(C.Installed.at(Wing.Key)==2 && C.Index==N);
    }
    S.Click(Wing.Tab,Action::Open,Row);
    S.Click("Del    Снять спойлер",Action::PickOption,0);
    Check(0);
    S.Click("Backspace    Назад",Action::Close);
    assert(!C.Editing && C.Installed.at(Wing.Key)==2);
    C.Do(Action::Open,Row);
    S.Click("Del    Снять спойлер",Action::PickOption,0);
    S.Click("Enter    Установить",Action::Apply);
    S.Click("Backspace    Назад",Action::Close);
    assert(C.Installed==Stock);
    IndependentPreset(C,Wing);
}

void Tour(Screen S,bool Side)
{
    auto& C=S.C;
    const int Id=S.UI.VehicleIndex;
    const double W=S.UI.Width,H=S.UI.Height;
    const auto Points=C.Points();
    const bool Lamps=PosadkaSamara::Paired(Id);
    const bool Spoilers=PosadkaSamara::HasSpoiler(Id);
    assert(Points.size()==std::size(Places)+Lamps+Spoilers);
    S.Click("H    Выбор на машине",Action::TogglePins);
    assert(C.PinMode && S.Label("Стрелки    Выбор детали") && S.Label("Enter    Открыть",Action::Open));
    S.UI.HasFocus=false;
    assert(!S.Label("Enter    Открыть") && S.Label("Выберите метку"));
    S.UI.HasFocus=true;
    Cursor P;
    PosadkaOrbit::Camera Rig;
    PosadkaOrbit::SetVehicle(Rig,Id,true);
    auto General=Rig.Pose();
    if (Side) General.Yaw=-General.Yaw;
    Rig.Look(General);
    const auto Overview=Rig.Tick(2.,W/H,true);
    const auto Free=[&](const auto& Shot)
    {
        return PosadkaPins::Project(Points,Shot,W,H,-1,-1,false,Id);
    };
    const auto HomePins=Free(Overview);
    // В исходном ракурсе задний бампер и спойлер закрыты кузовом.
    assert(HomePins.size()==std::size_t(5+Lamps));
    for (const auto& M:HomePins)
        assert(M.Section!=C.SectionOf("rbumper") && M.Section!=C.SectionOf(Wing.Key) &&
               PosadkaPins::Pick(HomePins,M.X,M.Y)==&M-HomePins.data());
    assert(!P.Step(C,-1) && !P.Step(C,4));
    const auto Step=[&](int Arrow,Node Expected,bool Flip)
    {
        assert(P.Step(C,Arrow,Side));
        assert(P.Index==Expected && P.Flip==Flip);
        const auto It=Expected==Pair.Stop ? &Pair : Expected==Wing.Stop ? &Wing :
            std::find_if(std::begin(Places),std::end(Places),[&](auto D){return D.Stop==Expected;});
        assert(It!=std::end(Places) && P.Section==C.SectionOf(It->Key) && P.Axle==It->Axle);
        const auto View=P.ViewFor(C);
        Rig.Look(View);
        const auto Shot=Rig.Tick(2.,W/H,true);
        assert(!Rig.Flying() && (Shot.Eye.Y<0.)==Flip);
        const auto Marks=PosadkaPins::Project(Points,Shot,W,H,P.Section,P.Axle,false,Id);
        P.Animate(Marks,2.,Rig);
        assert(P.ShowLabel && P.Selected>=0 && PosadkaPins::Pick(Marks,P.X,P.Y)==P.Selected);
        assert(P.X>=23 && P.X<=W-23 && P.Y>=123 && P.Y<=H-134);
        const auto Open=Free(Shot);
        const int Hover=PosadkaPins::Pick(Open,P.X,P.Y);
        Cursor Mouse;
        assert(Hover>=0 && Mouse.At(C,Open[Hover],Flip));
        assert(Mouse.Index==P.Index && Mouse.Flip==P.Flip && Mouse.Section==P.Section && Mouse.Axle==P.Axle);
        std::string Caption;
        S.UI.DrawPins(C,Marks,Skip,[&](const std::string& Text,double X,double Y,auto...)
        {
            assert(X>=114 && X<=W-114 && Y>=16 && Y<=H-82);
            Caption=Text;
        },Skip,&P);
        assert(Caption==It->Name(Id));
        if (P.Axle>=0) return;
        C.Do(Action::Open,Mouse.Section);
        assert(C.Editing && C.Current().Id==It->Key && S.Label(It->Name(Id)));
        for (bool CloseUp:{false,true})
        {
            if (CloseUp)
            {
                if (P.Index==Kit) { assert(!S.Label("I    Рассмотреть")); break; }
                S.Click("I    Рассмотреть",Action::Magnify);
                assert(C.Magnified && C.View().Dist<C.NormalView().Dist);
            }
            // При открытии карточки комплект сохраняет общий план.
            auto Plan=C.View();
            if (Flip && P.Index!=Kit) Plan.Yaw=-Plan.Yaw;
            Rig.ShowCard(!CloseUp,.12,P.Index==Bumper);
            Rig.Look(Plan);
            const auto Frame=Rig.Tick(2.,W/H,true);
            if (P.Index==Wing.Stop)
            {
                // В карточке показываем крыло целиком, в увеличении — ближнюю опору.
                const auto [Rear,Front,Bottom,Top]=Limits(Id);
                const double End=PosadkaLineup::ClassicStyle(Id) ? 67.15 : 64.;
                std::vector<PosadkaPins::Anchor> Bounds;
                for (double X:{Rear,Front})
                    for (double Z:{Bottom,Top})
                        for (double Y:{CloseUp ? 36. : -End,CloseUp ? 55. : End})
                            Bounds.push_back({0,-1,{X,Flip ? -Y : Y,Z},true});
                const auto Edges=PosadkaPins::Project(Bounds,Frame,W,H,0,-1,false,Id);
                assert(Edges.size()==Bounds.size());
                double Left=W,Right=0.;
                for (const auto& M:Edges)
                {
                    assert(M.X>(CloseUp ? 23. : 472.) && M.X<W-23. && M.Y>106. && M.Y<H-96.);
                    Left=std::min(Left,M.X);
                    Right=std::max(Right,M.X);
                }
                assert(Right-Left>H*.5);
            }
            if ((Id==22 || Id==23) && (P.Index==Bumper || P.Index==RearBumper || P.Index==Headlight))
            {
                // Лицевые поверхности бамперов, обе ПТФ и решётка.
                // При увеличении проверяем ближнюю сторону или всю решётку.
                const bool Grill=P.Index==Headlight,Back=P.Index==RearBumper;
                struct Edges3D { double CenterX,EdgeX,EdgeY,EndX,EndY,Low,High; };
                const auto Box=Id==22 ?
                    (Grill ? Edges3D{160.34,151.67,32.23,0.,0.,54.,69.54} :
                     Back ? Edges3D{-166.96,-163.,59.,-140.15,70.44,13.97,54.4} :
                            Edges3D{167.,160.,59.,104.77,70.34,15.94,55.66}) :
                    (Grill ? Edges3D{199.,193.,33.,0.,0.,54.,70.} :
                     Back ? Edges3D{-202.,-194.,68.,-166.85,83.9,18.8,59.24} :
                            Edges3D{203.7,185.,68.,152.85,83.9,15.86,52.24});
                std::vector<PosadkaPins::Anchor> Bounds;
                for (int Sign:{-1,1})
                {
                    if (CloseUp && !Grill && (Sign<0)!=Flip) continue;
                    for (double Z:{Box.Low,Box.High})
                    {
                        Bounds.push_back({0,-1,{Box.CenterX,0.,Z},true});
                        Bounds.push_back({0,-1,{Box.EdgeX,Sign*Box.EdgeY,Z},true});
                        if (!Grill) Bounds.push_back({0,-1,{Box.EndX,Sign*Box.EndY,Z},true});
                    }
                    if (P.Index==Bumper)
                        for (int Style:{1,2})
                        {
                            const auto Fog=PosadkaSamara::FogPosition(Id,Style);
                            Bounds.push_back({0,-1,{Fog.X,Sign*Fog.Y,Fog.Z},true});
                        }
                }
                const auto Edges=PosadkaPins::Project(Bounds,Frame,W,H,0,-1,false,Id);
                assert(Edges.size()==Bounds.size());
                for (const auto& M:Edges) assert(M.X>(CloseUp ? 23. : 472.) && M.X<W-23. && M.Y>106. && M.Y<H-96.);
            }
            if (P.Index==Pair.Stop)
            {
                // Границы блок-фар от внутренней кромки до поворотника.
                // С карточкой видны обе, при увеличении — ближняя целиком.
                std::vector<PosadkaPins::Anchor> Bounds;
                for (int Sign:{-1,1})
                {
                    if (CloseUp && (Sign<0)!=Flip) continue;
                    struct LampBounds { double X0,Y0,X1,Y1,Low,High; };
                    const auto Box=Id==22 ? LampBounds{160.,31.5,150.15,63.,55.82,69.22} :
                        Id==23 ? LampBounds{194.48,33.24,168.18,80.66,53.14,69.83} :
                        Id==21 ? LampBounds{200.4,36.65,183.80,70.49,52.55,76.18} :
                        Id==1 ? LampBounds{204.3,37.2,202.,70.06,51.91,75.94} :
                        PosadkaLineup::ClassicSedan(Id) ?
                        LampBounds{Id==11 ? 209.3 : 207.4,37.59,196.6,71.15,57.57,76.23} :
                        Id==PosadkaLineup::Priora ? LampBounds{209.,43.5,178.5,80.1,56.66,76.9} :
                        Id==PosadkaLineup::Kalina ? LampBounds{194.58,36.85,172.87,73.64,56.15,75.06} :
                        LampBounds{205.4,31.8,189.5,80.1,58.2,72.4};
                    for (double Z:{Box.Low,Box.High})
                    {
                        Bounds.push_back({0,-1,{Box.X0,Sign*Box.Y0,Z},true});
                        Bounds.push_back({0,-1,{Box.X1,Sign*Box.Y1,Z},true});
                    }
                }
                const auto Edges=PosadkaPins::Project(Bounds,Frame,W,H,0,-1,false,Id);
                assert(Edges.size()==Bounds.size());
                for (const auto& M:Edges) assert(M.X>(CloseUp ? 23. : 472.) && M.X<W-23. && M.Y>106. && M.Y<H-96.);
            }
            const auto Pins=Free(Frame);
            const auto Target=std::find_if(Pins.begin(),Pins.end(),[&](auto M){return M.Section==P.Section;});
            assert(Target!=Pins.end() && (CloseUp || Target->X>472.));
            assert(PosadkaPins::Pick(Pins,Target->X,Target->Y)==Target-Pins.begin());
            if (CloseUp) S.Click("I    К карточке",Action::Magnify);
        }
        S.Click("Backspace    Назад",Action::Close);
        Rig.ShowCard(false);
        Rig.Look(View);
        const auto Back=Rig.Tick(2.,W/H,true);
        assert(C.PinMode && !C.Editing && !Rig.Flying());
        assert((Back.Eye-Shot.Eye).Length()<1.e-6 && (Back.Target-Shot.Target).Length()<1.e-6);
    };
    const int Across=Side ? 1 : 0;
    Step(3,Kit,Side);
    if (Lamps) Step(3,Pair.Stop,Side);
    Step(3,Headlight,Side);
    Step(3,Bumper,Side);
    for (auto N:{FrontRim,RearRim,RearBumper}) Step(Across,N,Side);
    if (Spoilers)
    {
        Step(2,Wing.Stop,Side);
        Step(3,RearBumper,Side);
    }
    for (auto N:{RearRim,FrontRim,Bumper}) Step(Across,N,!Side);
    Step(2,Headlight,!Side);
    if (Lamps) Step(2,Pair.Stop,!Side);
    Step(2,Kit,!Side);
    S.Click("H    Общий вид",Action::TogglePins);
    P.Release();
    assert(!P.Active() && !C.PinMode);
}
}

int main()
{
    PosadkaStickers::Editor Stamps;
    const auto Source=PosadkaFixture::Read(Stamps);
    for (int Id:{1,2,3,4,5,7,10,11,12,13,14,15,16,21,22,23})
    {
        FleetWheels F;
        const auto Center=[&](int K)
        {
            if (PosadkaLineup::ClassicStyle(Id))
                return K==1 ? PosadkaOrbit::Vec{.691510737,.280800008,1.27} :
                              PosadkaOrbit::Vec{.692722920,.280800008,-1.15};
            const auto P=PosadkaLineup::Hub(K,Id);
            return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
        };
        assert(F.Init(Source,PosadkaLineup::Cars[Id].Base,Center(1),Center(3),false,false,false,Id));
        if (Id==22)
        {
            Card Panel{1280,720};
            Panel.VehicleIndex=Id;
            assert(Panel.QuickNote(*F.Menu.Find("headlights"),2)==std::string_view("Линза и световод"));
            assert(Panel.QuickNote(*F.Menu.Find("fbumper"),1)==std::string_view("ПТФ в рамках"));
            assert(Panel.QuickNote(*F.Menu.Find("fbumper"),2)==std::string_view("Круглые ПТФ"));
            assert(Panel.QuickNote(*F.Menu.Find("rbumper"),1)==std::string_view("Светлый кант"));
            assert(Panel.QuickNote(*F.Menu.Find("grille"),2)==std::string_view("Вишнёвый кант"));
        }
        if (Id==23)
        {
            Card Panel{1280,720};
            Panel.VehicleIndex=Id;
            assert(Panel.QuickNote(*F.Menu.Find("headlights"),2)==std::string_view("Линза и кольцо"));
            assert(Panel.QuickNote(*F.Menu.Find("fbumper"),1)==std::string_view("Овальные ПТФ"));
            assert(Panel.QuickNote(*F.Menu.Find("fbumper"),2)==std::string_view("Круглые ПТФ"));
            assert(Panel.QuickNote(*F.Menu.Find("rbumper"),1)==std::string_view("Тёмный кант"));
            assert(Panel.QuickNote(*F.Menu.Find("grille"),2)==std::string_view("Красная полоса"));
        }
        if (Id==21)
        {
            Card Panel{1280,720};
            Panel.VehicleIndex=Id;
            assert(Panel.QuickNote(*F.Menu.Find("headlights"),2)==std::string_view("Перекладины"));
            assert(Panel.QuickNote(*F.Menu.Find("fbumper"),2)==std::string_view("Жёлтые фонари"));
            assert(Panel.QuickNote(*F.Menu.Find("rbumper"),1)==std::string_view("Хромовая полоса"));
            assert(Panel.QuickNote(*F.Menu.Find("grille"),2)==std::string_view("Чёрные соты"));
        }
        if (Id==1)
        {
            Card Panel{1280,720};
            Panel.VehicleIndex=Id;
            assert(Panel.QuickNote(*F.Menu.Find("headlights"),2)==std::string_view("Перекрестия"));
            assert(Panel.QuickNote(*F.Menu.Find("fbumper"),1)==std::string_view("Без клыков"));
            assert(Panel.QuickNote(*F.Menu.Find("rbumper"),2)==std::string_view("Жалюзи"));
            assert(Panel.QuickNote(*F.Menu.Find("grille"),1)==std::string_view("Шесть ламелей"));
        }
        if (Id==10 || Id==11)
        {
            Card Panel{1280,720};
            Panel.VehicleIndex=Id;
            assert(Panel.QuickNote(*F.Menu.Find("headlights"),2)==std::string_view("Круглая линза"));
            assert(Panel.QuickNote(*F.Menu.Find("rbumper"),2)==std::string_view("Юбка с рёбрами"));
            assert(Panel.QuickNote(*F.Menu.Find("grille"),2)==std::string_view("Красный кант"));
        }
        const auto Stock=F.Menu.Installed;
        for (float Width:{1280.f,1680.f,2560.f})
        {
            Screen S{{Width,720},F.Menu};
            S.UI.VehicleIndex=Id;
            S.UI.CanPaintBody=true;
            S.UI.Charge=0;
            Cards(S);
            Headlights(S);
            Wings(S);
            for (bool Side:{false,true}) Tour(S,Side);
            assert(F.Menu.Installed==Stock);
        }
    }
    // С ближайшей машины без обвесов одна клавиша E ведёт к 2105.
    FleetWheels Niva;
    assert(Niva.Init(Source,1,{.705,.3432,1.165},{.69,.3432,-1.035},false,false,false,0,true,true));
    Screen Hint{{1280,720},Niva.Menu};
    Hint.UI.VehicleIndex=9;
    Hint.UI.CanPaintBody=true;
    assert(Hint.Label("Обвесы доступны на «Пятёрке»") && Hint.Label("E"));
    Hint.UI.VehicleIndex=21;
    assert(Hint.Label("Обвесы доступны на Tico SX") && Hint.Label("E"));
    Hint.UI.VehicleIndex=22;
    assert(Hint.Label("Обвесы доступны на Lanos") && Hint.Label("E"));
    std::cout<<"Samara shop OK, 16 cars, 2 sides, 3 aspect ratios, 11 independent headlight sets, 8 sedan spoilers\n";
}
