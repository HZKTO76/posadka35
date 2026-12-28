// Данные и логика примерки не зависят от UE. Цены справочные, сохранения здесь не меняются.
#pragma once

#include "PosadkaPins.h"
#include "PosadkaNivaParts.h"
#include "PosadkaInspection.h"
#include "PosadkaStance.h"
#include "PosadkaPerf.h"
#include "PosadkaLacquer.h"
#include <array>
#include <map>
#include <string>
#include <vector>

namespace PosadkaStyle
{
using Build = std::map<std::string,int>;
struct Fit { Build When; std::string Mesh; };
struct Offset { Build When; int Axle; double Metres; };

struct Choice
{
    std::string Name, Brand, Description, Mesh, Color;
    std::string Atlas, Thumb;
    int Price = 0, Logo = -1, Panels = 0;
    PosadkaOrbit::View Pose;
    PosadkaOrbit::Vec Pin;
    // Четыре привязки в каждой строке, начиная с заводского диаметра.
    std::vector<std::vector<std::string>> BySize;
    bool FixedToHub = false;
    std::vector<Fit> Fits;
    std::vector<double> Finish;
    Build Kit;
};
struct Slot
{
    std::string Id, Name;
    std::vector<Choice> Options;
    std::vector<PosadkaOrbit::View> Axles;
    PosadkaOrbit::View CloseUp{};
    bool Wheel() const { return !Axles.empty(); }
};

inline bool Matches(const Build& Parts, const Build& Filter)
{
    for (const auto& [Id, Value] : Filter)
    {
        auto It = Parts.find(Id);
        if (It == Parts.end() || It->second != Value) return false;
    }
    return true;
}

inline const std::string& FittedMesh(const Choice& Option, const Build& Parts)
{
    for (const auto& Rule : Option.Fits)
        if (Matches(Parts, Rule.When)) return Rule.Mesh;
    return Option.Mesh;
}

enum class Action { None, Open, Close, PrevSlot, NextSlot, PrevOption, NextOption,
                    Apply, Compare, List, PreviousCar, NextCar, Leave, OpenWheels,
                    All, Front, Rear, NextAxle, PickOption, TogglePins, OpenWrap, OpenStickers, OpenRide, OpenPerformance, OpenPaint, Repair, CrashTest,
                    Inspect, NextView, Fainter, Stronger, Strength, Zones, Magnify, StockWheels };

// Индексы 1…5 совпадают с кнопками ракурсов. Базовый ключ wrap хранит
// верхнюю проекцию. При выборе «Весь кузов» все пять индексов совпадают.
using PrintSet = std::array<int,5>;
constexpr const char* WrapKeys[] = {"wrap.right","wrap.back","wrap.left","wrap.front","wrap"};
inline PrintSet Prints(const Build& Parts)
{
    PrintSet Result;
    for (int I=0; I<5; ++I) Result[I]=Parts.at(WrapKeys[I]);
    return Result;
}

inline int WrapAt(const Build& Parts, int Zone)
{
    if (Zone>0) return Parts.at(WrapKeys[Zone-1]);
    const auto Set=Prints(Parts);
    for (int I:Set) if (I!=Set[0]) return -1;
    return Set[0];
}

enum class Axle { Both, Front, Rear };

// Основной ключ хранит переднюю пару. Задняя получает собственный ключ только у колёсных узлов.
inline std::string WheelKey(const std::string& Id, bool Rear)
{
    return Rear ? Id+".rear" : Id;
}

// Лента эмблем сохраняет видимые фрагменты при быстром перелистывании и смене направления.
// Длительности и кривые взяты из Showroom.refresh.
struct Carousel
{
    struct Tile { int Index, Place; };
    std::vector<Tile> Tiles;
    double From = 0, Elapsed = 0, Duration = 0;

    double Offset() const
    {
        if (Elapsed >= Duration) return 0;
        const bool Quick = std::abs(From) > 1;
        const auto Cubic = [](double U,double A,double B) {
            const double R = 1-U;
            return U*(3*R*R*A + 3*R*U*B + U*U);
        };
        // Решаем x(u) = прошедшая доля времени и берём y(u) той же кривой.
        double Lo=0, Hi=1;
        for (int I=0; I<20; ++I)
        {
            const double U=(Lo+Hi)*.5;
            if (Cubic(U,Quick?.29:.22,Quick?.26:.24)<Elapsed/Duration) Lo=U;
            else Hi=U;
        }
        return From*(1-Cubic(Lo,Quick?.42:.60,1));
    }

    void Tick(double Dt)
    {
        if (Tiles.empty()) return;
        Elapsed += Dt;
        if (Elapsed >= Duration) Tiles.clear();
    }

    void Move(int Start, int End, int Direction)
    {
        if (Tiles.empty()) Tiles.push_back({Start,0});
        const double Shift = Offset();
        std::vector<Tile> Visible;
        int Place = 0;
        bool Found = false;
        for (const auto& T : Tiles)
        {
            if (std::abs(T.Place + Shift) >= 1) continue;
            if (T.Index == End) { Found=true; Place=T.Place; }
            else
            {
                if (!Found && (Visible.empty() || Direction*T.Place >= Direction*Place)) Place = T.Place + Direction;
                Visible.push_back(T);
            }
        }
        if (!Found && Visible.empty()) Place=Direction;
        for (auto& T : Visible) T.Place -= Place;
        Visible.push_back({End,0});
        Tiles.swap(Visible);
        From = Shift + Place;
        Elapsed = 0;
        Duration = std::clamp(.28*std::sqrt(std::abs(From)),.1,.28);
    }
};

struct Catalog
{
    Carousel Strip;
    PosadkaStance::Setup Ride;
    PosadkaPerf::Build Performance;
    PosadkaLacquer::Mix Lacquer;
    // Для каждой оси сначала центр, затем обод. Тормоза и крепёж остаются отдельными материалами.
    std::array<PosadkaLacquer::Mix,4> WheelLacquer{};
    std::string Base;
    std::vector<Slot> Slots;
    std::vector<Offset> Offsets;
    Build Preset, Installed, Draft, BeforePreset;
    int Section = 0, Index = 0;
    Axle Target = Axle::Both;
    bool PinMode = false, Magnified = false, RearKitView = false;
    int WrapView = 0;
    bool ByZone = false;
    int WrapZone() const { return ByZone ? WrapView : 0; }
    bool Available(int Number) const
    {
        return !ByZone || (Current().Options[Number].Panels & (1 << (WrapView-1)))!=0;
    }
    int GalleryIndex(const Build& Parts) const
    {
        const int I=WrapAt(Parts,WrapZone());
        return I>=0 && !Available(I) ? 0 : I;
    }
    bool Gallery() const { return Editing && Current().Id=="wrap"; }
    PosadkaOrbit::Vec WheelCenters[2]{};
    PosadkaOrbit::View BodyPaintView{};
    // У штатных кузовов парка тормоза вынесены из панели на ступицу.
    bool FactoryHubs=false,FactoryAlloy=false,CompactBody=false;
    bool StockWheelPreview=false;
    int FactorySize=0, FactoryTint=-1;
    bool Editing = false, Comparing = false, Listing = false;

    const Slot& Current() const { return Slots[Section]; }
    bool SamaraBody() const { return Installed.contains("grille"); }
    bool PairedHeadlights() const { return Installed.contains("headlights"); }
    bool SedanSpoiler() const { return SamaraBody() && Installed.contains("spoiler"); }
    bool SamaraKit() const { return Editing && SamaraBody() && Current().Id=="kit"; }
    bool HasBodyKit() const { return CompactBody || SamaraBody() || Installed.count(PosadkaNiva::Id)!=0; }
    bool QuickParts() const
    {
        return Editing && !Listing && !Comparing && !Magnified && HasBodyKit() &&
            !Current().Wheel() && Current().Options.size()>=2 && Current().Options.size()<=6;
    }
    // Собственная эмаль заменяет образец цвета только на окрашенной оси.
    bool IsFittedAxle(int I,bool Rear) const
    {
        const auto& S=Current();
        if (!S.Wheel() || I<0 || I>=int(S.Options.size())) return false;
        if ((S.Id=="rimFace" || S.Id=="rimLip") &&
            WheelLacquer[2*int(Rear)+int(S.Id=="rimLip")].Tint>=0) return false;
        const auto It=Installed.find(WheelKey(S.Id,Rear));
        return It!=Installed.end() && It->second==I;
    }
    // Индивидуальная комбинация не отмечается как установленный комплект.
    bool IsFitted(int I) const
    {
        const auto& S=Current();
        if (I<0 || I>=int(S.Options.size())) return false;
        if (S.Wheel())
            return (Target==Axle::Rear || IsFittedAxle(I,false)) && (Target==Axle::Front || IsFittedAxle(I,true));
        if (S.Id=="kit") return !S.Options[I].Kit.empty() && Matches(Installed,S.Options[I].Kit);
        const auto It=Installed.find(S.Id);
        return It!=Installed.end() && It->second==I;
    }
    int BodyKitSection() const { return SectionOf(CompactBody || SamaraBody() ? "kit" : PosadkaNiva::Id); }
    const Choice& Selected() const { return Current().Options[Index]; }
    const Build& Visible() const { return Comparing || !Editing ? Installed : Draft; }
    // Каталог меняет только выбранную половину покрытия. Диски и ливрея
    // не затрагивают ни свой колер, ни параметры прозрачного лака.
    PosadkaLacquer::Mix DraftMix() const
    {
        auto Next=Lacquer;
        if (!Editing || Index<0) return Next;
        if (Current().Id=="color") Next.Tint=-1;
        if (Current().Id=="finish") Next.Surface={-1,-1,-1};
        return Next;
    }
    PosadkaLacquer::Mix VisibleMix() const { return Comparing ? Lacquer : DraftMix(); }
    std::array<PosadkaLacquer::Mix,4> DraftWheels() const
    {
        auto Next=WheelLacquer;
        if (!Editing || Index<0) return Next;
        if (StockWheelPreview)
        {
            if (Target!=Axle::Rear) Next[0]=Next[1]={};
            if (Target!=Axle::Front) Next[2]=Next[3]={};
            return Next;
        }
        const auto& Id=Current().Id;
        if (Id=="kit" && Index==0 && Selected().Kit.empty()) return {};
        if (Id=="rimFace" || Id=="rimLip")
        {
            const int Offset=Id=="rimLip";
            if (Target!=Axle::Rear) Next[Offset].Tint=-1;
            if (Target!=Axle::Front) Next[Offset+2].Tint=-1;
        }
        return Next;
    }
    auto VisibleWheels() const { return Comparing ? WheelLacquer : DraftWheels(); }
    bool Pending() const { return Editing && (Draft!=Installed || DraftMix()!=Lacquer || DraftWheels()!=WheelLacquer); }

    const Slot* Find(const std::string& Id) const
    {
        for (const auto& Item : Slots) if (Item.Id == Id) return &Item;
        return nullptr;
    }

    int SectionOf(const std::string& Id) const
    {
        const Slot* SlotPtr = Find(Id);
        return SlotPtr ? int(SlotPtr-Slots.data()) : -1;
    }

    bool Valid(const Build& Parts) const
    {
        for (const auto& [Id, Value] : Parts)
        {
            const Slot* Item = Find(Id);
            if (!Item || Value < 0 || Value >= int(Item->Options.size()) || Id == "kit") return false;
        }
        return true;
    }

    bool Init()
    {
        // Четыре пункта меню диска идут подряд и для стрелок, и для мыши.
        const int Rim = SectionOf("rims"), First = SectionOf("rimFace");
        if (Rim >= 0 && First > Rim+1)
            std::rotate(Slots.begin()+Rim+1,Slots.begin()+First,Slots.end());
        // Режим осмотра использует моторный отсек из варианта «Без капота».
        const auto* Covers = Find("hood");
        if (!Covers || Covers->Options.size()<=6 || Covers->Options[6].Mesh.empty()) return false;
        const auto* Size = Find("rimSize");
        const auto* Wrap = Find("wrap");
        if (!Wrap || Wrap->Options.size()<2 || Wrap->Options.front().Panels!=31) return false;
        for (const auto& C : Wrap->Options)
            if (C.Atlas.empty() || C.Thumb.empty() || C.Panels<=0 || C.Panels>31) return false;
        for (const char* Key:WrapKeys) Installed[Key]=0;
        Installed["wrapOpacity"] = 100;
        if (Base.empty() || !Find("kit") || !Find("color") || !Find("finish") ||
            !Size || !Find("rims") || !Find("rimFace") || !Find("rimLip")) return false;
        for (const auto& Item : Slots)
        {
            if (Item.Options.empty() || Find(Item.Id) != &Item) return false;
            if (Item.Id != "kit") Installed[Item.Id] = 0;
            const bool Mesh = Item.Id=="rims" || Item.Id=="tyre" || Item.Id=="disc" || Item.Id=="caliper";
            const bool WheelSlot = Mesh || Item.Id=="rimFace" || Item.Id=="rimLip" || Item.Id=="rimSize";
            if (Item.Axles.size() != (WheelSlot ? 2u : 0u)) return false;
            if (Item.Wheel()) Installed[WheelKey(Item.Id,true)] = 0;
            for (const auto& C : Item.Options)
            {
                if ((!C.Finish.empty() && C.Finish.size()!=5) || !Valid(C.Kit)) return false;
                if (C.BySize.size() != (Mesh ? Size->Options.size() : 0u)) return false;
                for (const auto& Line : C.BySize)
                {
                    if (Line.size()!=4) return false;
                    for (const auto& Name : Line) if (Name.empty()) return false;
                }
                for (const auto& Rule : C.Fits) if (!Valid(Rule.When)) return false;
            }
        }
        for (const auto& O : Offsets)
            if (!Valid(O.When) || (O.Axle<0 && (O.When.size()!=1 || !O.When.count("rims")))) return false;
        Draft = Installed;
        return Valid(Preset);
    }

    const Choice& WheelPart(const Slot& S, int Corner) const
    {
        return S.Options[Visible().at(WheelKey(S.Id,Corner>=2))];
    }

    bool StampedRim(bool Rear) const
    {
        const int Rim=Visible().at(WheelKey("rims",Rear));
        return Rim==1 || (Rim==0 && !FactoryAlloy);
    }

    bool StockBrake(bool Rear) const
    {
        if (!FactoryHubs) return false;
        for (auto Id:{"disc","caliper","rims","rimSize"})
            if (Visible().at(WheelKey(Id,Rear))) return false;
        return true;
    }

    int Diameter(bool Rear) const
    {
        const int Size=Visible().at(WheelKey("rimSize",Rear));
        return !Size && FactorySize && !Visible().at(WheelKey("rims",Rear)) ? FactorySize : Size;
    }

    const std::string& WheelMesh(const Slot& S, int Corner) const
    {
        const int Size = Diameter(Corner>=2);
        return WheelPart(S,Corner).BySize[Size][Corner];
    }

    // Боковой вылет в сантиметрах UE. У левого колеса Y отрицателен.
    double Lateral(int Corner, bool Hub) const
    {
        double Total = 0;
        for (const auto& O : Offsets)
        {
            if (O.Axle >= 0)
            {
                if (O.Axle == Corner/2 && Matches(Visible(),O.When)) Total += O.Metres;
            }
            else if (Hub)
            {
                const auto& Model = Visible().at(WheelKey("rims",Corner>=2));
                if (O.When.at("rims")==Model) Total += O.Metres;
            }
        }
        return Total * (Corner%2 ? 100 : -100);
    }

    PosadkaOrbit::View NormalView() const
    {
        if (Gallery()) return PosadkaOrbit::WrapView(WrapView, Current().Options[std::max(0,Index)].Pose);
        if (!Current().Wheel())
        {
            auto Plan=Current().Options[std::max(Index,0)].Pose;
            if (RearKitView && SamaraKit())
            {
                Plan.Yaw=-PosadkaOrbit::Pi-Plan.Yaw;
                Plan.T.Z=-Plan.T.Z;
            }
            return Plan;
        }
        const int Which = Target == Axle::Rear ? 1 : 0;
        auto Plan = Current().Axles[Which];
        Plan.T.X += (Lateral(1+Which*2,false)+Ride.Track(Which!=0))/100;
        return Plan;
    }

    // Из общего плана сначала приближаемся к центру колеса. У обода
    // угол острее, чтобы на полке менялся блик светильников.
    PosadkaOrbit::View PaintView(int Zone) const
    {
        if (Zone<1 || Zone>4)
        {
            const auto* Color=Find("color");
            return Color && !Color->Options.empty() ? Color->Options.front().Pose : BodyPaintView;
        }
        const bool Rear=Zone>=3, Lip=Zone%2==0;
        auto Plan=Find(Lip ? "rimLip" : "rimFace")->Axles[Rear ? 1 : 0];
        Plan.T.X+=(Lateral(Rear ? 3 : 1,false)+Ride.Track(Rear))/100;
        Plan.Dist=Lip ? 1.48 : 1.64;
        Plan.Yaw+=(Rear ? 1. : -1.)*(Lip ? -.035 : .205);
        Plan.Pitch=Lip ? .065 : .138;
        Plan.Duration=.74;
        return Plan;
    }

    PosadkaOrbit::View Detail() const
    {
        if (!Editing || Gallery() || Listing) return {};
        if (Current().CloseUp.Dist>0.) return Current().CloseUp;
        if (Current().Id==PosadkaNiva::Id) return {-.85,.30,2.57,{.24,1.58,-.06},.78,.72};
        if (SamaraBody() && !Current().Wheel())
        {
            const auto& Id=Current().Id;
            if (Id=="spoiler")
            {
                const auto TargetPoint=NormalView().T;
                return {-2.37,.25,1.52,{.37,TargetPoint.Y+.021,TargetPoint.Z-.46},.74,.7};
            }
            if (Id=="headlights") return {-.46,.115,1.16,{.558,.65,1.995},.72,.57};
            if (Id=="grille") return {-.29,.086,1.24,{.12,.69,1.88},.7,.55};
            if (Id=="fbumper") return {-.68,.125,1.64,{.43,.36,1.89},.76,.91};
            if (Id=="rbumper") return {-2.63,.12,1.69,{.39,.35,NormalView().T.Z-.86},.76,.93};
            return {};
        }
        if (CompactBody && !Current().Wheel())
        {
            const auto& Id=Current().Id;
            if (Id=="fbumper") return {-.74,.16,1.18,{.44,.225,1.66},.74,.96};
            if (Id=="rbumper") return {-2.48,.138,1.23,{.39,.24,-1.64},.74,.97};
            if (Id=="spoiler") return {-2.27,.36,1.35,{.34,1.43,-1.36},.77,.85};
            if (Id=="lashes") return {-.45,.29,.96,{.523,.755,1.485},.74,.57};
            if (Id=="headlight") return {-.66,.26,.92,{.524,.71,1.495},.77,.58};
            if (Id=="vinyl") return {-1.47,.087,2.82,{.67,.64,-.36},.82,.36};
            if (Id=="roofRails") return {-2.05,.34,1.49,{.45,1.45,-.91},.78,.72};
            return {};
        }
        return PosadkaInspection::Close(Current().Id,NormalView(),Current().Wheel());
    }

    PosadkaOrbit::View View() const
    {
        return Magnified ? Detail() : NormalView();
    }

    // В обзор попадают только привязки установленных деталей, не незаконченной примерки.
    std::vector<PosadkaPins::Anchor> Points() const
    {
        std::vector<PosadkaPins::Anchor> Anchors;
        for (int I=0; I<int(Slots.size()); ++I)
        {
            const auto& S=Slots[I];
            if (S.Id=="rims")
            {
                for (int K=0; K<2; ++K)
                {
                    auto Center=WheelCenters[K];
                    Center.Y+=Lateral(2*K+1,false)+6.8;
                    Anchors.push_back({I,K,Center});
                }
                continue;
            }
            if (S.Wheel()) continue;
            const int Option=S.Id=="kit" ? 0 : Installed.at(S.Id);
            auto P=S.Options[Option].Pin;
            if (P.Z<=0) continue;
            const bool Fixed = S.Id=="exhaust" && (Option==1 || Option==3 || Option==6);
            Anchors.push_back({I,-1,P,Fixed});
        }
        return Anchors;
    }

    static bool Cosmetic(const std::string& Id)
    {
        return Id=="color" || Id=="finish" || Id=="wrap" || Id=="wrapOpacity" || Id.rfind("wrap.",0)==0;
    }

    // Блок-фары сохраняют собственный выбор, в том числе
    // при возврате из пресета к предыдущему комплекту кузова.
    bool PresetPart(const std::string& Id) const
    {
        return Id!="headlights" && !(Id=="spoiler" && SedanSpoiler()) && !Cosmetic(Id);
    }

    void Factory(Build& Parts) const
    {
        for (auto& [Id, Value] : Parts) if (PresetPart(Id)) Value = 0;
    }

    void SetKit(Build& Parts, const Choice& Kit) const
    {
        if (Kit.Kit.empty()) Factory(Parts);
        else for (const auto& [Id, Value] : Kit.Kit) Parts[Id] = Value;
    }

    void TogglePreset()
    {
        Close();
        const bool WasPreset = Matches(Installed, Preset);
        if (WasPreset)
        {
            Factory(Installed);
            for (const auto& [Id, Value] : BeforePreset)
                if (PresetPart(Id)) Installed[Id] = Value;
            BeforePreset.clear();
        }
        else
        {
            BeforePreset = Installed;
            Factory(Installed);
            for (const auto& [Id, Value] : Preset) Installed[Id] = Value;
        }
        Draft = Installed;
    }

    // Смена категории закрывает только незавершённую примерку. Изменения Enter остаются.
    void Focus(int Number)
    {
        StockWheelPreview=false;
        Strip = {};
        RearKitView = Magnified = false;
        WrapView = 0;
        ByZone = false;
        Section = (Number + int(Slots.size())) % int(Slots.size());
        Editing = true;
        Comparing = false;
        Draft = Installed;
        if (Gallery()) { Index=WrapAt(Draft,0); return; }
        if ((Current().Id=="color" && Lacquer.Tint>=0) ||
            (Current().Id=="finish" && Lacquer.Surface[0]>=0)) { Index=-1; return; }
        if (Current().Wheel())
        {
            Index=Installed.at(WheelKey(Current().Id,Target==Axle::Rear));
            if (!IsFitted(Index)) Index=-1;
            return;
        }
        if (Current().Id != "kit") { Index = Installed.at(Current().Id); return; }
        Index = 0;
        const auto& Standard=Current().Options[0].Kit;
        if (!Standard.empty() && Matches(Installed,Standard)) return;
        Build Stock = Installed;
        Factory(Stock);
        if (Stock==Installed && std::all_of(WheelLacquer.begin(),WheelLacquer.end(),
            [](const auto& Channel){return Channel.Empty();})) return;
        for (int I = 1; I < int(Current().Options.size()); ++I)
            if (Matches(Installed, Current().Options[I].Kit)) { Index = I; return; }
        // Для индивидуальной сборки в карточке показываем её имя, не подменяем кузов заводским.
        Index = -1;
    }

    void Pick(int Number)
    {
        StockWheelPreview=false;
        const int Count = int(Current().Options.size());
        Index = (Number + Count) % Count;
        if (Gallery())
        {
            if (ByZone) Draft.at(WrapKeys[WrapView-1])=Index;
            else for (const char* Key:WrapKeys) Draft.at(Key)=Index;
            if (!WrapAt(Draft,0)) Draft.at("wrapOpacity")=100;
            return;
        }
        Draft = Installed;
        if (Current().Id == "kit") SetKit(Draft, Selected());
        else if (Current().Wheel())
        {
            if (Target!=Axle::Rear) Draft[Current().Id] = Index;
            if (Target!=Axle::Front) Draft[WheelKey(Current().Id,true)] = Index;
        }
        else Draft[Current().Id] = Index;
    }

    void Close()
    {
        StockWheelPreview=false;
        Strip = {};
        Editing = Comparing = Listing = RearKitView = Magnified = false;
        Draft = Installed;
    }

    void Do(Action A, int Row = -1)
    {
        if (A==Action::TogglePins && !Editing) { PinMode=!PinMode; return; }
        if (A == Action::Close) { Close(); return; }
        if (A == Action::Open)
        {
            if (Row >= int(Slots.size())) return;
            if (!Editing || (Row >= 0 && Row != Section)) Focus(Row < 0 ? Section : Row);
            Listing = false;
            return;
        }
        if (A == Action::OpenWheels || A == Action::OpenWrap)
        {
            Listing = false;
            Focus(SectionOf(A == Action::OpenWrap ? "wrap" : "rims"));
            return;
        }
        if (!Editing) return;
        if (A==Action::NextView && SamaraKit())
        {
            if (!Comparing && !Listing) RearKitView=!RearKitView;
            return;
        }
        if (A==Action::Magnify)
        {
            if (!Comparing && Detail().Dist>0) Magnified=!Magnified;
            return;
        }
        if (A==Action::Apply || A==Action::List) Magnified=false;
        if (Gallery() && !Listing && !Comparing)
        {
            if (A==Action::NextView || A==Action::Inspect || A==Action::Zones)
            {
                if (A==Action::Zones)
                {
                    ByZone=!ByZone;
                    WrapView=ByZone ? std::max(WrapView,1) : 0;
                }
                else if (A==Action::NextView)
                    WrapView=ByZone ? (WrapView%5)+1 : (WrapView+1)%PosadkaOrbit::WrapViews;
                else if (Row>=0 && Row<PosadkaOrbit::WrapViews)
                {
                    WrapView=Row;
                    if (!Row) ByZone=false;
                }
                Index=GalleryIndex(Draft);
                return;
            }
            if (WrapAt(Draft,0) && (A==Action::Fainter || A==Action::Stronger || A==Action::Strength))
            {
                auto& Value=Draft.at("wrapOpacity");
                Value=std::clamp(A==Action::Strength ? Row : Value+(A==Action::Fainter ? -5 : 5),5,100);
                return;
            }
        }
        if (Current().Wheel() && (A==Action::All || A==Action::Front || A==Action::Rear || A==Action::NextAxle))
        {
            const auto Next = A==Action::NextAxle ? Axle((int(Target)+1)%3) :
                (A==Action::All ? Axle::Both : (A==Action::Front ? Axle::Front : Axle::Rear));
            if (Target!=Next) { Target=Next; Focus(Section); }
            return;
        }
        if (A == Action::PickOption)
        {
            if (Row >= 0 && Row < int(Current().Options.size()) && (!Gallery() || Available(Row)))
            {
                Strip = {};
                Pick(Row);
            }
            return;
        }
        if (A == Action::List) { Listing = !Listing; return; }
        if (A == Action::PrevSlot || A == Action::NextSlot)
            Focus(Section + (A == Action::PrevSlot ? -1 : 1));
        else if (A == Action::PrevOption || A == Action::NextOption)
        {
            Listing = false;
            const int Start = Index;
            if (Gallery() && ByZone)
            {
                const int N=int(Current().Options.size()), Step=A==Action::NextOption ? 1 : -1;
                int Next=Index;
                do Next=(Next+Step+N)%N; while (!Available(Next));
                if (Next!=Index) Pick(Next);
            }
            else if (Index<0 && (Gallery() || Current().Id=="color" || Current().Id=="finish"))
                Pick(A==Action::NextOption ? 0 : -1);
            else if (Index<0 && Current().Wheel())
            {
                const bool Rear=Target==Axle::Rear || (Target==Axle::Both && A==Action::PrevOption);
                Pick(Installed.at(WheelKey(Current().Id,Rear)));
            }
            else Pick(Index < 0 ? (A == Action::NextOption ? 1 : 0) : Index + (A == Action::PrevOption ? -1 : 1));
            if (!Gallery()) Strip.Move(Start,Index,A == Action::NextOption ? 1 : -1);
        }
        else if (A == Action::Apply && !Comparing)
        {
            if (Listing) Listing = false;
            else
            {
                if (Pending() && PresetPart(Current().Id)) BeforePreset.clear();
                Lacquer=DraftMix();
                WheelLacquer=DraftWheels();
                StockWheelPreview=false;
                Installed = Draft;
            }
        }
    }
};
}
