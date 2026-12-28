// node tools/test/unreal-style.mjs ./NivaShop
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaFleetOrbit.h"
#include "../Source/Posadka35/PosadkaPartCursor.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaStyle;
constexpr int Model=PosadkaNiva::Model;
static_assert(Model==17);

PosadkaOrbit::Vec Centre(int Variant,int Wheel)
{
    const auto P=PosadkaLineup::Hub(Wheel,Variant);
    return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
}

void Init(FleetWheels& F,const Catalog& C,int Variant=Model)
{
    assert(F.Init(C,PosadkaLineup::Cars[Variant].Base,Centre(Variant,1),Centre(Variant,3),
                  false,Variant==PosadkaLineup::Matiz,Variant==Model,0,true,PosadkaLineup::Offroad(Variant)));
    assert(bool(F.Menu.Find("expedition"))==(Variant==Model));
}

void OffroadWheels(const Catalog& Source)
{
    FleetWheels F;
    assert(!F.Init(Source,2,Centre(Model,1),Centre(Model,3),false,false,false,0,true,true));
    assert(!F.Init(Source,1,Centre(Model,1),Centre(Model,3),true,false,false,0,true,true));
    Init(F,Source);
    auto& C=F.Menu;
    C.Installed.at("expedition")=1;
    F.Commit();
    const auto Saved=F.Encode();
    for (int Variant:{9,18})
    {
        Init(F,Source,Variant);
        assert(PosadkaLineup::SplitRims(Variant) && !C.Installed.contains("expedition"));
        assert(C.FactoryHubs && !C.FactoryAlloy && C.FactorySize==2);
        assert(C.FactoryTint==PosadkaNiva::RimTint(false));
        const auto& Rim=*C.Find("rims");
        const auto& Tyre=*C.Find("tyre");
        assert(Rim.Options.front().Description.find("Экспедиция")==std::string::npos);
        for (int K=0;K<4;++K)
        {
            assert(F.Original(K/2) && !F.TrailTyre(K>=2));
            assert(F.Mesh(Rim,K)==PosadkaNiva::Rim(K,2) && F.Mesh(Tyre,K).empty());
            for (int D=0;D<4;++D) assert(Rim.Options.front().BySize[D][K]==PosadkaNiva::Rim(K,D));
            FleetWheels::Paint Preview{};
            Preview[K&2].Tint=0x102030;
            assert(F.Mesh(Rim,K,&Preview)==PosadkaNiva::Rim(K,2));
            assert(F.Mesh(Tyre,K,&Preview)==PosadkaFactory::Part(true,K));
        }
        C.Do(Action::OpenWheels);
        C.Do(Action::Rear);
        C.Pick(8);
        assert(F.Mesh(Rim,3)==Rim.Options[8].BySize[0][3] && F.Mesh(Rim,1)==PosadkaNiva::Rim(1,2));
        C.Comparing=true;
        assert(F.Mesh(Rim,3)==PosadkaNiva::Rim(3,2));
        C.Comparing=false;
        F.PreviewStock();
        assert(F.Mesh(Rim,3)==PosadkaNiva::Rim(3,2) && F.Mesh(Tyre,3).empty());
        C.Close();
        F.Commit();
        assert(F.Encode()==Saved);
    }
    // После выхода из 4×4 исходная «классика» снова использует цельное колесо.
    assert(F.Init(Source,1,Centre(Model,1),Centre(Model,3)));
    assert(!PosadkaLineup::SplitRims(1) && F.Mesh(*C.Find("rims"),1).empty());
    Init(F,Source);
    assert(C.Installed.at("expedition")==1 && F.TrailTyre(false) && F.TrailTyre(true));
}

void Pin(const Catalog& C)
{
    assert(C.Points().size()==3);
    for (bool Flip:{false,true}) for (int Width:{1280,1680,2560})
    {
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Model,true);
        auto Plan=C.View();
        if (Flip) Plan.Yaw=-Plan.Yaw;
        Rig.Look(Plan);
        for (bool Show:{false,true})
        {
            Rig.ShowCard(Show);
            const auto Frame=Rig.Tick(2.,Width/720.,true);
            const auto Marks=PosadkaPins::Project(C.Points(),Frame,Width,720,-1,-1,false,Model);
            const auto It=std::find_if(Marks.begin(),Marks.end(),
                [&](const auto& M){return M.Section==C.Section && M.Axle==-1;});
            assert(It!=Marks.end() && (!Show || It->X>472.));
            assert(PosadkaPins::Pick(Marks,It->X,It->Y)==It-Marks.begin());
        }
    }
}

void Input(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source);
    auto& C=F.Menu;
    const auto Stock=F.Encode();
    const auto CheckTyres=[&](bool Trail)
    {
        for (int K=0;K<4;++K)
        {
            assert(F.Mesh(*C.Find("rims"),K)==PosadkaNiva::Rim(K,2));
            assert(F.TrailTyre(K>=2)==Trail);
            const auto T=F.Mesh(*C.Find("tyre"),K);
            if (Trail) assert(T==PosadkaNiva::TrailTyre(K));
            else assert(T.empty());
        }
    };
    CheckTyres(false);
    const int Section=C.SectionOf("expedition");
    Card UI{1280,720,115,530};
    UI.VehicleIndex=Model;
    UI.CanPaintBody=true;
    const auto Enter=UI.Pick(C);
    assert(Enter.Command==Action::Open && Enter.Row==Section);
    C.Do(Enter.Command,Enter.Row);
    assert(C.Editing && C.Section==Section && C.Index==0);
    C.Do(Action::NextOption);
    assert(C.Pending() && C.Index==1);
    CheckTyres(true);
    C.Comparing=true;
    CheckTyres(false);
    C.Comparing=false;
    C.Draft.at("tyre.rear")=1;
    assert(F.TrailTyre(false) && !F.TrailTyre(true));
    C.Draft.at("tyre.rear")=0;
    C.Draft.at("rims")=3;
    assert(!F.TrailTyre(false) && F.TrailTyre(true));
    C.Draft.at("rims")=0;
    UI.X=1160;
    UI.Y=41;
    const auto Reset=UI.Pick(C);
    assert(Reset.Command==Action::PickOption && Reset.Row==0);
    C.Do(Reset.Command,Reset.Row);
    assert(!C.Pending() && C.Index==0);
    CheckTyres(false);
    C.Close();
    C.Do(Action::TogglePins);
    for (bool Flip:{false,true})
    {
        PosadkaRail::Cursor Pointer;
        assert(Pointer.Focus(C,PosadkaRail::Kit,Flip));
        assert(Pointer.Section==Section && Pointer.Axle==-1);
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Model,true);
        Rig.Look(Pointer.ViewFor(C));
        const auto Shot=Rig.Tick(2.,16./9.,true);
        const auto Marks=PosadkaPins::Project(C.Points(),Shot,1280,720,Section,-1,false,Model);
        Pointer.Animate(Marks,2.,Rig);
        assert(Pointer.ShowLabel && Pointer.Selected>=0);
        const auto Picked=PosadkaPins::Pick(Marks,Pointer.X,Pointer.Y);
        assert(Picked==Pointer.Selected);
        PosadkaRail::Cursor Click;
        assert(Click.At(C,Marks[Picked],Flip) && Click.Index==PosadkaRail::Kit && Click.Section==Section);
        for (int Direction:{0,1,3})
        {
            const bool Rear=Direction<2 && (Direction==0)!=Flip;
            assert(Pointer.Step(C,Direction));
            assert(Pointer.Index==(Rear ? PosadkaRail::RearRim : PosadkaRail::FrontRim));
            assert(Pointer.Flip==Flip && Pointer.Step(C,2));
            assert(Pointer.Section==Section && Pointer.Index==PosadkaRail::Kit && Pointer.Flip==Flip);
        }
        C.Do(Action::Open,Click.Section);
        assert(C.Editing && C.Current().Id=="expedition");
        C.Do(Action::Magnify);
        assert(C.Magnified && C.View().Dist<C.NormalView().Dist);
        C.Close();
    }
    assert(F.Encode()==Stock);
}

std::string Sign(std::string Data)
{
    if (const auto End=Data.find("end ");End!=Data.npos) Data.resize(End);
    return Data+"end "+std::to_string(PosadkaGarageSave::Detail::Checksum(Data))+"\n";
}

void Check(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source);
    auto& C=F.Menu;
    const int Id=C.SectionOf("expedition");
    assert(Id==-1+int(C.Slots.size()) && C.Slots[Id].Options.size()==2 && !C.CompactBody);
    assert(!F.Init(Source,1,Centre(Model,1),Centre(Model,3),false,true,true));
    assert(!F.Init(Source,2,Centre(Model,1),Centre(Model,3),false,false,true));
    assert(F.Original(0) && F.Original(1));
    C.Do(Action::OpenWheels);
    C.Do(Action::Rear);
    C.Pick(8);
    C.Do(Action::Apply);
    C.Close();
    C.WheelLacquer[0]={0x102030,{20,5,10}};
    C.WheelLacquer[3]={0x070809,{50,11,41}};
    F.Commit();
    const auto Paint=C.WheelLacquer;
    const auto Before=C.Installed;
    const auto V2=F.Encode();
    assert(V2.starts_with("P35WHEELS 2\n"));
    C.Do(Action::Open,Id);
    assert(C.Index==0 && C.Selected().Mesh=="panel_niva_0");
    Pin(C);
    C.Do(Action::NextOption);
    F.PreviewStock();
    assert(C.Pending() && !C.Current().Wheel() && C.Selected().Name=="Экспедиция");
    assert(C.Selected().Mesh=="panel_niva_0_trail" && C.VisibleWheels()==Paint);
    auto Expected=Before;
    Expected.at("expedition")=1;
    assert(C.Visible()==Expected && C.Installed==Before);
    C.Comparing=true;
    assert(C.Visible()==Before && C.VisibleWheels()==Paint);
    C.Do(Action::Apply);
    F.Commit();
    assert(F.Encode()==V2);
    C.Do(Action::Close);
    assert(!C.Pending() && C.Visible()==Before);
    C.Do(Action::Open,Id);
    C.Do(Action::PickOption,1);
    C.Do(Action::Apply);
    F.Commit();
    Pin(C);
    const auto V4=F.Encode();
    assert(V4.starts_with("P35WHEELS 4\n") && V4.find("\nniva 1\n")!=V4.npos);
    assert(V4.size()<=FleetWheels::MaxBytes && C.Installed==Expected && C.WheelLacquer==Paint);

    // Другие кузова того же шасси не получают экспедиционный обвес.
    FleetWheels Copy;
    assert(Copy.Restore(V4));
    for (int Other:{1,9,18,PosadkaLineup::Matiz})
    {
        Init(Copy,Source,Other);
        Copy.Commit();
        assert(Copy.Encode()==V4);
    }
    Init(Copy,Source);
    assert(Copy.Menu.Installed==Expected && Copy.Menu.WheelLacquer==Paint);
    C.Pick(0);
    const auto Bad=[&](const std::string& Bytes)
    {
        assert(!F.Restore(Bytes) && F.Encode()==V4);
        assert(C.Editing && C.Visible()==Before && C.Installed==Expected && C.WheelLacquer==Paint);
    };
    for (std::size_t I=0;I<V4.size();++I)
    {
        auto Corrupt=V4;
        Corrupt[I]^=1;
        Bad(Corrupt);
        Bad(V4.substr(0,I));
    }
    for (const char* BadRow:{"niva 2","niva 01","niva -1","niva 0","niva 1\nniva 1","dps_niva 1",""})
    {
        auto Broken=V4;
        Broken.replace(Broken.find("niva 1"),6,BadRow);
        Bad(Sign(Broken));
    }
    C.Installed.at("expedition")=2;
    C.Installed.at("tyre")=3;
    F.Commit();
    assert(F.Encode()==V4 && F.Restore(V2) && C.Installed==Before);
    assert(F.Restore(V4) && !C.Editing && C.Installed==Expected);
    C.Do(Action::Open,Id);
    C.Do(Action::PrevOption);
    C.Do(Action::Apply);
    F.Commit();
    assert(F.Encode()==V2);

    // При наличии M150 в профиле снятие обвеса возвращает прежнюю v3.
    Init(F,Source,PosadkaLineup::Matiz);
    C.Focus(C.SectionOf("kit"));
    C.Pick(4);
    C.Do(Action::Apply);
    F.Commit();
    const auto V3=F.Encode();
    const auto Turbo=C.Installed;
    Init(F,Source);
    assert(V3.starts_with("P35WHEELS 3\n") && F.Restore(V3) && C.Installed==Before);
    C.Focus(Id);
    C.Pick(1);
    C.Do(Action::Apply);
    F.Commit();
    const auto Both=F.Encode();
    assert(Both.size()<=FleetWheels::MaxBytes && Copy.Restore(Both) && Copy.Menu.Installed==Expected);
    Init(Copy,Source,PosadkaLineup::Matiz);
    assert(Copy.Menu.Installed==Turbo && Copy.Encode()==Both);
    assert(F.Restore(V3) && C.Installed==Before && F.Encode()==V3);

    std::string V1="P35WHEELS 1\n";
    for (int I=1;I<=6;++I)
        V1+=std::string(PosadkaFleet::Cabin(I).Id)+" 0 1 2 0 0 0 0 3 4 5 0 0 0 0\n";
    assert(F.Restore(V4) && F.Restore(Sign(V1)));
    assert(C.Installed.at("expedition")==0 && C.Installed.at("rimLip.rear")==5);
    assert(C.WheelLacquer==FleetWheels::Paint{} && F.Encode().starts_with("P35WHEELS 2\n"));
}
}

int main()
{
    PosadkaStickers::Editor Stamps;
    const auto Source=PosadkaFixture::Read(Stamps);
    OffroadWheels(Source);
    Check(Source);
    Input(Source);
    std::cout<<"Niva 21214/2131/21213: factory steel, expedition, preview, pins, M150 and profiles v1-v4 OK\n";
}
