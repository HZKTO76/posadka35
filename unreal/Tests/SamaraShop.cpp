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
            if (Text!=Name) return;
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
    const auto Corners=Id==PosadkaLineup::Kalina ? Marks{
        {0,-1,{-202.,80.,55.},true},{0,-1,{-202.,-74.,55.},true},
        {0,-1,{202.,-75.,16.},true},{0,-1,{200.,84.,16.},true}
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
    const char* Open=Id==PosadkaLineup::Twelve ? "Enter    Тюнинг «Двенашки»" :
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
    assert(S.Label(Pair.Title) && S.Label("Заводские") && !C.Pending());
    S.Click("L    Список деталей",Action::List);
    S.Click(std::to_string(Row+1)+"    "+Pair.Title,Action::Open,Row);
    assert(!C.Listing && C.Section==Row && C.Current().Options.size()==3);
    const auto Check=[&](int N)
    {
        assert(C.Visible().at(Pair.Key)==N);
        for (int K:{5,6})
        {
            const char* Model=Id==5 ? "granit" : Id==7 ? "vaz2111" : Id==14 ? "vaz2110" : "vaz2112";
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
    auto Presets=C;
    Presets.Preset=C.Find("kit")->Options[1].Kit;
    Presets.TogglePreset();
    Presets.Do(Action::Open,Row);
    Presets.Pick(2);
    Presets.Do(Action::Apply);
    Presets.TogglePreset();
    assert(Presets.Installed.at(Pair.Key)==2 && Presets.Installed.at("grille")==0);
    Presets.TogglePreset();
    assert(Presets.Installed.at(Pair.Key)==2 && Presets.Installed.at("grille")==1);
}

void Tour(Screen S,bool Side)
{
    auto& C=S.C;
    const int Id=S.UI.VehicleIndex;
    const double W=S.UI.Width,H=S.UI.Height;
    const auto Points=C.Points();
    const bool Lamps=PosadkaSamara::Paired(Id);
    assert(Points.size()==std::size(Places)+Lamps);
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
    // В исходном ракурсе задний бампер закрыт кузовом.
    assert(HomePins.size()==std::size_t(5+Lamps));
    for (const auto& M:HomePins)
        assert(M.Section!=C.SectionOf("rbumper") && PosadkaPins::Pick(HomePins,M.X,M.Y)==&M-HomePins.data());
    assert(!P.Step(C,-1) && !P.Step(C,4));
    const auto Step=[&](int Arrow,Node Expected,bool Flip)
    {
        assert(P.Step(C,Arrow,Side));
        assert(P.Index==Expected && P.Flip==Flip);
        const auto It=Expected==Pair.Stop ? &Pair : std::find_if(std::begin(Places),std::end(Places),[&](auto D){return D.Stop==Expected;});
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
            if (P.Index==Pair.Stop)
            {
                // Границы блок-фар от внутренней кромки до поворотника.
                // С карточкой видны обе, при увеличении — ближняя целиком.
                std::vector<PosadkaPins::Anchor> Bounds;
                for (int Sign:{-1,1})
                {
                    if (CloseUp && (Sign<0)!=Flip) continue;
                    const bool Kalina=Id==PosadkaLineup::Kalina;
                    for (double Z:{Kalina ? 56.15 : 58.2,Kalina ? 75.06 : 72.4})
                    {
                        Bounds.push_back({0,-1,{Kalina ? 194.58 : 205.4,Sign*(Kalina ? 36.85 : 31.8),Z},true});
                        Bounds.push_back({0,-1,{Kalina ? 172.87 : 189.5,Sign*(Kalina ? 73.64 : 80.1),Z},true});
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
    for (int Id:{2,3,5,7,12,13,14,15,16})
    {
        FleetWheels F;
        const auto Center=[&](int K)
        {
            const auto P=PosadkaLineup::Hub(K,Id);
            return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
        };
        assert(F.Init(Source,PosadkaLineup::Cars[Id].Base,Center(1),Center(3),false,false,false,Id));
        const auto Stock=F.Menu.Installed;
        for (float Width:{1280.f,1680.f,2560.f})
        {
            Screen S{{Width,720},F.Menu};
            S.UI.VehicleIndex=Id;
            S.UI.CanPaintBody=true;
            Cards(S);
            Headlights(S);
            for (bool Side:{false,true}) Tour(S,Side);
            assert(F.Menu.Installed==Stock);
        }
    }
    std::cout<<"Samara shop OK, 9 cars, 2 sides, 3 aspect ratios, 4 independent headlight pairs\n";
}
