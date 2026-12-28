// node tools/test/unreal-style.mjs ./RearWingSave
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaStyle;
constexpr int Priora=PosadkaLineup::Priora,Kalina=PosadkaLineup::Kalina,Ten=PosadkaLineup::Ten;
constexpr int Matiz=PosadkaLineup::Matiz,Niva=PosadkaNiva::Model;
constexpr int Sedans[]={1,Priora,Kalina,10,11,13,21,Ten};
static_assert(PosadkaSamara::Parts.size()==3 && PosadkaSamara::RearWing.Count==3);

void Init(FleetWheels& Garage,const Catalog& Source,int Id,bool Factory=true)
{
    const auto Centre=[&](int I)
    {
        if (PosadkaLineup::ClassicStyle(Id))
            return I<2 ? PosadkaOrbit::Vec{.691510737,.280800008,1.27} :
                         PosadkaOrbit::Vec{.692722920,.280800008,-1.15};
        const auto P=PosadkaLineup::Hub(I,Id);
        return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
    };
    assert(Garage.Init(Source,PosadkaLineup::Cars[Id].Base,Centre(1),Centre(3),false,
                       Id==Matiz,Id==Niva,FleetWheels::BodyIndex(Id),Factory));
}

void Set(FleetWheels& Garage,const char* Name,int Value)
{
    auto& C=Garage.Menu;
    assert(C.SectionOf(Name)>=0);
    C.Do(Action::Open,C.SectionOf(Name));
    C.Do(Action::PickOption,Value);
    C.Do(Action::Apply);
    Garage.Commit();
    C.Close();
}

std::string Signed(const std::string& Data)
{
    return Data+"end "+std::to_string(PosadkaGarageSave::Detail::Checksum(Data))+"\n";
}

void Versions(const Catalog& Source)
{
    std::string Legacy="P35WHEELS 1\n";
    for (int I=1;I<=6;++I)
        Legacy+=std::string(PosadkaFleet::Cabin(I).Id)+" 0 1 2 0 0 0 0 3 4 5 0 0 0 0\n";
    FleetWheels F;
    const auto V2=F.Encode();
    // Такое же имя у детали Matiz. Её четвёртый вариант хранится в m150.
    Init(F,Source,Matiz);
    Set(F,"spoiler",3);
    const auto V3=F.Encode();
    Init(F,Source,Niva);
    Set(F,"expedition",1);
    const auto V4=F.Encode();
    Init(F,Source,Ten);
    Set(F,"kit",1);
    const auto V5=F.Encode();
    Set(F,"headlights",2);
    const auto V6=F.Encode();
    int Version=0;
    for (const auto& Bytes:{Signed(Legacy),V2,V3,V4,V5,V6})
    {
        ++Version;
        assert(Bytes.starts_with("P35WHEELS "+std::to_string(Version)+"\n"));
        for (int Id:Sedans)
        {
            Init(F,Source,Id);
            Set(F,"spoiler",2);
            assert(F.Encode().starts_with("P35WHEELS 7\n"));
            assert(F.Restore(Bytes) && !F.Menu.Installed.at("spoiler"));
            if (Version==1) assert(F.Menu.Installed.at("rimLip.rear")==5);
            else assert(F.Encode()==Bytes);
        }
    }
    Set(F,"spoiler",2);
    Init(F,Source,13);
    Set(F,"spoiler",1);
    Init(F,Source,Kalina);
    Set(F,"spoiler",2);
    const auto Previous=F.Encode();
    Init(F,Source,Priora);
    Set(F,"spoiler",2);
    assert(F.Restore(Previous) && F.Menu.Installed.at("spoiler")==0 && F.Encode()==Previous);
    Set(F,"spoiler",2);
    const auto Prior=F.Encode();
    assert(Prior.find("headlights vaz2110 2\nspoiler partner 2\nspoiler granit 2\nspoiler vaz21099 1\nspoiler vaz2110 2\nend ")!=Prior.npos);
    for (int Id:{10,11})
    {
        Init(F,Source,Id);
        assert(!F.Menu.Installed.at("spoiler"));
        Set(F,"spoiler",Id-9);
        assert(F.Restore(Prior) && !F.Menu.Installed.at("spoiler") && F.Encode()==Prior);
    }
    Set(F,"spoiler",2);
    Init(F,Source,10);
    Set(F,"spoiler",1);
    const auto BeforeSix=F.Encode();
    Init(F,Source,1);
    assert(!F.Menu.Installed.at("spoiler"));
    Set(F,"spoiler",2);
    assert(F.Restore(BeforeSix) && !F.Menu.Installed.at("spoiler") && F.Encode()==BeforeSix);
    Set(F,"spoiler",2);
    const auto BeforeThree=F.Encode();
    Init(F,Source,21);
    assert(!F.Menu.Installed.at("spoiler"));
    Set(F,"spoiler",2);
    assert(F.Restore(BeforeThree) && !F.Menu.Installed.at("spoiler") && F.Encode()==BeforeThree);
    Set(F,"spoiler",2);
    const auto V7=F.Encode();
    assert(V7.find("spoiler vaz2110 2\nspoiler vaz2103 2\nend ")!=V7.npos);
    assert(V7.find("spoiler klassik 2\nspoiler partner 2\n")!=V7.npos);
    assert(V7.find("spoiler granit 2\nspoiler vaz2105 1\nspoiler vaz2107 2\nspoiler vaz21099 1\n")!=V7.npos);
    FleetWheels Loaded;
    assert(Loaded.Restore(V7));
    Init(Loaded,Source,Matiz);
    assert(Loaded.Menu.Installed.at("spoiler")==3);
    Init(Loaded,Source,1,false);
    assert(!Loaded.Menu.HasBodyKit() && !Loaded.Menu.Find("spoiler"));
    Loaded.Commit();
    assert(Loaded.Encode()==V7);
    Init(Loaded,Source,Kalina,false);
    assert(!Loaded.Menu.Find("spoiler"));
    Loaded.Commit();
    assert(Loaded.Encode()==V7);
    for (int Id:Sedans)
    {
        Init(Loaded,Source,Id);
        const int Expected=Id==13 || Id==10 ? 1 : 2;
        assert(Loaded.Menu.Installed.at("spoiler")==Expected);
        Set(Loaded,"kit",2);
        assert(Loaded.Menu.Installed.at("spoiler")==Expected);
        if (Id==Ten) assert(Loaded.Menu.Installed.at("headlights")==2);
        Set(Loaded,"kit",Id==Ten ? 1 : 0);
        Set(Loaded,"spoiler",0);
    }
    assert(Loaded.Encode()==V6);
}

void Validate(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source,13);
    const auto Stock=F.Encode();
    auto& C=F.Menu;
    C.Do(Action::Open,C.SectionOf("spoiler"));
    C.Do(Action::PickOption,1);
    assert(C.Pending() && C.Visible().at("spoiler")==1);
    F.Commit();
    assert(F.Encode()==Stock);
    C.Do(Action::Apply);
    F.Commit();
    const auto Saved=F.Encode();
    const auto At=Saved.find("spoiler vaz21099 1\n");
    assert(At!=Saved.npos && Saved.find("samara ")==Saved.npos && Saved.find("headlights ")==Saved.npos);
    const auto Before=C.Installed;
    for (int Invalid:{-1,3})
    {
        C.Installed.at("spoiler")=Invalid;
        C.Installed.at("rims")=4;
        F.Commit();
        assert(F.Encode()==Saved);
    }
    C.Installed.erase("spoiler");
    C.Installed["unknown"]=1;
    F.Commit();
    assert(F.Encode()==Saved);
    C.Installed=Before;
    C.Do(Action::Open,C.SectionOf("spoiler"));
    C.Do(Action::PickOption,2);
    const auto Preview=C.Draft;
    const auto Reject=[&](const std::string& Data)
    {
        assert(!F.Restore(Data) && F.Encode()==Saved);
        assert(C.Editing && C.Draft==Preview && C.Installed==Before);
    };
    const auto Truncated=Saved.substr(0,At);
    Reject(Signed(Truncated));
    for (const char* Row:{"spoiler vaz21099 -1","spoiler vaz21099 0","spoiler vaz21099 3",
        "spoiler vaz21099 01","spoiler vaz21099 2 0","spoiler vaz21099 4294967296","spoiler vaz2112 1",
        "spoiler matiz 2","spoiler partner 3","spoiler partner 1\nspoiler partner 1","spoiler granit 1\nspoiler granit 2",
        "spoiler vaz2103 3","spoiler vaz2103 2\nspoiler vaz2103 1","spoiler lanos 1",
        "spoiler vaz2105 3","spoiler vaz2107 2\nspoiler vaz2105 1","spoiler vaz2107 1\nspoiler vaz2107 1",
        "spoiler vaz2110 1\nspoiler vaz21099 2","spoiler granit 2\nheadlights granit 2"})
        Reject(Signed(Truncated+Row+"\n"));
    auto WrongVersion=Saved.substr(0,Saved.rfind("end "));
    WrongVersion[WrongVersion.find('7')]='6';
    Reject(Signed(WrongVersion));
    auto Corrupt=Saved;
    Corrupt[Corrupt.find(" 1\n",At)+1]='2';
    Reject(Corrupt);
    Reject(Saved.substr(0,Saved.size()-1));
    assert(F.Restore(Saved) && !C.Editing && C.Draft==Before && C.Installed==Before);
    Set(F,"spoiler",0);
    assert(F.Encode()==Stock);
}

void Capacity(const Catalog& Source)
{
    FleetWheels F;
    for (int Id:{1,2,3,4,5,6,Niva,Matiz,7,10,11,12,13,14,15,16,21,22,23})
    {
        Init(F,Source,Id);
        auto& C=F.Menu;
        for (auto& [Key,Value]:C.Installed)
            Value=int(C.Find(Key.substr(0,Key.find('.')))->Options.size())-1;
        C.WheelLacquer.fill({0xffffff,{100,100,100}});
        F.Commit();
    }
    const auto Max=F.Encode();
    assert(Max.starts_with("P35WHEELS 7\n") && Max.size()>1490 && Max.size()<=FleetWheels::MaxBytes);
    assert(Max.find("samara tico 2 2 2\n")!=Max.npos && Max.find("headlights tico 2\n")!=Max.npos);
    assert(Max.find("spoiler tico")==Max.npos && Max.find("spoiler lanos")==Max.npos);
    assert(Max.find("samara lanos 2 2 2\n")!=Max.npos && Max.find("headlights lanos 2\n")!=Max.npos);
    FleetWheels Copy;
    assert(Copy.Restore(Max) && Copy.Encode()==Max);
    std::cout<<"RearWingSave: v1-v7, independent sedans, full profile "<<Max.size()<<" bytes\n";
}
}

int main()
{
    PosadkaStickers::Editor Stamps;
    const auto Source=PosadkaFixture::Read(Stamps);
    Versions(Source);
    Validate(Source);
    Capacity(Source);
}
