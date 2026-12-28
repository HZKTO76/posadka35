// g++ -std=c++20 -O2 unreal/Tests/FleetWheels.cpp -o /tmp/fleet-wheels
// node tools/test/unreal-style.mjs /tmp/fleet-wheels
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaWheelPath.h"
#include "../Source/Posadka35/PosadkaPaintStudio.h"
#include "../Source/Posadka35/PosadkaFleetPaint.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>
#include <limits>

namespace
{
using namespace PosadkaStyle;
using PosadkaOrbit::Vec;

// Правые центры из world.json, в метрах орбиты.
constexpr Vec Front[]={{},{.691510737,.280800008,1.27},{.701519765,.280800008,1.29},
    {.707212260,.280800008,1.295},{.717848379,.280800008,1.305},{.727474455,.280800008,1.30},
    {.727769193,.280800008,1.305}};
constexpr Vec Rear[]={{},{.692722920,.280800008,-1.15},{.704660990,.280800008,-1.17},
    {.710060015,.280800008,-1.175},{.720410243,.280800008,-1.185},{.730199906,.280800008,-1.18},
    {.730361555,.280800008,-1.185}};
constexpr const char* IDs[]={"rims","rimFace","rimLip","rimSize","tyre","disc","caliper"};

void CheckPins(const Catalog& Source,int Model)
{
    using namespace PosadkaRail;
    FleetWheels F;
    assert(F.Init(Source,Model,Front[Model],Rear[Model]));
    auto& C=F.Menu;
    const auto Saved=F.Encode();
    Card Panel{1280,720,250,578};
    Panel.VehicleIndex=Model;
    assert(Panel.Pick(C).Command==Action::None);
    Panel.CanPaintBody=true;
    assert(Panel.Pick(C).Command==Action::TogglePins);
    Panel.Y=626;
    assert(Panel.Pick(C).Command==Action::OpenStickers);
    Panel.X=105;
    assert(Panel.Pick(C).Command==Action::OpenWheels);
    C.Do(Action::TogglePins);
    Cursor Body;
    assert(C.PinMode && Body.Focus(C,FrontRim,false));
    PosadkaOrbit::Camera Rig;
    for (int K=0; K<4; ++K)
    {
        const bool Flip=K>=2;
        const int A=K==1 || K==2;
        assert(Body.Flip==Flip && Body.Axle==A && Body.Index==(A ? RearRim : FrontRim));
        auto Vertical=Body;
        assert(Vertical.Step(C,A ? 2 : 3) && Vertical.Axle==1-A && Vertical.Flip==Flip);
        Vertical.Release();
        assert(Vertical.Step(C,A ? 3 : 2,Flip) && Vertical.Axle==A && Vertical.Flip==Flip);
        const auto Center=A ? Rear[Model] : Front[Model];
        const Vec Hub=Vec{Center.Z,Center.X,Center.Y}*100.;
        Rig.Look(Body.ViewFor(C));
        const auto Start=Rig.Tick(2.,16./9.,true);
        const auto Marks=PosadkaPins::Project(C.Points(),Start,1280,720,Body.Section,A);
        Body.Animate(Marks,.4,Rig);
        assert(Body.ShowLabel && Body.Selected==0 && (Start.Eye.Y<0)==Flip);
        const auto Expected=PosadkaPins::Project({{Body.Section,A,Hub+Vec{0,6.8,0}}},Start,1280,720,Body.Section,A);
        assert(Expected.size()==1 && std::hypot(Body.X-Expected[0].X,Body.Y-Expected[0].Y)<1e-6);
        Cursor Click;
        assert(Click.At(C,Marks.front(),Flip) && Click.Index==Body.Index && Click.Axle==A);
        C.Target=A ? Axle::Rear : Axle::Front;
        WheelPath Wheel;
        assert(Wheel.Enter(C,Click));
        for (bool Finish:{false,true})
        {
            assert(Wheel.Inner()==Finish && Wheel.Pointer.Flip==Flip);
            const auto V=Wheel.Plan(C);
            assert(std::abs(V.T.Z-Center.Z)<1e-7 && std::abs(V.T.X-Center.X-.085)<1e-7);
            Rig.Look(V);
            std::vector<PosadkaPins::Mark> Pins;
            for (int Frame=0; Frame<60; ++Frame)
            {
                const auto Shot=Rig.Tick(1./60,16./9.,true);
                Wheel.Project(C,Shot,Rig,1280,720,1./60,Hub,Pins);
                assert(Wheel.Pointer.Selected>=0 && (Shot.Eye.Y<0)==Flip);
            }
            assert(Pins.size()==4 && !Rig.Flying() && Wheel.Pointer.ShowLabel);
            for (int I=0; I<4; ++I)
            {
                assert(PosadkaPins::Pick(Pins,Pins[I].X,Pins[I].Y)==I);
                if (!Finish && !I) continue;
                auto Choice=Wheel;
                Choice.Over(C,Pins[I]);
                if (Finish && (I==1 || I==2))
                {
                    assert(Choice.Item==I && Choice.Confirm(C)==WheelPath::Command::Paint);
                    assert(Choice.Zone()==2*A+I && !C.Editing);
                    PosadkaLacquer::Studio Paint;
                    Paint.OpenFleet(C,{},PosadkaLacquer::FleetPaint::Factory(Model));
                    Paint.Select(Choice.Zone());
                    assert(Paint.Active && Paint.Zone==Choice.Zone() && !Paint.Pending());
                    const auto Lens=Choice.PaintPlan(C,Paint.Zone);
                    assert((Lens.T-V.T).Length()<1.e-8 && Lens.Dist==V.Dist && Lens.Yaw==V.Yaw);
                    const auto Across=Choice.PaintPlan(C,A ? I : I+2);
                    assert((Across.Yaw>0)==Flip && std::abs(Across.T.Z-(A ? Front[Model] : Rear[Model]).Z)<1.e-7);
                    Paint.Page().Sample(15);
                    auto Preview=Paint.VisibleWheels();
                    assert(!F.Original(A,&Preview) && F.Original(1-A,&Preview) && F.Original(A));
                    assert(!F.Mesh(*C.Find("rims"),2*A,&Preview).empty());
                    Paint.Compare(true);
                    Preview=Paint.VisibleWheels();
                    assert(F.Original(A,&Preview) && F.Mesh(*C.Find("rims"),2*A,&Preview).empty());
                    Paint.Close();
                    assert(F.Original(A) && F.Encode()==Saved);
                    continue;
                }
                assert(Choice.Item==I && Choice.Confirm(C)==WheelPath::Command::Catalog);
                C.Do(Action::Open,Choice.Pointer.Section);
                assert(C.Editing && C.Current().Id==WheelPath::Keys[Finish][I]);
                C.Do(Action::NextOption);
                assert(C.Pending() && !F.Original(A) && F.Original(1-A));
                C.Do(Action::Close);
                assert(C.PinMode && !C.Editing && F.Original(A) && F.Original(1-A));
            }
            if (!Finish) assert(Wheel.Confirm(C)==WheelPath::Command::Move);
        }
        Wheel.Back(C);
        assert(Wheel.Active() && !Wheel.Inner() && Wheel.Pointer.Axle==A);
        Rig.Look(Wheel.Plan(C));
        Rig.Tick(.2,16./9.,true);
        Wheel.Back(C);
        Rig.Look(Body.ViewFor(C));
        const auto End=Rig.Tick(2.,16./9.,true);
        assert(!Wheel.Active() && (End.Eye-Start.Eye).Length()<1e-6 && (End.Target-Start.Target).Length()<1e-6);
        assert(Body.Step(C,0));
        auto Reverse=Body;
        assert(Reverse.Step(C,1) && Reverse.Axle==A && Reverse.Flip==Flip);
    }
    C.Do(Action::TogglePins);
    assert(!C.PinMode && Body.Index==FrontRim && !Body.Flip && F.Encode()==Saved);
}

void CheckOptions(const Catalog& Source,int Model)
{
    FleetWheels F;
    assert(F.Init(Source,Model,Front[Model],Rear[Model]));
    auto& C=F.Menu;
    assert(C.Slots.size()==7 && C.Installed.size()==14 && C.Preset.empty());
    assert(!C.Find("kit") && !C.Find("wrap") && C.Points().size()==2);
    assert(F.Original(0) && F.Original(1) && !F.Original(-1) && !F.Original(2));
    C.Do(Action::OpenWheels);
    assert(C.Current().Id=="rims" && C.Selected().Name=="Заводские");
    assert(C.WheelLacquer[0].Empty() && C.Ride.Track(false)==0);
    for (int A=0; A<2; ++A)
    {
        C.Do(A ? Action::Rear : Action::Front);
        const auto Center=A ? Rear[Model] : Front[Model];
        assert((C.WheelCenters[A]-Vec{Center.Z,Center.X,Center.Y}*100).Length()<1e-8);
        int Choices=0;
        for (int J=0; J<7; ++J)
        {
            const auto& S=C.Current();
            assert(S.Id==IDs[J] && S.Wheel());
            const auto& Original=*Source.Find(S.Id);
            const auto V=C.NormalView();
            assert(std::abs(V.T.X-Center.X-.085)<1e-7 && std::abs(V.T.Z-Center.Z)<1e-7);
            assert(std::abs(V.T.Y-(S.Id=="tyre" ? .310 : .312))<1e-7);
            C.Do(Action::Magnify);
            assert(C.Magnified && (C.View().T-V.T).Length()<1e-7 && C.View().Dist<V.Dist);
            C.Do(Action::Magnify);
            assert(S.Options.size()==Original.Options.size());
            for (int I=0; I<int(S.Options.size()); ++I)
            {
                ++Choices;
                C.Do(Action::PickOption,I);
                assert(C.Pending()==(I!=0) && F.Original(A)==(I==0) && F.Original(!A));
                assert(C.Selected().Color==Original.Options[I].Color);
                assert(C.Visible().at(WheelKey(S.Id,A))==I && C.Visible().at(WheelKey(S.Id,!A))==0);
                if (S.Id=="rims")
                {
                    const double Hub=I==1 ? -1.6 : I==10 ? -3.1 : 0;
                    assert(std::abs(C.Lateral(2*A+1,true)-Hub)<1e-8 && !C.Lateral(2*A+1,false));
                    assert(!C.Lateral(2*(!A),true));
                }
                C.Comparing=true;
                assert(F.Original(A) && F.Original(!A));
                C.Comparing=false;
            }
            C.Do(Action::NextSlot);
            assert(F.Original(A) && F.Original(!A));
        }
        assert(Choices==76 && C.Current().Id=="rims");

        // Даже при нулевом индексе диска любая доработка переводит ось
        // на разборные компоненты нужного размера, включая неподвижные тормоза.
        for (int Size=0; Size<4; ++Size)
        {
            C.Focus(C.SectionOf("rimSize"));
            C.Pick(Size);
            C.Do(Action::Apply);
            for (const char* Id:{"rims","tyre","disc","caliper"})
            {
                C.Focus(C.SectionOf(Id));
                const auto& S=C.Current();
                for (int I=0; I<int(S.Options.size()); ++I)
                {
                    C.Pick(I);
                    for (int Corner=0; Corner<4; ++Corner)
                    {
                        const bool Same=Corner/2==A;
                        const int RimIndex=Same && S.Id=="rims" ? I : 0;
                        assert(C.StampedRim(Corner>=2)==(RimIndex==1 || (RimIndex==0 && Model==1)));
                        const auto& Ref=Source.Find(Id)->Options[Same ? I : 0];
                        const int D=C.Diameter(Corner>=2);
                        assert(D==(Same && Size ? Size : Model==1 && !(Same && I && S.Id=="rims") ? 2 : 0));
                        const auto OriginalRim=PosadkaFactory::Part(Model==1,Corner,D);
                        const bool Rim=S.Id=="rims" && (!Same || !I);
                        assert(C.WheelMesh(S,Corner)==(Rim ? OriginalRim : Ref.BySize[D][Corner]));
                        assert(C.WheelPart(S,Corner).FixedToHub==Ref.FixedToHub);
                    }
                }
            }
        }
        C.Factory(C.Installed);
        C.Focus(0);
    }
}

void IndependentParts(const Catalog& Source,int Model)
{
    FleetWheels F;
    assert(F.Init(Source,Model,Front[Model],Rear[Model]));
    auto& C=F.Menu;
    for (const int K:{0,1,2,3})
    {
        const auto Asset=[&](const char* Id){return F.Mesh(*C.Find(Id),K);};
        const auto Hub=PosadkaFactory::Brake(PosadkaFleet::Cabin(Model).Id,K);
        const auto Spokes=PosadkaFactory::Part(Model==1,K,Model==1 ? 2:0);
        assert(Asset("disc")==Hub && Asset("caliper").empty() && Asset("tyre").empty() && Asset("rims").empty());
        C.Target=K>=2 ? Axle::Rear : Axle::Front;
        for (auto Id:{"rimFace","rimLip","tyre","disc","caliper"})
        {
            C.Focus(C.SectionOf(Id));
            C.Pick(1);
            assert(Asset("rims")==Spokes);
            const bool Brake=C.Current().Id=="disc" || C.Current().Id=="caliper";
            assert((Asset("disc")==Hub)==!Brake && Asset("caliper").empty()==!Brake);
            assert((Asset("tyre")==PosadkaFactory::Part(Model==1,K))==(C.Current().Id!="tyre"));
            C.Comparing=true;
            assert(Asset("disc")==Hub && Asset("tyre").empty() && Asset("rims").empty());
            C.Close();
        }
    }
    assert(F.Init(Source,Model,Front[Model],Rear[Model],true));
    assert(!F.Menu.FactoryHubs && F.Mesh(*F.Menu.Find("disc"),0).empty());
}

template<int Id>
void DaewooHatch(const Catalog& Source)
{
    constexpr bool Tico=Id==PosadkaLineup::Tico;
    static_assert(Tico || Id==PosadkaLineup::Lanos);
    static_assert(FleetWheels::BodyIndex(Id)==Id && PosadkaLineup::PressedDisc(Id) &&
                  PosadkaLineup::CustomHubs(Id) && !PosadkaLineup::SamaraRim(Id));
    const auto Hub=[](int K)
    {
        const auto P=PosadkaLineup::Hub(K,Id);
        return Vec{P.Y,P.Z,P.X}*.01;
    };
    FleetWheels F;
    auto& C=F.Menu;
    for (bool Original:{true,false})
    {
        // У производного кузова собственные панели и ступицы.
        assert(F.Init(Source,Tico ? 2 : 3,Hub(1),Hub(3),false,false,false,Id,Original));
        assert(C.FactoryHubs && C.FactorySize==2 && !C.FactoryAlloy && C.FactoryTint<0);
        assert(C.HasBodyKit() && C.PairedHeadlights() && !C.SedanSpoiler());
        assert(C.Find("rimSize")->Options[0].Name==(Tico ? "Штатный R12" : "Штатный R13"));
        const auto& Stock=C.Find("rims")->Options[0];
        const auto SizeName=Tico ? "135/80 R12" : "175/70 R13";
        assert(Stock.Description.find(Tico ? "4×114,3" : "4×100")!=std::string::npos &&
               Stock.Description.find(SizeName)!=std::string::npos);
        assert(C.Find("rimSize")->Options[0].Description.find(SizeName)!=std::string::npos);
        assert((C.WheelCenters[0]-(Tico ? Vec{101.5,61.,26.04} : Vec{119.,70.25,28.08})).Length()<1.e-6);
        assert((C.WheelCenters[1]-(Tico ? Vec{-132.,60.,26.04} : Vec{-133.,71.25,28.08})).Length()<1.e-6);
        const auto Check=[&](int Changed=-1)
        {
            for (int K=0;K<4;++K)
            {
                for (int Size=0;Size<4;++Size)
                    assert(Stock.BySize[Size][K]==PosadkaFactory::Daewoo(Tico,K,Size));
                if (K/2==Changed)
                {
                    assert(F.Mesh(*C.Find("rims"),K)==C.Find("rims")->Options[4].BySize[0][K]);
                    continue;
                }
                assert(F.Original(K/2) && C.Lateral(K,false)==0. && C.Lateral(K,true)==0.);
                const std::string Prefix=Tico ? "stock_tico_" : "stock_lanos_";
                assert(F.Mesh(*C.Find("rims"),K)==Prefix+(K%2 ? "rim2_r" : "rim2_l"));
                assert(PosadkaFactory::PressedTyre(Id,K)==Prefix+(K%2 ? "tyre_r" : "tyre_l"));
                assert(F.Mesh(*C.Find("disc"),K)==PosadkaFactory::Brake(Tico ? "klin" : "torp",K));
                assert(F.Mesh(*C.Find("caliper"),K).empty() && F.Mesh(*C.Find("tyre"),K).empty());
            }
        };
        Check();
        for (int A:{0,1})
        {
            C.Target=A ? Axle::Rear : Axle::Front;
            C.Focus(C.SectionOf("rims"));
            C.Pick(4);
            Check(A);
            C.Comparing=true;
            Check();
            C.Comparing=false;
            C.Do(Action::Apply);
            for (const auto Key:{"kit","headlights"})
            {
                C.Focus(C.SectionOf(Key));
                C.Pick(2-A);
                Check(A);
                C.Do(Action::Apply);
            }
            C.Focus(C.SectionOf("rims"));
            F.PreviewStock();
            Check();
            C.Do(Action::Apply);
            C.Close();
            F.Commit();
            Check();
            assert(C.Installed.at("headlights")==2-A && C.Installed.at("grille")==2-A);
        }
    }
}

void ClassicSedans(const Catalog& Source)
{
    FleetWheels F;
    assert(!F.Init(Source,2,Front[2],Rear[2],false,false,false,10));
    assert(!F.Init(Source,1,Front[1],Rear[1],false,false,true,11));
    assert(!F.Init(Source,1,Front[1],Rear[1],true,false,false,11));
    auto& C=F.Menu;
    const auto Stock=F.Encode();
    static_assert(FleetWheels::BodyIndex(1)==1 && !FleetWheels::BodyIndex(1,true));
    static_assert(!PosadkaLineup::SamaraKit(1,false) && PosadkaLineup::SamaraKit(1,true));
    const auto Style=[](int Id){return Id==21 ? 1 : Id==1 ? 2 : Id-9;};
    for (int Id:{1,10,11,21})
    {
        assert(PosadkaLineup::ClassicStyle(Id) && PosadkaLineup::SamaraKit(Id));
        assert(!PosadkaLineup::SplitRims(Id) && !PosadkaLineup::SamaraRim(Id) && !PosadkaLineup::CustomHubs(Id));
        assert(PosadkaLineup::WheelWidthScale(Id)==1. && !PosadkaLineup::Cars[Id].Spec.FrontDrive);
        assert(PosadkaLineup::Cars[Id].Base==1 && PosadkaLineup::Cars[Id].Source==1);
        assert(F.Init(Source,1,Front[1],Rear[1],false,false,false,FleetWheels::BodyIndex(Id)));
        assert(C.SamaraBody() && C.PairedHeadlights() && C.SedanSpoiler());
        assert(C.FactoryHubs && !C.FactoryAlloy && C.FactorySize==2 && C.FactoryTint<0);
        assert(C.Find("rims")->Options.front().Description.find("14,7")!=std::string::npos);
        assert(C.Find("rimSize")->Options.front().Name=="Штатный");
        const auto Check=[&]()
        {
            for (int K=0;K<4;++K)
            {
                const Vec Point=K<2 ? Front[1] : Rear[1];
                assert((C.WheelCenters[K/2]-Vec{Point.Z,Point.X,Point.Y}*100.).Length()<1.e-6);
                assert(C.Lateral(K,false)==0. && C.Lateral(K,true)==0.);
                assert(F.Mesh(*C.Find("disc"),K)==PosadkaFactory::Brake("klassik",K));
                for (auto Part:{"rims","tyre","caliper"}) assert(F.Mesh(*C.Find(Part),K).empty());
                for (int Size=0;Size<4;++Size)
                    assert(C.Find("rims")->Options.front().BySize[Size][K]==PosadkaFactory::Part(true,K,Size));
            }
        };
        Check();
        for (auto Name:{"kit","headlights","spoiler"})
        {
            C.Focus(C.SectionOf(Name));
            C.Pick(Style(Id));
            Check();
            C.Do(Action::Apply);
            F.Commit();
            C.Close();
            Check();
        }
        C.Target=Axle::Front;
        C.Focus(C.SectionOf("rimFace"));
        C.Pick(1);
        for (int K:{0,1})
        {
            assert(F.Mesh(*C.Find("rims"),K)==PosadkaFactory::Part(true,K,2));
            assert(F.Mesh(*C.Find("tyre"),K)==PosadkaFactory::Part(true,K));
        }
        assert(!F.Original(0) && F.Original(1));
        C.Close();
        Check();
    }
    const auto Edited=F.Encode();
    assert(Edited.find("samara vaz2103 1 1 1\n")!=Edited.npos);
    assert(Edited.find("headlights vaz2103 1\n")!=Edited.npos);
    assert(Edited.find("spoiler vaz2103 1\n")!=Edited.npos);
    assert(Edited.find("samara klassik 2 2 2\nsamara vaz2105")!=Edited.npos);
    assert(Edited.find("headlights klassik 2\nheadlights vaz2105")!=Edited.npos);
    assert(Edited.find("spoiler klassik 2\nspoiler vaz2105")!=Edited.npos);
    assert(Edited.find("samara vaz2105 1 1 1\nsamara vaz2107 2 2 2\n")!=Edited.npos);
    assert(Edited.find("headlights vaz2105 1\nheadlights vaz2107 2\n")!=Edited.npos);
    assert(Edited.find("spoiler vaz2105 1\nspoiler vaz2107 2\n")!=Edited.npos);
    FleetWheels Copy;
    assert(Copy.Restore(Edited) && Copy.Init(Source,1,Front[1],Rear[1]));
    assert(!Copy.Menu.HasBodyKit() && Copy.Original(0) && Copy.Original(1));
    // При localOverride исходные колёса уже в комплекте. Скрываем
    // несовместимые панели, оставляя подтверждённый набор в профиле.
    assert(Copy.Init(Source,1,Front[1],Rear[1],true,false,false,FleetWheels::BodyIndex(1,true),false));
    assert(!Copy.Menu.HasBodyKit() && !Copy.Menu.FactoryHubs && Copy.Menu.Installed.size()==14);
    assert(Copy.Restore(Edited));
    for (auto Name:{"kit","fbumper","rbumper","grille","headlights","spoiler"})
        assert(!Copy.Menu.Find(Name) && !Copy.Menu.Installed.contains(Name));
    for (int K=0;K<4;++K)
        for (auto Name:{"rims","tyre","disc","caliper"}) assert(Copy.Mesh(*Copy.Menu.Find(Name),K).empty());
    Copy.Commit();
    assert(Copy.Encode()==Edited);
    for (int Id:{1,21,11,10})
    {
        assert(Copy.Init(Source,1,Front[1],Rear[1],false,false,false,FleetWheels::BodyIndex(Id)));
        for (auto Name:{"fbumper","rbumper","grille","headlights","spoiler"})
        {
            auto& Value=Copy.Menu.Installed.at(Name);
            assert(Value==Style(Id));
            Value=0;
        }
        Copy.Commit();
    }
    assert(Copy.Encode()==Stock);
}

std::string Signed(std::string Text)
{
    const auto End=Text.find("end ");
    if (End!=std::string::npos) Text.resize(End);
    std::uint32_t Sum=2166136261u;
    for (unsigned char Byte:Text) Sum=(Sum^Byte)*16777619u;
    return Text+"end "+std::to_string(Sum)+"\n";
}

void CheckEnamel(const Catalog& Source)
{
    FleetWheels F;
    std::array<FleetWheels::Paint,7> Colors{};
    std::string Legacy="P35WHEELS 1\n";
    for (int M=1;M<=6;++M)
    {
        assert(F.Init(Source,M,Front[M],Rear[M]));
        auto& C=F.Menu;
        auto& Zones=Colors[M];
        Zones[0]={0x123400+M,{M,100,0}};
        Zones[1]={0xffffff,{100,100,100}};
        Zones[2]={0,{-1,-1,-1}};
        Zones[3]={-1,{0,M,100}};
        for (int J=0;J<4;++J)
        {
            const int A=J/2;
            auto Swatch=C.VisibleWheels();
            Swatch[J]=Zones[J];
            assert(!F.Original(A,&Swatch) && F.Original(1-A,&Swatch) && F.Original(A));
            for (int K=0;K<4;++K)
            {
                const auto Mesh=[&](const char* Key){return F.Mesh(*C.Find(Key),K,&Swatch);};
                assert(Mesh("disc")==PosadkaFactory::Brake(PosadkaFleet::Cabin(M).Id,K));
                assert(Mesh("caliper").empty());
                if (K/2==A)
                {
                    assert(Mesh("rims")==PosadkaFactory::Part(M==1,K,M==1 ? 2:0));
                    assert(Mesh("tyre")==PosadkaFactory::Part(M==1,K));
                }
                else assert(Mesh("rims").empty() && Mesh("tyre").empty());
            }
        }
        C.WheelLacquer=Zones;
        F.Commit();
        Legacy+=std::string(PosadkaFleet::Cabin(M).Id)+" 0 1 2 0 0 0 0 3 4 5 0 0 0 0\n";
    }
    Legacy=Signed(Legacy);
    const auto Saved=F.Encode();
    assert(Saved.starts_with("P35WHEELS 2\n") && Saved.size()<=FleetWheels::MaxBytes);
    FleetWheels G;
    auto& C=G.Menu;
    assert(G.Restore(Saved));
    for (int M=6;M>=1;--M)
    {
        assert(G.Init(Source,M,Front[M],Rear[M]) && C.WheelLacquer==Colors[M]);
        assert(!G.Original(0) && !G.Original(1));
    }
    // При полностью штатной геометрии Delete должен учитывать одну только
    // эмаль, а сравнение и отмена не должны менять сохранение.
    for (auto Target:{Action::Front,Action::Rear,Action::All})
    {
        C.Do(Action::OpenWheels);
        C.Do(Target);
        G.PreviewStock();
        assert(C.Pending() && C.Draft==C.Installed);
        auto Expected=Colors[1];
        if (Target!=Action::Rear) Expected[0]=Expected[1]={};
        if (Target!=Action::Front) Expected[2]=Expected[3]={};
        assert(C.VisibleWheels()==Expected);
        assert(G.Original(0)==(Target!=Action::Rear) && G.Original(1)==(Target!=Action::Front));
        C.Comparing=true;
        C.Do(Action::Apply);
        G.Commit();
        assert(C.VisibleWheels()==Colors[1] && G.Encode()==Saved);
        C.Close();
        assert(C.VisibleWheels()==Colors[1] && !C.Pending());
        C.Do(Action::OpenWheels);
        G.PreviewStock();
        C.Pick(1);
        assert(C.VisibleWheels()==Colors[1]);
        G.PreviewStock();
        C.Do(Action::Apply);
        G.Commit();
        assert(G.Init(Source,2,Front[2],Rear[2]) && C.WheelLacquer==Colors[2]);
        assert(G.Init(Source,1,Front[1],Rear[1]) && C.WheelLacquer==Expected);
        assert(G.Restore(Saved));
    }
    // Каталожный образец заменяет только RGB выбранной зоны.
    C.Target=Axle::Front;
    C.Focus(C.SectionOf("rimLip"));
    assert(C.Index==-1);
    C.Pick(5);
    auto Sample=Colors[1];
    Sample[1].Tint=-1;
    assert(C.VisibleWheels()==Sample && C.Pending());
    C.Do(Action::Apply);
    G.Commit();
    assert(G.Restore(G.Encode()) && C.WheelLacquer==Sample && C.Installed.at("rimLip")==5);
    // Недопустимый цвет или неполное покрытие не сохраняют даже геометрию.
    const auto Catalogue=G.Encode();
    C.Installed.at("tyre")=4;
    C.WheelLacquer[3].Surface[1]=101;
    G.Commit();
    assert(G.Encode()==Catalogue);
    assert(G.Restore(Saved));
    C.Do(Action::OpenWheels);
    C.Pick(7);
    const auto Draft=C.Draft;
    auto BrokenLegacy=Legacy;
    BrokenLegacy[BrokenLegacy.find("klassik ")+8]='4';
    assert(!G.Restore(BrokenLegacy) && G.Encode()==Saved && C.Draft==Draft);
    for (const char* Invalid:{" -2 100 100 100"," 16777216 100 100 100"," -1 -1 -1 0"," 0 0 101 0"," 01 0 0 0"})
    {
        auto Bad=Saved;
        const std::string White=" 16777215 100 100 100";
        Bad.replace(Bad.rfind(White),White.size(),Invalid);
        assert(!G.Restore(Signed(Bad)) && G.Encode()==Saved);
        assert(C.Editing && C.Draft==Draft && C.WheelLacquer==Colors[1]);
    }
    assert(G.Restore(Legacy) && !C.Editing && C.WheelLacquer==FleetWheels::Paint{});
    const auto Migrated=G.Encode();
    assert(Migrated.starts_with("P35WHEELS 2\n") && F.Restore(Migrated));
    for (int M=1;M<=6;++M)
    {
        assert(F.Init(Source,M,Front[M],Rear[M]) && F.Menu.WheelLacquer==FleetWheels::Paint{});
        assert(F.Menu.Installed.at("rimFace")==1 && F.Menu.Installed.at("rimLip.rear")==5);
        for (auto& [Name,Value]:F.Menu.Installed)
            Value=int(F.Menu.Find(Name.substr(0,Name.find('.')))->Options.size())-1;
        F.Menu.WheelLacquer.fill({0xffffff,{100,100,100}});
        F.Commit();
    }
    const auto Maximum=F.Encode();
    assert(Maximum.size()<=FleetWheels::MaxBytes && G.Restore(Maximum) && G.Encode()==Maximum);
}

void CheckProfile(const Catalog& Source)
{
    FleetWheels F;
    const auto Empty=F.Encode();
    assert(F.Restore(Empty) && !F.Original(0));
    std::array<Build,7> Installed;
    for (int M=1; M<=6; ++M)
    {
        assert(F.Init(Source,M,Front[M],Rear[M]));
        auto& C=F.Menu;
        const auto Old=F.Encode();
        C.Do(Action::OpenWheels);
        C.Pick(13);
        F.Commit();
        assert(F.Encode()==Old);
        C.Do(Action::Close);
        assert(F.Original(0) && F.Original(1));
        for (int A=0; A<2; ++A)
        {
            C.Do(Action::OpenWheels);
            C.Do(A ? Action::Rear : Action::Front);
            for (int J=0; J<7; ++J)
            {
                C.Focus(J);
                C.Pick((M+J+6*A)%int(C.Current().Options.size()));
                C.Do(Action::Apply);
            }
            assert(!F.Original(A));
            if (!A) assert(F.Original(1));
        }
        F.Commit();
        Installed[M]=C.Installed;
        C.Do(Action::OpenWheels);
        C.Do(Action::All);
        assert(C.Index==-1);
        C.Pick(0);
        assert(!C.Visible().at("rims") && !C.Visible().at("rims.rear"));
        assert(!F.Original(0) && !F.Original(1));
    }
    const auto Bytes=F.Encode();
    assert(Bytes.size()<=FleetWheels::MaxBytes && Bytes!=Empty && Bytes.find("sarai")==std::string::npos);
    FleetWheels G;
    assert(G.Restore(Bytes));
    for (int M=6; M>=1; --M)
    {
        assert(G.Init(Source,M,Front[M],Rear[M]));
        assert(G.Menu.Installed==Installed[M] && G.Menu.Draft==Installed[M]);
        G.Commit();
        assert(G.Encode()==Bytes);
    }
    for (auto Target:{Action::Front,Action::Rear,Action::All})
    {
        auto& C=G.Menu;
        C.Do(Action::OpenWheels);
        C.Do(Target);
        C.Focus(C.SectionOf("caliper"));
        C.Do(Action::NextOption);
        G.PreviewStock();
        assert(C.Index==0 && C.Current().Id=="caliper" && C.Pending());
        assert(G.Original(0)==(Target!=Action::Rear) && G.Original(1)==(Target!=Action::Front));
        C.Comparing=true;
        assert(!G.Original(0) && !G.Original(1));
        C.Comparing=false;
        G.Commit();
        assert(G.Encode()==Bytes);
        C.Close();
        assert(!G.Original(0) && !G.Original(1));
        C.Do(Action::OpenWheels);
        G.PreviewStock();
        C.Do(Action::Apply);
        G.Commit();
        assert(G.Encode()!=Bytes);
        assert(G.Init(Source,2,Front[2],Rear[2]) && C.Installed==Installed[2]);
        assert(G.Init(Source,1,Front[1],Rear[1]));
        assert(G.Original(0)==(Target!=Action::Rear) && G.Original(1)==(Target!=Action::Front));
        for (const char* Id:IDs)
        {
            if (Target==Action::Rear) assert(C.Installed.at(Id)==Installed[1].at(Id));
            const auto Back=WheelKey(Id,true);
            if (Target==Action::Front) assert(C.Installed.at(Back)==Installed[1].at(Back));
        }
        assert(G.Restore(Bytes));
    }
    G.Menu.Do(Action::OpenWheels);
    G.Menu.Pick(0);
    const auto Draft=G.Menu.Draft;
    auto Bad=[&](const std::string& B)
    {
        assert(!G.Restore(B) && G.Encode()==Bytes && G.Menu.Editing);
        assert(G.Menu.Draft==Draft && G.Menu.Installed==Installed[1]);
    };
    Bad("");
    Bad(Bytes+"\n");
    Bad(std::string(FleetWheels::MaxBytes+1,'_'));
    for (std::size_t I=0; I<Bytes.size(); ++I)
    {
        auto Corrupt=Bytes;
        Corrupt[I]^=1;
        Bad(Corrupt);
        Bad(Bytes.substr(0,I));
    }
    for (const char* Invalid:{"-1","23","01","4294967296","0 1"})
    {
        auto B=Bytes;
        B.replace(B.find("klassik ")+8,1,Invalid);
        Bad(Signed(B));
    }
    assert(!G.Init(Source,0,Front[1],Rear[1]) && !G.Init(Source,7,Front[1],Rear[1]));
    assert(!G.Init(Source,1,Rear[1],Front[1]));
    assert(!G.Init(Source,1,{.7,std::numeric_limits<double>::quiet_NaN(),1.2},Rear[1]));
    auto Broken=Source;
    Broken.Slots[Broken.SectionOf("rims")].Options[0].BySize[3].pop_back();
    assert(!G.Init(Broken,1,Front[1],Rear[1]));
    assert(G.Menu.Draft==Draft && G.Encode()==Bytes);
    assert(G.Restore(Empty) && !G.Menu.Editing && G.Original(0) && G.Original(1));
    G.Menu.Installed.at("rimSize.rear")=4;
    G.Commit();
    assert(G.Encode()==Empty);
}

void CheckStudio(const Catalog& Source,int Model)
{
    using PosadkaLacquer::Studio;
    using PosadkaLacquer::Mix;
    FleetWheels Fleet;
    assert(Fleet.Init(Source,Model,Front[Model],Rear[Model]));
    auto& C=Fleet.Menu;
    PosadkaLacquer::FleetPaint Body;
    auto& Saved=Body.Saved[Model];
    const int RGB=Body.Factory(Model);
    Studio S;
    S.OpenFleet(C,Saved,RGB);
    assert(S.Active && S.Fleet && !S.BodyOnly && !S.Matches(Source) && S.Page().RGB()==RGB);
    assert(C.PaintView(0).Dist==Source.PaintView(0).Dist && C.PaintView(0).Pitch==.172);
    const bool Alloy=Model!=1;
    assert((S.Pages[1].StockMix()==(Alloy ? Mix{0xc5c5c5,{83,71,0}} : Mix{0x555555,{30,47,0}})));
    assert((S.Pages[2].StockMix()==(Alloy ? Mix{0xdadada,{95,94,0}} : Mix{0x555555,{90,94,0}})));
    S.Page().Sample(8);
    S.Page().Coat(2);
    S.Select(3);
    S.CopyBody();
    S.CopyAxle();
    S.Select(2);
    S.Page().Sample(2);
    S.Page().Coat(5);
    S.Page().Set(4,92);
    S.CopyAxle();
    const auto Pending=S.VisibleWheels();
    assert(Pending[0]==S.Pages[0].Draft && Pending[0]==Pending[2] && Pending[1]==Pending[3]);
    assert((Pending[1]==Mix{0xc9ccd2,{100,92,100}}));
    S.Compare(true);
    assert(!S.ApplyFleet(C,Saved,RGB) && S.VisibleWheels()==C.WheelLacquer);
    S.Compare(false);
    C.Installed.at("rimFace.rear")=2;
    assert(!S.ApplyFleet(C,Saved,RGB) && Saved.Empty() && Fleet.Original(0));
    C.Installed.at("rimFace.rear")=0;
    assert(!S.ApplyFleet(C,Saved,RGB+1) && !S.ApplyFleet(C,Saved,-1));
    assert(S.ApplyFleet(C,Saved,RGB) && !S.ApplyFleet(C,Saved,RGB));
    assert(C.WheelLacquer==Pending && Saved==Pending[0]);
    Fleet.Commit();
    FleetWheels Reload;
    PosadkaLacquer::FleetPaint Repaint;
    assert(Reload.Restore(Fleet.Encode()) && Repaint.Restore(Body.Encode()));
    assert(Reload.Init(Source,Model,Front[Model],Rear[Model]));
    S.OpenFleet(Reload.Menu,Repaint.Saved[Model],RGB);
    assert(S.Active && !S.Pending() && S.VisibleWheels()==Pending && S.Page().Draft==Saved);
    S.Select(4);
    S.Page().Sample(15);
    S.Page().Reset();
    assert(!S.Pending());
    C.Do(Action::OpenWheels);
    S.OpenFleet(C,Saved,RGB);
    assert(!S.Active);
    C.Close();
    C.WheelLacquer={};
    C.Installed.at("rimFace.rear")=2;
    S.OpenFleet(C,Saved,RGB);
    assert(S.Active && S.Pages[3].RGB()==0x555a61);
}
}

int main()
{
    PosadkaStickers::Editor Stamps;
    auto Source=PosadkaFixture::Read(Stamps);
    // В общий тестовый поток входят только ракурсы осей. Задаём ракурс
    // кузова из runtime/world.json, чтобы отличить его от пустого View.
    Source.Slots[Source.SectionOf("color")].Options.front().Pose={-.56,.172,6.85,{0,.7,.1},.82};
    Source.Installed.at("rims")=9;
    Source.WheelLacquer[0].Tint=0xff6677;
    const auto Installed=Source.Installed;
    for (int M=1; M<=6; ++M)
    {
        CheckOptions(Source,M);
        CheckPins(Source,M);
        CheckStudio(Source,M);
        IndependentParts(Source,M);
    }
    CheckProfile(Source);
    CheckEnamel(Source);
    ClassicSedans(Source);
    DaewooHatch<PosadkaLineup::Tico>(Source);
    DaewooHatch<PosadkaLineup::Lanos>(Source);
    assert(Source.Installed==Installed && Source.Find("rims")->Options[0].Name!="Заводские");
    std::cout<<"FleetWheels OK, 6 bases, 24 wheel paths, 2 axles, 76 choices, 4 diameters, 2103/2105/2106/2107 steel wheels, Tico R12, Lanos R13 and imports\n";
}
