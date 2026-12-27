// node tools/test/unreal-style.mjs ./ShopSave unreal/Content/PosadkaData --layers
#include "../Source/Posadka35/PosadkaShopSave.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>

using PosadkaShop::Account;
using PosadkaShop::Encode;
using PosadkaShop::Restore;
using PosadkaStickers::Editor;
using PosadkaStyle::Catalog;

static constexpr int Start=50000;

static void Amounts()
{
    int Out=-1;
    for (int N:{1,9,1250,50000,9999999})
        assert(PosadkaShop::ParseBudget(std::to_string(N),Out) && Out==N);
    Out=183;
    for (auto S:{"","0","00","01","-2","+1","1.0","1e2","124р"," 1","1 ","12\t","1\n","1 2",
                 "1,000","-Budget=10","١٢","10000000","4294967297","18446744073709551617"})
        assert(!PosadkaShop::ParseBudget(S,Out) && Out==183);
    assert(!PosadkaShop::ParseBudget(std::string_view("1\0",2),Out) && Out==183);
}

static PosadkaInk::Layer Letter()
{
    PosadkaInk::Layer L;
    L.Stamp=-1;
    L.Zone=6;
    L.Lettering=true;
    L.Text="Харовск — №35";
    L.Font=4;
    L.Hidden=true;
    L.Color=0xc532a8;
    return L;
}

// Пересчитываем контрольную сумму для проверки содержимого независимо от порчи байтов.
static std::string With(std::string Text,std::string_view Before,std::string_view After)
{
    const auto I=Text.find(Before);
    assert(I!=Text.npos && I<Text.rfind("\nprofile "));
    Text.replace(I,Before.size(),After);
    Text.resize(Text.rfind("\nprofile ")+1);
    return Text+"profile "+std::to_string(PosadkaGarageSave::Detail::Checksum(Text))+"\n";
}

static void Empty(Catalog C,Editor E)
{
    Account A{Start,{}};
    const auto Stock=Encode(Start,A,C,E);
    assert(!Stock.empty());
    C.Ride.Value={95,1,4,9,0,5};
    C.Installed["wrap.front"]=2;
    C.Installed["wrapOpacity"]=37;
    E.Installed={Letter()};
    const auto Changed=Encode(Start,A,C,E);
    assert(!Changed.empty() && Changed!=Stock);
    assert(Restore(Stock,Start,A,C,E));
    assert(C.Ride==PosadkaStance::Setup{} && C.Installed.at("wrap.front")==0 && E.Installed.empty());
    assert(Restore(Changed,Start,A,C,E));
    assert(C.Ride.Value[0]==95 && C.Installed.at("wrap.front")==2 &&
           C.Installed.at("wrapOpacity")==37 && E.Installed.front()==Letter());
    assert(A.Owned.empty() && A.Cash==Start);
    for (int N:{0,-1,10000000}) assert(Encode(N,{0,{}},C,E).empty());
    assert(Encode(Start,{-1,{}},C,E).empty());
    assert(Encode(Start,{Start+1,{}},C,E).empty());
    for (int N:{1,9999999})
    {
        const auto Save=Encode(N,{0,{}},C,E);
        assert(!Save.empty() && Restore(Save,N,A,C,E) && A.Cash==0 && A.Owned.empty());
    }
    for (const auto& Key:{"kit","rims.rear","rimFace","rimLip","rimSize","color","finish","wrap",
                          "wrap.front","wrapOpacity","perf.none","hood\ninvalid","unknown",""})
        assert(Encode(Start,{0,{{Key,1}}},C,E).empty());
    for (int N:{-1,0,10000000})
        assert(Encode(Start,{0,{{"hood",N}}},C,E).empty());
    assert(Encode(Start,{0,{{"perf.boost",4}}},C,E).empty());
}

static void Paid(Catalog C,Editor E)
{
    const Account Buyer{12500,{{"hood",1},{"hood",4},{"perf.boost",2},{"rims",1},{"rims",2}}};
    C.Installed["hood"]=1;
    C.Installed["rims"]=1;
    C.Installed["rims.rear"]=2;
    C.Installed["rimFace.rear"]=2;
    C.Performance.Level[4]=2;
    C.Performance.Tune[0]=-4;
    C.Ride.Value[0]=110;
    PosadkaInk::Layer Sticker;
    Sticker.Lettering=E.Stamps.front().Lettering;
    E.Installed={Sticker,Letter()};
    const auto Save=Encode(Start,Buyer,C,E);
    assert(!Save.empty());
    const auto Ordinary=PosadkaGarageSave::Encode(C,E);
    assert(!Ordinary.empty() && Save.find(Ordinary)!=Save.npos);
    assert(!PosadkaGarageSave::Restore(Save,C,E));

    // Примерки и кнопка сравнения не меняют файл и не требуют оплаты.
    C.Focus(C.SectionOf("hood"));
    C.Pick(3);
    C.BeforePreset=C.Installed;
    E.Open();
    E.Add(0);
    assert(C.Pending() && E.CanUndo() && E.Visible()!=E.Installed && Encode(Start,Buyer,C,E)==Save);
    for (const auto& Part:Buyer.Owned)
    {
        Account Missing=Buyer;
        Missing.Owned.erase(Part);
        const bool Spare=Part.first=="hood" && Part.second==4;
        assert(!Encode(Start,Missing,C,E).empty()==Spare);
    }

    // Даже на самом позднем отказе оставляем деньги, настройку автомобиля,
    // активную примерку и отмену наклейки нетронутыми.
    Account Wallet{42,{{"mirror",2}}};
    const auto Before=Wallet;
    C.Ride.Value[0]=130;
    C.Performance.Level[4]=0;
    C.Installed["hood"]=0;
    E.Installed.pop_back();
    const auto Draft=C.Draft, Installed=C.Installed, Preset=C.BeforePreset;
    const auto Layers=E.Installed, Preview=E.Visible();
    const auto Reject=[&](std::string_view Text,int Budget=Start)
    {
        assert(!Restore(Text,Budget,Wallet,C,E));
        assert(Wallet==Before && C.Editing && C.Installed==Installed && C.Draft==Draft &&
               C.BeforePreset==Preset && C.Ride.Value[0]==130 && C.Performance.Level[4]==0);
        assert(E.Active && E.CanUndo() && E.Installed==Layers && E.Visible()==Preview);
    };
    Reject(Ordinary);
    Reject(Save,Start+1);
    Reject(Save,0);
    Reject(Save+"x");
    Reject(Save+"\n");
    Reject(std::string(PosadkaShop::MaxBytes+1,'0'));
    for (std::size_t I=0;I<Save.size();++I)
    {
        Reject(std::string_view(Save).substr(0,I));
        auto Broken=Save;
        Broken[I]^=1;
        Reject(Broken);
    }
    Reject(With(Save,"P35SHOP 1","P35SHOP 2"));
    Reject(With(Save,"50000","40000"));
    Reject(With(Save,"12500","50001"));
    Reject(With(Save,"12500","-1"));
    Reject(With(Save,"12500","012500"));
    Reject(With(Save,"12500 5 ","12500 0 "));
    Reject(With(Save,"12500 5 ","12500 18446744073709551615 "));
    Reject(With(Save,"hood 4\n","hood 1\n")); // повтор
    Reject(With(Save,"hood 1\nhood 4\n","hood 4\nhood 1\n"));
    Reject(With(Save,"hood 4\n","hood 7\n"));
    Reject(With(Save,"hood 4\n","kit 1\n"));
    Reject(With(Save,"hood 1\n","hood 2\n")); // установленное не куплено
    Reject(With(Save,"rims 2\n","rims 3\n"));
    Reject(With(Save,"perf.boost 2\n","perf.boost 3\n"));
    Reject(With(Save,"P35GARAGE 4","P35GARAGE 3"));
    Reject(With(Save,"wrapOpacity 100","wrapOpacity 101"));
    assert(Restore(Save,Start,Wallet,C,E));
    assert(Wallet==Buyer && !C.Editing && !C.Pending() && C.BeforePreset.empty());
    assert(!E.Active && !E.CanUndo() && E.Installed.size()==2 && E.Installed.back()==Letter());
    assert(C.Installed.at("rims.rear")==2 && C.Performance.Level[4]==2 && C.Performance.Tune[0]==-4);
    assert(Encode(Start,Wallet,C,E)==Save);
    std::cout<<"Paid profile: "<<Save.size()<<" bytes, all truncations and single-byte changes rejected\n";
}

static void Purchase(Catalog C,Editor E)
{
    Account A{Start,{}};
    C.Focus(C.SectionOf("kit"));
    C.Pick(1);
    const auto Kit=PosadkaShop::Style(A,C);
    assert(!Kit.Parts.empty() && PosadkaShop::Pay(A,Kit));
    C.Do(PosadkaStyle::Action::Apply);
    C.Close();
    auto Motor=C.Performance;
    Motor.Level.fill(1);
    const auto Bundle=PosadkaShop::Motor(A,C.Performance,Motor,1);
    assert(Bundle.Discount>0 && PosadkaShop::Pay(A,Bundle));
    C.Performance=Motor;
    assert(PosadkaShop::Pay(A,PosadkaShop::Film()));
    E.Installed.push_back(Letter());
    const auto Data=Encode(Start,A,C,E);
    assert(!Data.empty());
    const auto Total=A;
    C.Focus(C.SectionOf("kit"));
    C.Pick(0);
    C.Do(PosadkaStyle::Action::Apply);
    C.Performance={};
    A={};
    E.Installed.clear();
    assert(Restore(Data,Start,A,C,E) && A==Total);
    assert(E.Installed.size()==1 && C.Performance==Motor);
    assert(PosadkaStyle::Matches(C.Installed,C.Find("kit")->Options[1].Kit));
}

static void Full(Catalog C,Editor E)
{
    Account All;
    for (const auto& Slot:C.Slots)
        for (int I=1;I<int(Slot.Options.size());++I)
            if (PosadkaShop::ValidOwned(C,Slot.Id,I)) All.Owned.emplace(Slot.Id,I);
    for (const auto& Part:PosadkaPerf::Parts)
        for (int Level=1;Level<=3;++Level)
            All.Owned.emplace(std::string("perf.")+Part.Id,Level);
    C.Performance.Level.fill(3);
    auto L=Letter();
    L.Text="№№№№№№№№№№№№№№№№№№";
    E.Installed.assign(Editor::Limit,L);
    const auto Save=Encode(9999999,All,C,E);
    assert(!Save.empty() && Save.size()<=PosadkaShop::MaxBytes);
    E.Installed.push_back(L);
    assert(Encode(9999999,All,C,E).empty());
    E.Installed.clear();
    C.Performance={};
    Account Loaded;
    assert(Restore(Save,9999999,Loaded,C,E));
    assert(Loaded==All && E.Installed.size()==Editor::Limit && C.Performance.Level[18]==3);
    assert(Encode(9999999,Loaded,C,E)==Save);
    std::cout<<"Full inventory: "<<All.Owned.size()<<" parts, "<<E.Installed.size()<<" layers, "
             <<Save.size()<<" bytes\n";
}

int main()
{
    static_assert(PosadkaShop::MaxBytes>PosadkaGarageSave::MaxBytes);
    Amounts();
    Editor E;
    const auto C=PosadkaFixture::Read(E);
    if (E.Stamps.empty()) E.Stamps.push_back({"sketch","Эскиз","Знаки",false,.4,.2});
    assert(E.Init());
    Empty(C,E);
    Paid(C,E);
    Purchase(C,E);
    Full(C,E);
}
