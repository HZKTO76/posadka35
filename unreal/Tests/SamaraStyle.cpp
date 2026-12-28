// node tools/test/unreal-style.mjs ./SamaraStyle
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaFleetPaint.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaStyle;
using PosadkaSamara::Setup;
using PosadkaSamara::Parts;
constexpr int Priora=PosadkaLineup::Priora;
constexpr int Tico=PosadkaLineup::Tico,Lanos=PosadkaLineup::Lanos;
constexpr int Bodies[]={1,2,3,4,5,7,10,11,12,13,14,15,16,21,Tico,Lanos};
constexpr int Niva=PosadkaNiva::Model,Matiz=PosadkaLineup::Matiz,Kalina=PosadkaLineup::Kalina;

PosadkaOrbit::Vec Centre(int Id,int Wheel)
{
    if (PosadkaLineup::ClassicStyle(Id))
        return Wheel<2 ? PosadkaOrbit::Vec{.691510737,.280800008,1.27} :
                         PosadkaOrbit::Vec{.692722920,.280800008,-1.15};
    const auto P=PosadkaLineup::Hub(Wheel,Id);
    return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
}

void Init(FleetWheels& F,const Catalog& Source,int Id,bool FactoryShell=true)
{
    assert(F.Init(Source,PosadkaLineup::Cars[Id].Base,Centre(Id,1),Centre(Id,3),false,
                  Id==Matiz,Id==Niva,FleetWheels::BodyIndex(Id),FactoryShell));
    assert(F.Menu.SamaraBody()==(PosadkaLineup::SamaraKit(Id,FactoryShell)));
    assert(!F.Menu.Editing && F.Menu.Draft==F.Menu.Installed);
}

void Select(FleetWheels& F,const char* Name,int Value)
{
    auto& C=F.Menu;
    assert(C.SectionOf(Name)>=0);
    C.Do(Action::Open,C.SectionOf(Name));
    C.Do(Action::PickOption,Value);
    assert(C.Index==Value);
    C.Do(Action::Apply);
    F.Commit();
    C.Close();
}

int CheckShop(const Catalog& Source,int Id)
{
    FleetWheels F;
    Init(F,Source,Id);
    auto& C=F.Menu;
    assert(C.HasBodyKit() && !C.CompactBody && C.BodyKitSection()==C.SectionOf("kit"));
    const std::size_t Pair=PosadkaSamara::Paired(Id);
    const std::size_t Extra=Pair+PosadkaSamara::HasSpoiler(Id);
    assert(C.SedanSpoiler()==PosadkaSamara::HasSpoiler(Id));
    assert(C.Slots.size()==11+Extra && C.Installed.size()==17+Extra && !C.Installed.contains("kit"));
    const auto* Optics=C.Find("headlights");
    assert(bool(Optics)==bool(Pair) && C.Installed.count("headlights")==Pair);
    if (Optics) assert(!Optics->Wheel() && Optics->Options.size()==3 && C.Installed.at("headlights")==0);
    assert(C.Find("kit")->Options.size()==3);
    if (Id==Tico || Id==Lanos)
    {
        static_assert(Tico==22 && PosadkaLineup::Year[Tico]==1998);
        static_assert(PosadkaLineup::SamaraKit(Tico,false) && PosadkaSamara::Paired(Tico) &&
                      !PosadkaSamara::HasSpoiler(Tico) && !PosadkaLineup::SamaraRim(Tico));
        static_assert(Lanos==23 && PosadkaLineup::Year[Lanos]==1998);
        static_assert(PosadkaLineup::SamaraKit(Lanos,false) && PosadkaSamara::Paired(Lanos) &&
                      !PosadkaSamara::HasSpoiler(Lanos) && !PosadkaLineup::SamaraRim(Lanos));
        assert(!C.Find("spoiler") && !C.SedanSpoiler() && Optics && Optics->Name=="Блок-фары");
        const bool SX=Id==Tico;
        assert(Optics->Options.front().Brand==(SX ? "TICO SX" : "LANOS T100"));
        assert(C.Find("kit")->Name==(SX ? "Комплекты Tico SX" : "Комплекты Lanos"));
        assert(Optics->Options[1].Description.find(SX ? "многогранный" : "гранёные")!=std::string::npos);
        assert(Optics->Options[2].Description.find("световод")!=std::string::npos);
        assert(C.Find("fbumper")->Options[1].Description.find(SX ? "прямоугольные" : "овальные")!=std::string::npos);
        assert(C.Find("fbumper")->Options[2].Description.find("круглые")!=std::string::npos);
        assert(C.Find("rbumper")->Options[0].Description.find(SX ? "заднего хода" : "пятой двери")!=std::string::npos);
        assert(C.Find("grille")->Options[2].Description.find(SX ? "вишнёвый" : "красной")!=std::string::npos);
        const auto Light=PosadkaLineup::Layout(Id).Light;
        if (SX) assert(Light.X>159.68 && Light.Y==44.5 && std::abs(Light.Z-62.52)<.03);
        else assert(Light.X>194.4 && Light.Y==44.38 && Light.Z==60.68);
        for (int Style:{-1,0,1,2,3})
        {
            const bool Fog=Style==1 || Style==2;
            assert(PosadkaSamara::HasFog(Id,Style)==Fog);
            const auto P=PosadkaSamara::FogPosition(Id,Style);
            if (!Fog) { assert(P.X==0. && P.Y==0. && P.Z==0.); continue; }
            if (SX)
            {
                assert(P.X==(Style==1 ? 164. : 163.1) && P.Y==(Style==1 ? 47.9 : 50.8));
                assert(P.Z==(Style==1 ? 30.2 : 28.7));
            }
            else
            {
                assert(P.X>(Style==1 ? 193.1 : 191.3) && P.X<204.);
                assert(P.Y==(Style==1 ? 52.8 : 56.) && P.Z==(Style==1 ? 28.8 : 28.4));
            }
            assert(PosadkaSamara::FogColor(Id,Style)==PosadkaSamara::FogColor(Kalina,1));
        }
        for (int K=0;K<15;++K)
        {
            const bool Swap=K==2 || K==3 || K==5 || K==6 || K==7;
            assert(bool(PosadkaSamara::ForPanel(Id,K))==Swap);
            for (int Style:{0,1,2})
            {
                const auto Name=(SX ? "panel_tico_" : "panel_lanos_")+std::to_string(K)+(Style ? "_style"+std::to_string(Style) : "");
                assert(PosadkaSamara::Asset(Id,K,Style)==(Swap ? Name : ""));
            }
        }
    }
    if (Id==PosadkaLineup::Troyka)
    {
        static_assert(PosadkaLineup::ClassicStyle(21) && !PosadkaLineup::ClassicSedan(21) &&
                      PosadkaLineup::SamaraKit(21) && PosadkaLineup::SamaraKit(21,false));
        assert(Optics && C.SedanSpoiler() && Optics->Options.front().Brand=="2103");
        assert(C.Find("kit")->Options.front().Brand=="2103" && Optics->Name=="Круглые фары");
        assert(Optics->Options[0].Description.find("Две пары")!=std::string::npos);
        assert(Optics->Options[1].Description.find("серебристые")!=std::string::npos);
        assert(Optics->Options[2].Description.find("перекладинами")!=std::string::npos);
        assert(C.Find("fbumper")->Options[0].Description.find("противотуманными")!=std::string::npos);
        assert(C.Find("fbumper")->Options[2].Description.find("жёлтые")!=std::string::npos);
        assert(C.Find("grille")->Options[1].Description.find("Сдвоенные")!=std::string::npos);
        assert(C.Find("rbumper")->Options[0].Description.find("заднего хода")!=std::string::npos);
        for (int Style:{-1,0,1,2,3})
        {
            assert(PosadkaSamara::HasFog(Id,Style)==(Style>=0 && Style<3));
            const auto P=PosadkaSamara::FogPosition(Id,Style);
            assert(P.X==207.35 && P.Y==25. && P.Z==(Style==2 ? 58.91 : Style==1 ? 56.81 : 57.));
            const auto Color=PosadkaSamara::FogColor(Id,Style);
            const auto Warm=PosadkaSamara::FogColor(Kalina,2);
            if (Style==2) assert(Color[0]==1.f && Color[1]>.45f && Color[1]<.7f && Color[2]<.07f);
            else assert(Color==Warm);
        }
    }
    if (Id==1)
    {
        static_assert(PosadkaLineup::SamaraKit(1) && !PosadkaLineup::SamaraKit(1,false) &&
                      PosadkaSamara::Paired(1) && PosadkaSamara::HasSpoiler(1));
        assert(Optics && C.SedanSpoiler() && Optics->Options.front().Brand=="2106");
        assert(C.Find("kit")->Options.front().Brand=="2106" && Optics->Name=="Круглые фары");
        assert(Optics->Options[0].Description.find("Четыре круглые")!=std::string::npos);
        assert(Optics->Options[1].Description.find("гранёные")!=std::string::npos);
        assert(Optics->Options[2].Description.find("перекрестия")!=std::string::npos);
        assert(C.Find("fbumper")->Options[0].Description.find("клыками")!=std::string::npos);
        assert(C.Find("grille")->Options[1].Description.find("Шесть")!=std::string::npos);
        assert(C.Find("rbumper")->Options[2].Description.find("жалюзи")!=std::string::npos);
    }
    if (Id==10 || Id==11)
    {
        assert(Optics && C.SedanSpoiler() && Optics->Options.front().Brand==(Id==10 ? "2105" : "2107"));
        assert(C.Find("kit")->Options.front().Brand==Optics->Options.front().Brand);
        assert(C.Find("fbumper")->Options[0].Description.find(Id==10 ? "под бампером" : "на бампере")!=std::string::npos);
        assert(C.Find("grille")->Options[2].Description.find("без эмблемы")!=std::string::npos);
        assert(Optics->Options[2].Description.find("линза")!=std::string::npos);
    }
    if (PosadkaLineup::ClassicStyle(Id) && Id!=PosadkaLineup::Troyka)
    {
        for (int Style:{-1,0,1,2,3}) assert(!PosadkaSamara::HasFog(Id,Style));
        for (auto Name:{"kit","fbumper","rbumper","grille","headlights","spoiler"})
            for (const auto& O:C.Find(Name)->Options)
            {
                assert(O.Description.find("противотуман")==std::string::npos);
                assert(O.Description.find("ПТФ")==std::string::npos);
            }
    }
    if (Id==Priora)
    {
        static_assert(PosadkaLineup::Rim14(Priora) && PosadkaSamara::Paired(Priora) &&
                      PosadkaSamara::HasSpoiler(Priora) && !PosadkaLineup::SamaraKit(Priora,false));
        assert(Optics && Optics->Options.front().Brand=="2170" && C.Find("kit")->Options.front().Brand=="2170");
        assert(Optics->Options[1].Description.find("кольца")!=std::string::npos);
        assert(Optics->Options[2].Description.find("линза")!=std::string::npos);
        assert(C.Find("rims")->Options.front().Description.find("175/65 R14")!=std::string::npos);
        assert(C.Find("rimSize")->Options.front().Name=="Штатный R14");
        for (int K=0;K<4;++K)
        {
            assert(PosadkaFactory::PressedTyre(Id,K)==(K%2 ? "stock_vaz2112_tyre_r" : "stock_vaz2112_tyre_l"));
            assert(F.Mesh(*C.Find("rims"),K)==PosadkaFactory::TwelveRim(K));
            assert(F.Mesh(*C.Find("tyre"),K).empty());
        }
        for (int Style=0;Style<3;++Style)
        {
            assert(PosadkaSamara::HasFog(Id,Style));
            const auto P=PosadkaSamara::FogPosition(Id,Style);
            assert(P.X==207. && P.Y==42.4 && P.Z==29.45);
            assert(C.Find("grille")->Options[Style].Mesh==PosadkaSamara::Asset(Id,7,Style));
        }
        for (int Invalid:{-1,3}) assert(!PosadkaSamara::HasFog(Id,Invalid));
    }
    if (Id==Kalina)
    {
        static_assert(!PosadkaLineup::TenFamily(Kalina) && PosadkaSamara::Paired(Kalina));
        assert(Optics && Optics->Options.front().Brand=="1118" && C.Find("kit")->Options.front().Brand=="1118");
        assert(C.Find("rims")->Options.front().Description.find("175/70 R13")!=std::string::npos);
        assert(PosadkaFactory::PressedTyre(Id,1)=="stock_lanos_tyre_r");
        assert(C.Find("rbumper")->Options.front().Description.find("крышке багажника")!=std::string::npos);
        for (int Style=0;Style<3;++Style)
        {
            assert(PosadkaSamara::HasFog(Id,Style));
            const auto P=PosadkaSamara::FogPosition(Id,Style);
            assert(P.X>176. && P.X<209. && P.Y>40. && P.Y<79. && P.Z>19. && P.Z<48.);
            assert(C.Find("rbumper")->Options[Style].Pin.X==-202.);
        }
        for (int Invalid:{-1,3}) assert(!PosadkaSamara::HasFog(Id,Invalid));
    }
    if (Id==PosadkaLineup::Eleven || Id==PosadkaLineup::Twelve)
    {
        const bool Wagon=Id==PosadkaLineup::Eleven;
        const auto Label=Wagon ? "2111" : "2112";
        assert(C.Find("kit")->Options.front().Brand==Label && Optics->Options.front().Brand==Label);
        if (Wagon)
        {
            assert(C.Find("rims")->Options.front().Description.find("175/70 R13")!=std::string::npos);
            assert(PosadkaFactory::PressedTyre(Id,1)=="stock_lanos_tyre_r");
            assert(C.Find("rbumper")->Options.front().Description.find("на двери")!=std::string::npos);
        }
        for (int Style=0;Style<3;++Style)
        {
            assert(PosadkaSamara::HasFog(Id,Style));
            const auto P=PosadkaSamara::FogPosition(Id,Style);
            const auto Q=PosadkaSamara::FogPosition(PosadkaLineup::Ten,Style);
            assert(P.X==Q.X && P.Y==Q.Y && P.Z==Q.Z);
            assert(std::abs(C.Find("rbumper")->Options[Style].Pin.X+(Wagon ? 215. : 203.5))<.001);
        }
    }
    for (const auto& P:Parts)
    {
        const auto* Slot=C.Find(P.Id);
        assert(Slot && !Slot->Wheel() && P.Count==3 && Slot->Options.size()==3);
        assert(PosadkaSamara::Asset(Id,P.Panel,-1).empty() && PosadkaSamara::Asset(Id,P.Panel,P.Count).empty());
        for (int I=0;I<P.Count;++I)
        {
            const auto& O=Slot->Options[I];
            assert(!O.Mesh.empty() && !O.Description.empty() && O.Pose.Dist>0.);
            assert(O.Mesh==PosadkaSamara::Asset(Id,P.Panel,I));
        }
    }
    C.Do(Action::OpenWheels);
    C.Do(Action::Rear);
    Select(F,"rims",7);
    C.WheelLacquer[0]={0x254667,{40,15,35}};
    F.Commit();
    const auto Coats=C.WheelLacquer;
    const auto Stock=C.Installed;
    const auto V2=F.Encode();
    assert(Stock.at("rims.rear")==7 && Stock.at("rims")==0 && V2.starts_with("P35WHEELS 2\n"));

    // Примерка в каталоге, сравнение и смена категории не меняют профиль.
    C.Do(Action::Open,C.BodyKitSection());
    C.Do(Action::PickOption,2);
    auto Expected=Stock;
    PosadkaSamara::Install(Expected,{2,2,2});
    assert(C.Pending() && C.Visible()==Expected && C.VisibleWheels()==Coats);
    F.PreviewStock();
    C.Comparing=true;
    C.Do(Action::Apply);
    F.Commit();
    assert(C.Visible()==Stock && C.Draft==Expected && F.Encode()==V2);
    C.Do(Action::Close);
    assert(C.Visible()==Stock && C.Draft==Stock);
    C.Do(Action::Open,C.SectionOf("grille"));
    C.Do(Action::PickOption,1);
    assert(C.Pending());
    C.Do(Action::Open,C.SectionOf("fbumper"));
    assert(C.Draft==Stock);
    C.Do(Action::PickOption,3);
    assert(C.Draft==Stock);
    C.Close();

    for (int K:{1,2,0})
    {
        Select(F,"kit",K);
        PosadkaSamara::Install(Expected,{K,K,K});
        assert(C.Installed==Expected && C.WheelLacquer==Coats);
    }
    assert(F.Encode()==V2);
    int Count=0;
    for (int Wing=0;Wing<(C.SedanSpoiler() ? 3 : 1);++Wing)
    for (int Light=0;Light<(Optics ? 3 : 1);++Light)
    for (int I=0;I<27;++I)
    {
        if (!I && !Light && Wing)
        {
            Select(F,"spoiler",Wing);
            Expected.at("spoiler")=Wing;
            assert(C.Installed==Expected);
        }
        if (!I && Optics)
        {
            Select(F,"headlights",Light);
            Expected.at("headlights")=Light;
            assert(C.Installed==Expected);
        }
        const Setup Style{I/9,I/3%3,I%3};
        assert(PosadkaSamara::Valid(Style));
        PosadkaSamara::Install(Expected,Style);
        for (std::size_t J=0;J<Parts.size();++J)
        {
            const auto& P=Parts[J];
            Select(F,P.Id,Style[J]);
            assert(PosadkaSamara::InstalledAsset(Id,P.Panel,C.Installed)==PosadkaSamara::Asset(Id,P.Panel,Style[J]));
        }
        C.Focus(C.BodyKitSection());
        assert(C.Index==(Style[0]==Style[1] && Style[1]==Style[2] ? Style[0] : -1));
        const auto Saved=F.Encode();
        assert(Saved.starts_with(Wing ? "P35WHEELS 7\n" : Light ? "P35WHEELS 6\n" : I ? "P35WHEELS 5\n" : "P35WHEELS 2\n"));
        assert(C.Installed==Expected && C.WheelLacquer==Coats);
        FleetWheels Copy;
        assert(Copy.Restore(Saved));
        Init(Copy,Source,Id);
        assert(Copy.Menu.Installed==Expected && Copy.Menu.WheelLacquer==Coats);
        Copy.Commit();
        assert(Copy.Encode()==Saved);
        ++Count;
    }
    assert(F.Restore(V2) && !C.Editing && C.Draft==Stock && C.Installed==Stock);
    if (Id==Tico || Id==Lanos) assert(Count==81);
    return Count;
}

std::string Signed(std::string Bytes)
{
    if (const auto P=Bytes.find("end ");P!=Bytes.npos) Bytes.resize(P);
    return Bytes+"end "+std::to_string(PosadkaGarageSave::Detail::Checksum(Bytes))+"\n";
}

void CheckProfiles(const Catalog& Source)
{
    FleetWheels F;
    auto& C=F.Menu;
    const auto V2=F.Encode();
    Init(F,Source,Matiz);
    Select(F,"kit",4);
    const auto Turbo=C.Installed;
    const auto V3=F.Encode();
    Init(F,Source,Niva);
    Select(F,"expedition",1);
    const auto V4=F.Encode();
    assert(V3.starts_with("P35WHEELS 3\n") && V4.starts_with("P35WHEELS 4\n"));
    for (const auto& [Id,Name]:{std::pair{2,"fbumper"},{12,"rbumper"},{13,"grille"}})
    {
        Init(F,Source,Id);
        for (const auto& P:Parts) assert(C.Installed.at(P.Id)==0);
        Select(F,Name,Id==12 ? 2 : 1);
    }
    const auto V5=F.Encode();
    assert(V5.find("niva 1\nsamara klin 1 0 0\nsamara vaz2108 0 2 0\nsamara vaz21099 0 0 1\n")!=V5.npos);
    FleetWheels Copy;
    assert(Copy.Restore(V5));
    for (int Id:{12,2,13,8,1,21,4,Kalina,7,10,11,14,15,16,PosadkaLineup::Tico,PosadkaLineup::Lanos,Niva,Matiz})
    {
        Init(Copy,Source,Id);
        const auto& B=Copy.Menu.Installed;
        if (Id==Matiz) assert(B==Turbo);
        else if (Id==Niva) assert(B.at("expedition")==1);
        else if (PosadkaLineup::SamaraKit(Id))
        {
            assert(B.at("fbumper")==int(Id==2) && B.at("rbumper")==2*int(Id==12) && B.at("grille")==int(Id==13));
        }
        else assert(!B.contains("fbumper") && !B.contains("rbumper") && !B.contains("grille"));
        Copy.Commit();
        assert(Copy.Encode()==V5);
    }

    C.Do(Action::Open,C.BodyKitSection());
    C.Do(Action::PickOption,2);
    const auto Old=C.Installed,Preview=C.Draft;
    const auto Bad=[&](const std::string& Data)
    {
        assert(!F.Restore(Data) && F.Encode()==V5);
        assert(C.Editing && C.Draft==Preview && C.Installed==Old);
    };
    Bad(Signed("P35WHEELS 5\n"+V4.substr(V4.find('\n')+1)));
    Bad(Signed("P35WHEELS 4\n"+V5.substr(V5.find('\n')+1)));
    Bad(Signed("P35WHEELS 6\n"+V5.substr(V5.find('\n')+1)));
    Bad(V5+"\n");
    for (std::size_t I=0;I<V5.size();++I)
    {
        auto Corrupt=V5;
        Corrupt[I]^=1;
        Bad(Corrupt);
        Bad(V5.substr(0,I));
    }
    const std::string Key="samara vaz2108 0 2 0";
    for (const char* Value:{"-1 2 0","0 3 0","0 2 3","01 2 0","0 2","0 2 0 1","0 0 0","0 2 4294967296"})
    {
        auto B=V5;
        B.replace(B.find(Key),Key.size(),std::string("samara vaz2108 ")+Value);
        Bad(Signed(B));
    }
    for (const std::string& Row:{Key+"\n"+Key,std::string("samara natasha 0 2 0"),std::string("samara klin 2 0 2")})
    {
        auto B=V5;
        B.replace(B.find(Key),Key.size(),Row);
        Bad(Signed(B));
    }
    for (int Cover:{-1,1,2,12,PosadkaLineup::Count})
        assert(!F.Init(Source,4,Centre(13,1),Centre(13,3),false,false,false,Cover));
    assert(!F.Init(Source,4,Centre(13,1),Centre(13,3),true,false,false,13));
    assert(!F.Init(Source,4,Centre(13,1),Centre(13,3),false,true,false,13));
    assert(C.Editing && C.Draft==Preview && C.Installed==Old && F.Encode()==V5);
    for (const auto& P:Parts) for (int BadValue:{-1,3})
    {
        C.Installed=Old;
        C.Installed.at("rims")=8;
        C.Installed.at(P.Id)=BadValue;
        F.Commit();
        assert(F.Encode()==V5);
    }
    C.Installed=Old;
    C.Installed.erase("grille");
    C.Installed["kit"]=2;
    F.Commit();
    assert(F.Encode()==V5);

    // Загрузка до и после Init, в том числе возврат к старому формату.
    assert(F.Restore(V5) && !C.Editing && C.Installed==Old && C.Draft==Old);
    for (int Id:{13,2,12})
    {
        Init(F,Source,Id);
        Select(F,"kit",0);
    }
    assert(F.Encode()==V4);
    // Ранние профили v5 не содержат строки 2114. Обвес на 2109
    // сохраняется при замене 2114 на внешнюю модель и обратно.
    Init(Copy,Source,3);
    assert(Copy.Restore(V5) && Copy.Encode()==V5);
    for (const auto& P:Parts) assert(Copy.Menu.Installed.at(P.Id)==0);
    Select(Copy,"kit",2);
    const auto Updated=Copy.Encode();
    assert(Updated.find("samara klin 1 0 0\nsamara torp 2 2 2\nsamara vaz2108")!=Updated.npos);
    Init(Copy,Source,3,false);
    assert(!Copy.Menu.HasBodyKit() && Copy.Restore(Updated));
    Copy.Commit();
    assert(Copy.Encode()==Updated);
    Init(Copy,Source,3);
    for (const auto& P:Parts) assert(Copy.Menu.Installed.at(P.Id)==2);
    Select(Copy,"kit",0);
    assert(Copy.Encode()==V5);
    // Один исходный кузов partner у 21099, 2110, 2111, 2112 и 2115, но отдельные
    // обвесы. Изменение 2115 не должно затереть решётку 21099.
    Init(Copy,Source,15);
    Select(Copy,"rbumper",2);
    Select(Copy,"grille",1);
    const auto SedanProfile=Copy.Encode();
    assert(SedanProfile.find("samara vaz21099 0 0 1\nsamara vaz2115 0 2 1\n")!=SedanProfile.npos);
    FleetWheels Reopen;
    assert(Reopen.Restore(SedanProfile));
    Init(Reopen,Source,13);
    assert(Reopen.Menu.Installed.at("rbumper")==0 && Reopen.Menu.Installed.at("grille")==1);
    Init(Reopen,Source,14);
    assert(Reopen.Menu.SamaraBody());
    for (const auto& P:Parts) assert(Reopen.Menu.Installed.at(P.Id)==0);
    Select(Reopen,"kit",2);
    Select(Reopen,"fbumper",1);
    const auto Three=Reopen.Encode();
    assert(Three.find("samara vaz2110 1 2 2\n")!=Three.npos && Reopen.Restore(Three));
    Init(Reopen,Source,16);
    for (const auto& P:Parts) assert(Reopen.Menu.Installed.at(P.Id)==0);
    Select(Reopen,"kit",1);
    Select(Reopen,"grille",2);
    const auto Four=Reopen.Encode();
    assert(Four.find("samara vaz2112 1 1 2\n")!=Four.npos && Reopen.Restore(Four));
    assert(Reopen.Menu.Installed.at("rbumper")==1 && Reopen.Menu.Installed.at("grille")==2);
    Select(Reopen,"kit",0);
    assert(Reopen.Encode()==Three);
    Init(Reopen,Source,14);
    assert(Reopen.Menu.Installed.at("fbumper")==1 && Reopen.Menu.Installed.at("grille")==2);
    Select(Reopen,"kit",0);
    assert(Reopen.Encode()==SedanProfile);
    Init(Reopen,Source,15);
    assert(Reopen.Menu.Installed.at("rbumper")==2 && Reopen.Menu.Installed.at("grille")==1);
    Select(Reopen,"kit",0);
    assert(Reopen.Encode()==V5);
    // У «Самары» может быть общий файл только с одной из двух машин.
    for (int Other:{Matiz,Niva})
    {
        FleetWheels Single;
        Init(Single,Source,Other);
        Select(Single,Other==Niva ? "expedition" : "kit",1);
        const auto Before=Single.Encode();
        Init(Single,Source,13);
        Select(Single,"kit",1);
        const auto Both=Single.Encode();
        Init(Single,Source,2);
        assert(Single.Restore(Both) && Single.Menu.Installed.at("grille")==0);
        Init(Single,Source,13);
        assert(Single.Menu.Installed.at("grille")==1);
        Select(Single,"kit",0);
        assert(Single.Encode()==Before);
    }
    for (const auto& Older:{V4,V3,V2})
    {
        assert(F.Restore(V5) && F.Restore(Older) && F.Encode()==Older);
        for (const auto& P:Parts) assert(C.Installed.at(P.Id)==0);
    }
    std::string V1="P35WHEELS 1\n";
    for (int I=1;I<=6;++I)
        V1+=std::string(PosadkaFleet::Cabin(I).Id)+" 0 1 2 0 0 0 0 3 4 5 0 0 0 0\n";
    assert(F.Restore(V5) && F.Restore(Signed(V1)));
    assert(C.Installed.at("rimLip.rear")==5 && F.Encode().starts_with("P35WHEELS 2\n"));
    for (const auto& P:Parts) assert(C.Installed.at(P.Id)==0);
    // Возврат к любой старой версии снимает фары и сохраняет другие опции.
    Init(F,Source,PosadkaLineup::Twelve);
    for (const auto& Older:{Signed(V1),V2,V3,V4,V5})
    {
        assert(F.Restore(Older) && C.Installed.at("headlights")==0);
        const auto Stable=F.Encode();
        Select(F,"headlights",2);
        const auto New=F.Encode();
        assert(New.starts_with("P35WHEELS 6\n") && F.Restore(New));
        assert(C.Installed.at("headlights")==2);
        Select(F,"headlights",0);
        assert(F.Encode()==Stable);
        assert(F.Restore(New));
    }
}

void CheckLights(const Catalog& Source)
{
    FleetWheels F;
    auto& C=F.Menu;
    Init(F,Source,PosadkaLineup::Ten);
    const auto Stock=F.Encode();
    C.Do(Action::Open,C.SectionOf("headlights"));
    C.Do(Action::PickOption,1);
    assert(C.Pending() && C.Visible().at("headlights")==1);
    C.Comparing=true;
    C.Do(Action::Apply);
    F.Commit();
    assert(C.Visible().at("headlights")==0 && F.Encode()==Stock);
    C.Close();
    Select(F,"headlights",1);
    const auto First=F.Encode();
    assert(First.starts_with("P35WHEELS 6\n") && First.find("samara ")==First.npos);
    Init(F,Source,PosadkaLineup::Twelve);
    assert(C.Installed.at("headlights")==0);
    Select(F,"headlights",2);
    const auto Both=F.Encode();
    const std::string Rows="headlights vaz2110 1\nheadlights vaz2112 2\n";
    const auto At=Both.find(Rows);
    assert(At!=Both.npos && F.Restore(Both));
    // Файлы v6 до появления 2111 не содержат строк универсала. При добавлении
    // новой машины остальные пары фар и прежний порядок строк сохраняются.
    Init(F,Source,PosadkaLineup::Eleven);
    assert(F.Restore(Both) && !C.Installed.at("headlights") && F.Encode()==Both);
    Select(F,"headlights",2);
    Select(F,"kit",1);
    const auto Three=F.Encode();
    assert(Three.find("samara vaz2111 1 1 1\nheadlights vaz2111 2\n"+Rows)!=Three.npos);
    assert(F.Restore(Three) && C.Installed.at("headlights")==2 && C.Installed.at("grille")==1);
    for (int Id:{PosadkaLineup::Ten,PosadkaLineup::Twelve})
    {
        Init(F,Source,Id);
        assert(C.Installed.at("headlights")==(Id==PosadkaLineup::Ten ? 1 : 2));
        assert(C.Installed.at("grille")==0);
    }
    Init(F,Source,PosadkaLineup::Eleven);
    Select(F,"kit",0);
    Select(F,"headlights",0);
    assert(F.Encode()==Both);
    Init(F,Source,PosadkaLineup::Twelve);
    for (int Kit:{1,2,0})
    {
        Select(F,"kit",Kit);
        assert(C.Installed.at("headlights")==2);
        assert(F.Restore(F.Encode()) && C.Installed.at("headlights")==2);
        for (const auto& P:Parts) assert(C.Installed.at(P.Id)==Kit);
    }
    assert(F.Encode()==Both);
    const auto Installed=C.Installed;
    for (int V:{-1,3})
    {
        C.Installed.at("headlights")=V;
        C.Installed.at("rims")=4;
        F.Commit();
        assert(F.Encode()==Both);
    }
    C.Installed.erase("headlights");
    C.Installed["unknown"]=2;
    F.Commit();
    assert(F.Encode()==Both);
    C.Installed=Installed;
    C.Do(Action::Open,C.SectionOf("headlights"));
    C.Do(Action::PickOption,1);
    const auto Preview=C.Draft;
    const auto Reject=[&](const std::string& Bytes)
    {
        assert(!F.Restore(Bytes) && F.Encode()==Both && C.Editing && C.Installed==Installed && C.Draft==Preview);
    };
    for (const char* Wrong:{"headlights vaz2112 -1","headlights vaz2110 0","headlights vaz2112 3",
        "headlights vaz2110 01","headlights vaz2112 2 1","headlights vaz2110 4294967296","headlights torp 1",
        "headlights vaz2110 1\nheadlights vaz2110 2","headlights vaz2112 2\nheadlights vaz2110 1",
        "headlights vaz2111 3","headlights vaz2110 1\nheadlights vaz2111 2","headlights granit 3",
        "headlights granit 1\nheadlights granit 2","headlights vaz2111 1\nheadlights granit 2"})
        Reject(Signed(Both.substr(0,At)+Wrong+"\n"));
    Reject(Signed("P35WHEELS 5\n"+Both.substr(Both.find('\n')+1)));
    Reject(Both.substr(0,At+Rows.size()-1));
    auto Damaged=Both;
    Damaged[At+Rows.size()-2]='1';
    Reject(Damaged);
    assert(F.Restore(Both) && C.Draft==Installed && !C.Editing);
    Select(F,"headlights",0);
    assert(F.Encode()==First);
    Init(F,Source,PosadkaLineup::Ten);
    assert(C.Installed.at("headlights")==1);
    Select(F,"headlights",0);
    assert(F.Encode()==Stock);
}

template<int Hatch>
void HatchProfile(const Catalog& Source)
{
    // Колёса хэтчбека и исходной модели занимают одну строку в разных файлах.
    // При смене кузова SelectCar читает отдельный профиль Tico или Lanos.
    static_assert(Hatch==Tico || Hatch==Lanos);
    constexpr int Base=Hatch==Tico ? 2 : 3;
    static_assert(PosadkaSamara::ProfileSlot(Hatch,PosadkaLineup::Cars[Hatch].Base)==Base);
    const std::string Model=Hatch==Tico ? "tico" : "lanos";
    const std::string Row=Hatch==Tico ? "klin" : "torp";
    FleetWheels F;
    Init(F,Source,Base);
    Select(F,"kit",1);
    Select(F,"rims",9);
    const auto Common=F.Encode();
    F={};
    Init(F,Source,Hatch,false);
    Select(F,"rims",4);
    F.Menu.WheelLacquer[2]={0x596173,{40,25,17}};
    F.Commit();
    const auto Old=F.Encode();
    assert(Old.starts_with("P35WHEELS 2\n") && Old.find(Row+" 4 ")!=Old.npos);
    Select(F,"headlights",1);
    Select(F,"kit",2);
    Select(F,"rbumper",1);
    const auto Edited=F.Encode();
    assert(Edited.find("samara "+Model+" 2 1 2\nheadlights "+Model+" 1\nend ")!=Edited.npos);
    for (int Id:{Base,Hatch,Base,Hatch})
    {
        F={};
        const auto& Data=Id==Base ? Common : Edited;
        assert(F.Restore(Data));
        Init(F,Source,Id);
        const auto& B=F.Menu.Installed;
        assert(B.at("rims")==(Id==Base ? 9 : 4) && B.at("grille")==(Id==Base ? 1 : 2));
        assert(B.at("rbumper")==1 && F.Menu.PairedHeadlights()==(Id==Hatch));
        if (Id==Hatch) assert(B.at("headlights")==1 && F.Menu.WheelLacquer[2].Tint==0x596173);
        F.Commit();
        assert(F.Encode()==Data);
    }
    Select(F,"kit",0);
    Select(F,"headlights",0);
    assert(F.Encode()==Old);
    // В общем профиле v7 строки разных кузовов также независимы.
    Init(F,Source,21);
    assert(F.Restore(Common));
    Select(F,"spoiler",1);
    const auto Before=F.Encode();
    Init(F,Source,Hatch);
    assert(F.Restore(Before) && !F.Menu.Installed.at("grille") && !F.Menu.Installed.at("headlights"));
    Select(F,"kit",2);
    Select(F,"headlights",2);
    const auto V7=F.Encode();
    assert(V7.starts_with("P35WHEELS 7\n"));
    assert(V7.find("samara "+Row+" 1 1 1\nsamara "+Model+" 2 2 2\nheadlights "+Model+" 2\nspoiler vaz2103 1\nend ")!=V7.npos);
    assert(F.Restore(V7));
    for (const auto& Bad:{"headlights "+Model+" 3","headlights "+Model+" 2\nheadlights "+Model+" 1","spoiler "+Model+" 2"})
        assert(!F.Restore(Signed(V7.substr(0,V7.find("headlights "))+Bad+"\n")) && F.Encode()==V7);
    Init(F,Source,Base);
    assert(!F.Menu.PairedHeadlights() && F.Menu.Installed.at("grille")==1);
    Init(F,Source,Hatch,false);
    assert(F.Menu.PairedHeadlights() && F.Menu.Installed.at("grille")==2 && F.Menu.Installed.at("headlights")==2);
    Select(F,"kit",0);
    Select(F,"headlights",0);
    assert(F.Encode()==Before);
}

void KalinaProfile(const Catalog& Source)
{
    // Пятая версия уже могла содержать колёса granit и обвесы
    // автомобилей из общего файла, включая «Торпеду» и «Клин».
    static_assert(PosadkaSamara::ProfileSlot(Kalina,PosadkaLineup::Cars[Kalina].Base)==5);
    FleetWheels F;
    Init(F,Source,2);
    Select(F,"kit",1);
    Init(F,Source,3);
    Select(F,"grille",2);
    Init(F,Source,Kalina);
    Select(F,"rims",4);
    F.Menu.WheelLacquer[0].Tint=0x223355;
    F.Commit();
    const auto Previous=F.Encode();
    assert(Previous.starts_with("P35WHEELS 5\n") && Previous.find("samara granit")==Previous.npos);
    assert(F.Restore(Previous) && !F.Menu.Installed.at("headlights"));
    Select(F,"headlights",2);
    Select(F,"kit",1);
    Select(F,"rbumper",2);
    const auto Updated=F.Encode();
    assert(Updated.starts_with("P35WHEELS 6\n"));
    assert(Updated.find("samara torp 0 0 2\nsamara granit 1 2 1\nheadlights granit 2\n")!=Updated.npos);
    FleetWheels Copy;
    assert(Copy.Restore(Updated));
    Init(Copy,Source,2);
    assert(Copy.Menu.Installed.at("rbumper")==1);
    Init(Copy,Source,3);
    assert(Copy.Menu.Installed.at("grille")==2);
    // На подменном кузове нет штатных привязок. Подтверждение колёс
    // не должно потерять ранее установленные кузовные детали и фары.
    Init(Copy,Source,Kalina,false);
    assert(!Copy.Menu.HasBodyKit() && !Copy.Menu.PairedHeadlights());
    assert(!Copy.Menu.Find("headlights") && Copy.Menu.Installed.at("rims")==4);
    Copy.Commit();
    assert(Copy.Encode()==Updated);
    Init(Copy,Source,Kalina);
    assert(Copy.Menu.Installed==F.Menu.Installed && Copy.Menu.WheelLacquer==F.Menu.WheelLacquer);
    Select(Copy,"kit",0);
    assert(Copy.Menu.Installed.at("headlights")==2);
    Select(Copy,"headlights",0);
    assert(Copy.Encode()==Previous);
}

void PrioraProfile(const Catalog& Source)
{
    // В старом v7 колёса partner уже были настроены, но у кузова ещё
    // не было собственных строк обвеса, оптики и спойлера.
    static_assert(PosadkaSamara::ProfileSlot(Priora,PosadkaLineup::Cars[Priora].Base)==4);
    FleetWheels F;
    Init(F,Source,PosadkaLineup::Ten);
    Select(F,"kit",2);
    Select(F,"headlights",1);
    Select(F,"spoiler",2);
    Select(F,"rims",3);
    const auto Previous=F.Encode();
    assert(Previous.starts_with("P35WHEELS 7\n") && Previous.find("partner 3 ")!=Previous.npos);
    Init(F,Source,Priora);
    assert(F.Restore(Previous) && F.Menu.Installed.at("rims")==3);
    for (auto Id:{"fbumper","rbumper","grille","headlights","spoiler"}) assert(!F.Menu.Installed.at(Id));
    Select(F,"kit",1);
    Select(F,"grille",2);
    Select(F,"headlights",2);
    Select(F,"spoiler",1);
    const auto Both=F.Encode();
    assert(Both.find("samara partner 1 1 2\nsamara vaz2110 2 2 2\n")!=Both.npos);
    assert(Both.find("headlights partner 2\nheadlights vaz2110 1\n")!=Both.npos);
    assert(Both.find("spoiler partner 1\nspoiler vaz2110 2\n")!=Both.npos);
    FleetWheels Loaded;
    assert(Loaded.Restore(Both));
    Init(Loaded,Source,Priora,false);
    auto& C=Loaded.Menu;
    assert(!C.HasBodyKit() && C.Installed.size()==14 && C.Installed.at("rims")==3);
    for (auto Id:{"kit","fbumper","rbumper","grille","headlights","spoiler"})
        assert(!C.Find(Id) && !C.Installed.contains(Id));
    Loaded.Commit();
    assert(Loaded.Encode()==Both);
    Select(Loaded,"rims",9);
    const auto Updated=Loaded.Encode();
    assert(Updated!=Both && Loaded.Restore(Updated) && C.Installed.at("rims")==9);
    Init(Loaded,Source,Priora);
    assert(C.Installed.at("grille")==2 && C.Installed.at("headlights")==2 && C.Installed.at("spoiler")==1);
    Select(Loaded,"rims",3);
    assert(Loaded.Encode()==Both);
    Select(Loaded,"kit",0);
    Select(Loaded,"headlights",0);
    Select(Loaded,"spoiler",0);
    assert(Loaded.Encode()==Previous);
}

template<int Id>
void OldTorp(const Catalog& Source)
{
    constexpr int Slot=PosadkaSamara::ProfileSlot(Id,PosadkaLineup::Cars[Id].Base);
    static_assert(Slot==3 && PosadkaLineup::Cars[Id].Base==4);
    // До смены базы в собственном файле 2111 или 2112 уже была строка torp.
    // Основной парк (включая 2114) хранится в другом файле.
    FleetWheels Old,Main;
    Init(Old,Source,3);
    Init(Main,Source,3);
    Select(Main,"rims",4);
    const auto MainBytes=Main.Encode();
    Select(Old,"rims",9);
    Old.Menu.WheelLacquer[2]={0x603348,{77,21,39}};
    Old.Commit();
    const auto Before=Old.Encode();
    FleetWheels Hatch;
    assert(Hatch.Restore(Before));
    Init(Hatch,Source,Id);
    assert(Hatch.Menu.Installed.at("rims")==9 && Hatch.Menu.WheelLacquer==Old.Menu.WheelLacquer);
    Hatch.Commit();
    assert(Hatch.Encode()==Before);
    Select(Hatch,"rims",7);
    Select(Hatch,"kit",2);
    const auto After=Hatch.Encode();
    const char* Kit=Id==PosadkaLineup::Eleven ? "samara vaz2111 2 2 2\n" : "samara vaz2112 2 2 2\n";
    assert(After.find("torp 7 ")!=After.npos && After.find(Kit)!=After.npos);
    assert(Hatch.Restore(Before) && Hatch.Menu.Installed.at("rims")==9);
    assert(Hatch.Restore(After) && Hatch.Menu.Installed.at("rims")==7);
    assert(Main.Restore(MainBytes) && Main.Menu.Installed.at("rims")==4 && Main.Menu.Installed.at("grille")==0);

    PosadkaLacquer::FleetPaint Paint,Copy;
    Paint.Saved[3]={0x895511,{45,12,50}};
    Paint.Saved[4]={0x121533,{70,18,20}};
    assert(Copy.Restore(Paint.Encode()) && Copy.Saved[Slot]==Paint.Saved[3]);
    Copy.Saved[Slot].Tint=0x124578;
    assert(Copy.Restore(Copy.Encode()) && Copy.Saved[3].Tint==0x124578 && Copy.Saved[4]==Paint.Saved[4]);
}

void Replacement(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source,2);
    auto& C=F.Menu;
    Select(F,"kit",2);
    const auto Saved=F.Encode();
    Init(F,Source,2,false);
    assert(!C.HasBodyKit() && !C.Find("kit") && C.Installed.size()==14);
    assert(C.FactoryTint==0xb7bbbc && F.Original(0) && F.Original(1));
    for (int K=0;K<4;++K)
        assert(F.Mesh(*C.Find("rims"),K)==PosadkaFactory::Samara(K,2));
    F.Commit();
    assert(F.Encode()==Saved && F.Restore(Saved));
    for (const auto& P:Parts) assert(!C.Find(P.Id) && !C.Installed.contains(P.Id));
    C.Do(Action::OpenWheels);
    C.Do(Action::Front);
    Select(F,"rims",4);
    C.WheelLacquer[1].Tint=0x442233;
    F.Commit();
    const auto Changed=F.Encode();
    assert(Changed!=Saved && Changed.find("samara klin 2 2 2\n")!=Changed.npos);
    FleetWheels Copy;
    assert(Copy.Restore(Changed));
    Init(Copy,Source,2,false);
    assert(Copy.Menu.Installed==C.Installed && Copy.Menu.WheelLacquer==C.WheelLacquer);
    Init(Copy,Source,2);
    for (const auto& P:Parts) assert(Copy.Menu.Installed.at(P.Id)==2);
    assert(Copy.Menu.Installed.at("rims")==4 && Copy.Menu.Installed.at("rims.rear")==0);
    assert(Copy.Menu.WheelLacquer==C.WheelLacquer);
    for (int Id:{7,10,11,12,13,14,15,16,21,Tico,Lanos})
    {
        Init(Copy,Source,Id,false);
        Select(Copy,"kit",1);
        Init(Copy,Source,Id);
        for (const auto& P:Parts) assert(Copy.Menu.Installed.at(P.Id)==1);
    }
}

void ImportedShell(const Catalog& Source)
{
    // У внешней 2114 или 2170 свои панели и цельные колёса. Проверяем
    // обе стороны перехода с и без восстановленного заводского тюнинга.
    for (int Id:{PosadkaLineup::Torp,PosadkaLineup::Priora})
    {
        FleetWheels F;
        Init(F,Source,Id);
        auto& C=F.Menu;
        Select(F,"kit",1);
        assert(PosadkaSamara::HasFog(Id,C.Installed.at("fbumper")));
        if (C.PairedHeadlights()) Select(F,"headlights",2);
        if (C.SedanSpoiler()) Select(F,"spoiler",1);
        const auto Before=C.Installed;
        const auto Bytes=F.Encode();
        const std::string Title=PosadkaLineup::Cars[Id].Name;
        assert(Title==(Id==Priora ? "ТАЗ 2170 «Приора»" : "ТАЗ 2114 «Торпеда»"));
        assert(!PosadkaLineup::SamaraKit(Id,false) && !FleetWheels::BodyIndex(Id,true));
        assert(F.Init(Source,Id,Centre(Id,1),Centre(Id,3),true,false,false,FleetWheels::BodyIndex(Id,true),false));
        assert(!C.FactoryHubs && !C.HasBodyKit() && !C.PairedHeadlights() && !C.SedanSpoiler());
        assert(F.Restore(Bytes));
        for (auto Slot:{"kit","fbumper","rbumper","grille","headlights","spoiler"})
            assert(!C.Find(Slot) && !C.Installed.contains(Slot));
        for (int K=0;K<4;++K)
            for (auto Name:{"disc","tyre","caliper","rims"}) assert(F.Mesh(*C.Find(Name),K).empty());
        F.Commit();
        assert(F.Encode()==Bytes);
        Init(F,Source,Id);
        assert(C.SamaraBody() && C.FactoryHubs && C.Installed==Before && F.Encode()==Bytes);
    }
}

void Maximum(const Catalog& Source)
{
    FleetWheels F;
    for (int Id=1;Id<=6;++Id)
    {
        Init(F,Source,Id);
        auto& C=F.Menu;
        for (auto& [Name,Value]:C.Installed)
            Value=int(C.Find(Name.substr(0,Name.find('.')))->Options.size())-1;
        C.WheelLacquer.fill({0xffffff,{100,100,100}});
        F.Commit();
    }
    Init(F,Source,Niva);
    Select(F,"expedition",1);
    Init(F,Source,Matiz);
    for (const auto& P:PosadkaMatiz::Parts) Select(F,P.Id,P.Count-1);
    for (int Id:Bodies)
    {
        Init(F,Source,Id);
        Select(F,"kit",2);
        if (PosadkaSamara::Paired(Id)) Select(F,"headlights",2);
        if (PosadkaSamara::HasSpoiler(Id)) Select(F,"spoiler",2);
    }
    const auto Profile=F.Encode();
    assert(Profile.starts_with("P35WHEELS 7\n"));
    FleetWheels Copy;
    assert(Profile.size()>1490 && Profile.size()<=FleetWheels::MaxBytes);
    assert(Copy.Restore(Profile) && Copy.Encode()==Profile);
    assert(!Copy.Restore(std::string(FleetWheels::MaxBytes+1,'x')) && Copy.Encode()==Profile);
    std::cout<<"v1-v7, max profile "<<Profile.size()<<" bytes\n";
}
}

int main()
{
    PosadkaStickers::Editor Stamps;
    const auto Source=PosadkaFixture::Read(Stamps);
    int Count=0;
    for (int Id:Bodies) Count+=CheckShop(Source,Id);
    assert(Count==2214);
    std::cout<<"Samara style: "<<Count<<" combinations, ";
    CheckProfiles(Source);
    CheckLights(Source);
    HatchProfile<Tico>(Source);
    HatchProfile<Lanos>(Source);
    KalinaProfile(Source);
    PrioraProfile(Source);
    OldTorp<PosadkaLineup::Eleven>(Source);
    OldTorp<PosadkaLineup::Twelve>(Source);
    Replacement(Source);
    ImportedShell(Source);
    Maximum(Source);
}
