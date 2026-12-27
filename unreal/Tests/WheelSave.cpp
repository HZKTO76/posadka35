// node tools/test/unreal-style.mjs ./WheelSave unreal/Content/PosadkaData --layers
#include "../Source/Posadka35/PosadkaShopSave.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>

using PosadkaGarageSave::Encode;
using PosadkaGarageSave::Restore;
using PosadkaLacquer::Mix;
using PosadkaStickers::Editor;
using PosadkaStyle::Catalog;
using Paint=std::array<Mix,4>;

constexpr Paint Four{Mix{0}, Mix{-1,{0,20,100}}, Mix{0xffffff,{50,60,70}}, Mix{123456,{15,75,90}}};

static PosadkaInk::Layer Letter()
{
    PosadkaInk::Layer L;
    L.Stamp=-1;
    L.Text="Харовск №35";
    L.Lettering=true;
    L.W=.5;
    L.H=.125;
    L.Font=2;
    return L;
}

static void Legacy(Catalog C,Editor E)
{
    // Эталоны до v6. У старой сборки не должно остаться краски колёс от предыдущей.
    constexpr unsigned Sums[]{3174072990u,943378338u,3612435448u,1197190520u,255944353u};
    for (int Version=1; Version<=5; ++Version)
    {
        if (Version==2) C.Ride.Value[0]=92;
        if (Version==3) C.Performance.Level[4]=2;
        if (Version==4) E.Installed.push_back(Letter());
        if (Version==5) C.Lacquer={0x001203,{7,78,90}};
        const auto Before=Encode(C,E);
        assert(Before.starts_with("P35GARAGE "+std::to_string(Version)+" "));
        assert(Before.ends_with("\nend "+std::to_string(Sums[Version-1])+"\n"));
        const auto Saved=PosadkaShop::Encode(50000,{12500,{{"perf.boost",2}}},C,E);
        C.WheelLacquer=Four;
        assert(Restore(Before,C,E) && C.WheelLacquer==Paint{} && Encode(C,E)==Before);
        C.WheelLacquer=Four;
        PosadkaShop::Account Wallet;
        assert(PosadkaShop::Restore(Saved,50000,Wallet,C,E) && Wallet.Cash==12500);
        assert(C.WheelLacquer==Paint{} && PosadkaShop::Encode(50000,Wallet,C,E)==Saved);
    }
}

static void RoundTrip(Catalog C,Editor E)
{
    C.Installed["rims.rear"]=2;
    C.Installed["rimFace"]=1;
    C.Installed["rimLip.rear"]=2;
    C.Ride.Value[0]=117;
    const PosadkaShop::Account Owner{13000,{{"rims",2}}};
    for (int Mask=1; Mask<16; ++Mask)
    {
        for (int I=0; I<4; ++I) C.WheelLacquer[I]=(Mask & (1<<I)) ? Four[I] : Mix{};
        for (const auto& Body : {Mix{},Mix{0x112233,{4,5,6}}})
        {
            C.Lacquer=Body;
            E.Installed.clear();
            if (Mask==15)
            {
                E.Installed.assign(Editor::Limit,Letter());
                E.Installed[0]={};
                E.Installed[0].Lettering=E.Stamps.front().Lettering;
            }
            const auto Data=Encode(C,E);
            assert(Data.starts_with("P35GARAGE 6 "));
            if (Body.Empty()) assert(Data.find("\nlacquer -1 -1 -1 -1\n")!=Data.npos);
            auto Saved=C;
            auto Art=E;
            Saved.WheelLacquer={};
            Saved.Lacquer={};
            Art.Installed.clear();
            assert(Restore(Data,Saved,Art) && Saved.WheelLacquer==C.WheelLacquer && Saved.Lacquer==Body);
            assert(Art.Installed==E.Installed && Encode(Saved,Art)==Data);
            const auto Profile=PosadkaShop::Encode(50000,Owner,C,E);
            Saved.WheelLacquer={};
            Art.Installed.clear();
            PosadkaShop::Account Account;
            assert(PosadkaShop::Restore(Profile,50000,Account,Saved,Art));
            assert(Account==Owner && Saved.WheelLacquer==C.WheelLacquer && Saved.Installed==C.Installed);
            assert(PosadkaShop::Encode(50000,Account,Saved,Art)==Profile);
        }
    }
    for (auto& Zone:C.WheelLacquer)
    {
        const auto Good=Zone;
        for (const auto& Bad : {Mix{-2},Mix{0x1000000},Mix{0,{5,-1,2}},Mix{3,{101,10,70}}})
        {
            Zone=Bad;
            assert(Encode(C,E).empty() && PosadkaShop::Encode(50000,Owner,C,E).empty());
        }
        Zone=Good;
    }
}

// Испорченные поля с действительной контрольной суммой проверяют сам формат.
static std::string Changed(std::string Data,std::string_view From,std::string_view To,std::string_view Footer="end ")
{
    const auto At=Data.find(From);
    assert(At!=Data.npos);
    Data.replace(At,From.size(),To);
    const auto End=Data.rfind(Footer);
    assert(End!=Data.npos);
    Data.resize(End);
    return Data+std::string(Footer)+std::to_string(PosadkaGarageSave::Detail::Checksum(Data))+"\n";
}

static void Corruption(Catalog C,Editor E)
{
    C.WheelLacquer=Four;
    C.Lacquer={0x90000f};
    C.Installed["rims.rear"]=2;
    E.Installed={Letter()};
    const auto Data=Encode(C,E);
    const auto Profile=PosadkaShop::Encode(50000,{39000,{{"rims",2}}},C,E);
    const std::string First="lacquer.rimFace 0 -1 -1 -1\n", Last="lacquer.rimLip.rear 123456 15 75 90\n";
    assert(Data.find(First+"lacquer.rimLip -1 0 20 100\nlacquer.rimFace.rear 16777215 50 60 70\n"+Last)!=Data.npos);
    C.WheelLacquer={};
    C.WheelLacquer[0]={0x406080};
    C.Lacquer={};
    C.Focus(C.SectionOf("hood"));
    C.Pick(1);
    E.Open();
    E.Add(0);
    PosadkaShop::Account Wallet{77,{}};
    const auto Before=Encode(C,E);
    const auto Draft=C.Draft;
    const auto Layers=E.Visible();
    const auto Intact=[&]
    {
        assert(Wallet.Cash==77 && Wallet.Owned.empty() && Encode(C,E)==Before);
        assert(C.Pending() && C.Draft==Draft && E.Active && E.CanUndo() && E.Visible()==Layers);
    };
    for (const auto& Bad : {std::string{},First,Last+Last,std::string("lacquer.rimLip.rear 16777216 0 0 0\n"),
            std::string("lacquer.rimLip.rear -1 -1 0 -1\n"),std::string("lacquer.rimLip.rear 1 1 2\n"),
            std::string("lacquer.rimLip.rear 1 1 2 101\n"),std::string("lacquer.rimLip.rear 1 1 2 3 4\n")})
    {
        assert(!Restore(Changed(Data,Last,Bad),C,E));
        Intact();
    }
    const auto Single=Encode(C,E);
    assert(!Restore(Changed(Single,"lacquer.rimFace 4219008","lacquer.rimFace -1"),C,E));
    assert(!Restore(Changed(Data,"P35GARAGE 6","P35GARAGE 5"),C,E));
    assert(!PosadkaShop::Restore(Changed(Profile,First,"lacquer.rimFace 1 -1 -1 -1\n","profile "),50000,Wallet,C,E));
    assert(!PosadkaShop::Restore(Changed(Profile,"rims 2\n","rims 1\n","profile "),50000,Wallet,C,E));
    for (std::size_t I=0; I<Data.size(); ++I) assert(!Restore(Data.substr(0,I),C,E));
    for (std::size_t I=0; I<Profile.size(); ++I)
    {
        assert(!PosadkaShop::Restore(std::string_view(Profile).substr(0,I),50000,Wallet,C,E));
        auto Broken=Profile;
        Broken[I]^=1;
        assert(!PosadkaShop::Restore(Broken,50000,Wallet,C,E));
    }
    Intact();
}

int main()
{
    Editor E;
    const auto C=PosadkaFixture::Read(E);
    if (E.Stamps.empty()) E.Stamps.push_back({"sketch","Эскиз","Знаки",false,.4,.2});
    assert(E.Init());
    Legacy(C,E);
    RoundTrip(C,E);
    Corruption(C,E);
    std::cout<<"WheelSave OK: v1-v5 compatible, 30 combinations, 300 layers, budget, truncation and corruption\n";
}
