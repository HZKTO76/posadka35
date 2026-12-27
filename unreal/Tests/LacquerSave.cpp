// node tools/test/unreal-style.mjs ./LacquerSave unreal/Content/PosadkaData --layers
#include "../Source/Posadka35/PosadkaShopSave.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>

using PosadkaGarageSave::Encode;
using PosadkaGarageSave::Restore;
using PosadkaLacquer::Mix;
using PosadkaStickers::Editor;
using PosadkaStyle::Catalog;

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

static void Legacy(Catalog C, Editor E)
{
    // Длины и контрольные суммы сняты со старого кодировщика до добавления v5.
    constexpr std::size_t Sizes[]{481,498,592,673};
    constexpr unsigned Sums[]{3174072990u,943378338u,3612435448u,1197190520u};
    for (int Version=1; Version<=4; ++Version)
    {
        if (Version==2) C.Ride.Value[0]=92;
        if (Version==3) C.Performance.Level[4]=2;
        if (Version==4) E.Installed.push_back(Letter());
        const auto Bytes=Encode(C,E);
        assert(Bytes.size()==Sizes[Version-1] && Bytes.starts_with("P35GARAGE "+std::to_string(Version)+" "));
        assert(Bytes.ends_with("\nend "+std::to_string(Sums[Version-1])+"\n"));
        C.Lacquer={0x123456,{3,20,91}};
        E.Installed.clear();
        assert(Restore(Bytes,C,E) && C.Lacquer.Empty() && Encode(C,E)==Bytes);
    }
}

static void Mixtures(Catalog C, Editor E)
{
    C.Installed["color"]=2;
    C.Installed["finish"]=1;
    C.Installed["wrap.front"]=2;
    C.Installed["wrapOpacity"]=33;
    PosadkaInk::Layer Decal;
    Decal.Lettering=E.Stamps.front().Lettering;
    for (const auto& M : {Mix{0},Mix{0xffffff},Mix{-1,{0,0,0}},Mix{-1,{100,100,100}},Mix{0x2304ce,{70,5,90}}})
    {
        for (int N : {0,1,2,Editor::Limit})
        {
            C.Lacquer=M;
            E.Installed.assign(N,Decal);
            if (N>1) E.Installed.back()=Letter();
            const auto Bytes=Encode(C,E);
            assert(Bytes.starts_with("P35GARAGE 5 ") && Bytes.size()<=PosadkaGarageSave::MaxBytes);
            auto Loaded=C;
            Loaded.Lacquer={};
            Loaded.Installed["color"]=0;
            auto EditorCopy=E;
            EditorCopy.Installed.clear();
            assert(Restore(Bytes,Loaded,EditorCopy));
            assert(Loaded.Lacquer==M && C.Installed==Loaded.Installed && EditorCopy.Installed==E.Installed);
            assert(Encode(Loaded,EditorCopy)==Bytes);
        }
    }
    for (const auto& Invalid : {Mix{-2},Mix{0x1000000},Mix{0,{-1,1,2}},Mix{5,{1,2,-1}},
                               Mix{-1,{10,-1,90}},Mix{1,{101,0,0}},Mix{2,{1,2,101}}})
    {
        C.Lacquer=Invalid;
        assert(Encode(C,E).empty());
    }
}

static void Preview(Catalog C, Editor E)
{
    // Возврат к тем же штатным индексам убирает сначала колер, затем лак.
    // До нажатия «Применить» в файле остаётся исходная смесь.
    const auto Stock=Encode(C,E);
    C.Lacquer={0x004050,{23,0,100}};
    for (const auto* Slot : {"color","finish"})
    {
        const auto Before=Encode(C,E);
        C.Focus(C.SectionOf(Slot));
        C.Pick(0);
        assert(C.Pending() && Encode(C,E)==Before);
        C.Do(PosadkaStyle::Action::Apply);
        C.Close();
        const auto After=Encode(C,E);
        assert(After!=Before && Restore(After,C,E));
        if (Slot==std::string_view("color")) assert(After.find("\nlacquer -1 23 0 100\n")!=After.npos);
    }
    assert(C.Lacquer.Empty() && Encode(C,E)==Stock);
}

// Подменяем строку с пересчётом суммы, чтобы отдельно проверить разбор полей.
static std::string Replace(std::string Bytes, std::string_view From, std::string_view To, std::string_view End)
{
    const auto Index=Bytes.find(From);
    assert(Index!=Bytes.npos);
    Bytes.replace(Index,From.size(),To);
    const auto Last=Bytes.rfind(End);
    assert(Last!=Bytes.npos);
    Bytes.resize(Last);
    return Bytes+std::string(End)+std::to_string(PosadkaGarageSave::Detail::Checksum(Bytes))+"\n";
}

static void Profile(Catalog C, Editor E)
{
    constexpr int Budget=50000;
    const PosadkaShop::Account Buyer{18500,{{"hood",1},{"perf.boost",2}}};
    C.Installed["hood"]=1;
    C.Performance.Level[4]=2;
    C.Ride.Value[0]=104;
    E.Installed.push_back(Letter());
    const auto LegacyProfile=PosadkaShop::Encode(Budget,Buyer,C,E);
    const Mix Paint{123456,{34,45,67}};
    C.Lacquer=Paint;
    const auto Garage=Encode(C,E);
    const auto Paid=PosadkaShop::Encode(Budget,Buyer,C,E);
    assert(Paid.starts_with("P35SHOP 1 ") && Paid.find(Garage)!=Paid.npos);
    PosadkaShop::Account A{42,{}};
    C.Lacquer={0x010101,{0,100,0}};
    C.Focus(C.SectionOf("hood"));
    C.Pick(2);
    E.Open();
    E.Add(0);
    const auto Prior=Encode(C,E);
    const auto Draft=C.Draft;
    const auto Preview=E.Visible();
    const auto Intact=[&]()
    {
        assert(A.Cash==42 && A.Owned.empty() && Encode(C,E)==Prior);
        assert(C.Editing && C.Pending() && C.Draft==Draft);
        assert(E.Active && E.CanUndo() && E.Visible()==Preview);
    };
    const std::string Line="lacquer 123456 34 45 67\n";
    for (const auto& Bad : {"","lacquer -1 -1 -1 -1\n","lacquer -2 34 45 67\n","lacquer 16777216 34 45 67\n",
        "lacquer 123456 -1 45 67\n","lacquer 123456 34 45 101\n","lacquer 123456 34 45\n",
        "lacquer 0 1 2 3 4\n","lacquer 0 1 2 3\nlacquer 0 1 2 3\n","lacquer 123456 34 45 6.7\n"})
    {
        assert(!Restore(Replace(Garage,Line,Bad,"end "),C,E));
        Intact();
    }
    assert(!Restore(Replace(Garage,"P35GARAGE 5","P35GARAGE 4","end "),C,E));
    assert(!Restore(Replace(Garage,"@2:","@6:","end "),C,E));
    for (auto I=Garage.find(Line); I<Garage.find(Line)+Line.size(); ++I)
    {
        auto Corrupt=Garage;
        Corrupt[I]^=1;
        assert(!Restore(Corrupt,C,E));
        assert(!Restore(Garage.substr(0,I),C,E));
    }
    Intact();
    // Оболочка корректна, а во вложенной сборке испорчена одна цифра.
    assert(!PosadkaShop::Restore(Replace(Paid,Line,"lacquer 123457 34 45 67\n","profile "),Budget,A,C,E));
    assert(!PosadkaShop::Restore(Replace(Paid,"hood 1\n","hood 2\n","profile "),Budget,A,C,E));
    Intact();
    assert(PosadkaShop::Restore(Paid,Budget,A,C,E) && A==Buyer && C.Lacquer==Paint);
    assert(!C.Editing && !E.Active && E.Installed.size()==1 && E.Installed.front()==Letter());
    assert(PosadkaShop::Encode(Budget,A,C,E)==Paid);
    assert(PosadkaShop::Restore(LegacyProfile,Budget,A,C,E) && C.Lacquer.Empty() && A==Buyer);
    assert(PosadkaShop::Encode(Budget,A,C,E)==LegacyProfile);
}

int main()
{
    Editor E;
    const auto C=PosadkaFixture::Read(E);
    if (E.Stamps.empty()) E.Stamps.push_back({"sketch","Эскиз","Знаки",false,.4,.2});
    assert(E.Init());
    Legacy(C,E);
    Mixtures(C,E);
    Preview(C,E);
    Profile(C,E);
    std::cout<<"LacquerSave: v1-v4 unchanged, v5 with 0-300 layers, budget and corruption OK\n";
}
