// Каталог и цены из реального экспорта. node tools/test/unreal-style.mjs ./shop
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaShop.h"

using PosadkaShop::Account;
using PosadkaShop::Motor;
using PosadkaShop::OwnsInstalled;
using PosadkaShop::Pay;
using PosadkaShop::Quote;
using PosadkaShop::Style;
using PosadkaShop::ValidOwned;
using PosadkaStyle::Action;
using PosadkaStyle::Axle;
using PosadkaStyle::Catalog;

static void Refuse(Account& A,const Quote& Q)
{
    const auto Before=A;
    assert(!Pay(A,Q) && Before==A);
}

static Quote Pick(const Account& A,Catalog& C,const std::string& Key,int Index,Axle Target=Axle::Both)
{
    C.Target=Target;
    C.Focus(C.SectionOf(Key));
    C.Pick(Index);
    const auto Before=A;
    const auto Draft=C.Draft;
    const auto Q=Style(A,C);
    assert(Q==Style(A,C) && A==Before && C.Draft==Draft);
    return Q;
}

static void Apply(Account& A,Catalog& C,const Quote& Q,int Cost)
{
    const int Before=A.Cash;
    assert(Q.Valid && !Q.Title.empty() && Q.Cost==Cost && Q==Style(A,C));
    assert(Pay(A,Q) && A.Cash==Before-Cost);
    C.Do(Action::Apply);
    assert(OwnsInstalled(A,C) && !Style(A,C).Valid);
    for (const auto& [Key,Index]:Q.Parts)
        assert(ValidOwned(C,Key,Index) && A.Owned.contains({Key,Index}));
    if (!Q.Parts.empty()) Refuse(A,Q);
}

static void CatalogPrices(const Catalog& Source)
{
    assert(OwnsInstalled({},Source));
    int Checked=0, Goods=0;
    for (const auto& Slot:Source.Slots)
    {
        const auto& Key=Slot.Id;
        assert(!ValidOwned(Source,Key,0) && !ValidOwned(Source,Key,-1) &&
               !ValidOwned(Source,Key,int(Slot.Options.size())));
        for (int K=1;K<int(Slot.Options.size());++K)
        {
            Catalog C=Source;
            const int Fee=Key=="color" || Key=="finish" ? 500 : Key=="wrap" ? 400 :
                Key=="rimFace" || Key=="rimLip" ? 150 : 0;
            const bool Item=Key!="kit" && Slot.Options[K].Price>0;
            const int Price=Fee ? Fee : Slot.Options[K].Price;
            Account A{Price,{}};
            const auto Q=Pick(A,C,Key,K);
            assert(ValidOwned(C,Key,K)==Item);
            assert(!ValidOwned(C,Key+".rear",K));
            if (Item)
            {
                assert(Q.Parts.size()==1 && Q.Parts.contains({Key,K}));
                ++Goods;
            }
            else if (Key!="kit") assert(Q.Parts.empty());
            if (Price)
            {
                --A.Cash;
                Refuse(A,Q);
                ++A.Cash;
            }
            Apply(A,C,Q,Price);
            assert(!A.Cash);
            const auto Purchased=A.Owned;
            A.Cash=2*Fee;
            Apply(A,C,Pick(A,C,Key,0),Fee);
            Apply(A,C,Pick(A,C,Key,K),Fee);
            assert(!A.Cash && A.Owned==Purchased);
            ++Checked;
        }
    }
    std::cout<<"Shop OK: "<<Checked<<" options, "<<Goods<<" distinct items, reinstall and stock\n";
}

static void Axles(Catalog C)
{
    Account A{60000,{}};
    Apply(A,C,Pick(A,C,"rims",9,Axle::Rear),5500);
    assert(!OwnsInstalled({},C));
    Apply(A,C,Pick(A,C,"rims",9,Axle::Front),0);
    Apply(A,C,Pick(A,C,"rims",2),3000);
    assert(A.Owned.size()==2);
    Apply(A,C,Pick(A,C,"rimSize",3),0);
    Apply(A,C,Pick(A,C,"rimFace",1,Axle::Rear),100);
    Apply(A,C,Pick(A,C,"rimLip",5,Axle::Front),150);
    Apply(A,C,Pick(A,C,"rimFace",2),150);
    // Отдельная плата за оклейку, одна на все зоны и прозрачность.
    C.Do(Action::OpenWrap);
    C.Pick(1);
    C.Do(Action::Zones);
    C.Do(Action::Inspect,2);
    C.Do(Action::NextOption);
    C.Do(Action::Strength,70);
    Apply(A,C,Style(A,C),400);
    C.Do(Action::Fainter);
    Apply(A,C,Style(A,C),400);
    assert(A.Owned.size()==2);
    const auto Decals=PosadkaShop::Film();
    assert(Decals.Valid && Decals.Cost==400 && Decals.Parts.empty());
    assert(Pay(A,Decals) && A.Owned.size()==2);
    // Снятие деталей бесплатно, но через комплект нельзя обойти плату
    // за возврат заводского цвета двух каналов диска.
    const auto Prints=PosadkaStyle::Prints(C.Installed);
    Apply(A,C,Pick(A,C,"kit",0),300);
    assert(PosadkaStyle::Prints(C.Installed)==Prints && !C.Installed.at("rimLip"));
}

static void Kits(Catalog C)
{
    Account A{100000,{}};
    Apply(A,C,Pick(A,C,"fbumper",3),4250);
    const auto Q=Pick(A,C,"kit",1);
    assert(Q.Parts.size()==5 && Q.Discount==7200);
    Apply(A,C,Q,10050);
    // У «Вологды Вайд» задний бампер уже есть от первого комплекта.
    Apply(A,C,Pick(A,C,"kit",2),10850);
    Apply(A,C,Pick(A,C,"kit",0),0);
    Apply(A,C,Pick(A,C,"kit",1),0);
    const auto North=Pick(A,C,"kit",5);
    assert(North.Parts.size()==7 && North.Discount==84250-14000);
    auto Stale=A;
    Stale.Owned.insert(*North.Parts.rbegin());
    Refuse(Stale,North);
    Apply(A,C,North,14000);
    Apply(A,C,Pick(A,C,"spoiler",0),0);
    Apply(A,C,Pick(A,C,"spoiler",8),0);
    A.Owned.erase({"splitter",5});
    assert(!OwnsInstalled(A,C));
    Apply(A,C,Pick(A,C,"splitter",0),0);
    Apply(A,C,Pick(A,C,"kit",5),50);
    Pick(A,C,"kit",3);
    C.Draft["rims"]=19;
    assert(!Style(A,C).Valid);
    C.Draft["rims"]=-1;
    C.Section=C.SectionOf("rims");
    assert(!Style(A,C).Valid);
    C.Draft.erase("rims");
    assert(!Style(A,C).Valid);
    C.Draft["other"]=1;
    assert(!Style(A,C).Valid);
    for (const char* Id:{"kit","wrap","wrap.left","perf.hood","tyres","perf.tyre","perf.","rims.rear"})
        assert(!ValidOwned(C,Id,1));
}

static void Power(Catalog C)
{
    using PosadkaPerf::Build;
    constexpr int Singles[]={0,18100,39900,79700}, Packs[]={0,16300,35900,71750};
    for (int L=1;L<=3;++L)
    {
        Build B;
        B.Level.fill(L);
        Account A{Packs[L],{}};
        const auto Full=Motor(A,{},B,L), Separate=Motor(A,{},B,0);
        assert(Full.Valid && Full.Cost==Packs[L] && Full.Discount==Singles[L]-Packs[L]);
        assert(Separate.Valid && Separate.Cost==Singles[L] && !Separate.Discount);
        assert(Full.Parts==Separate.Parts && Full.Parts.size()==19);
        Refuse(A,Separate);
        assert(Pay(A,Full) && A.Cash==0);
        C.Performance=B;
        assert(OwnsInstalled(A,C) && !OwnsInstalled({},C));
        for (const auto& [Id,Level]:A.Owned)
            assert(Level==L && ValidOwned(C,Id,L) && !ValidOwned(C,Id,4) && !ValidOwned(C,Id,0));
        const auto Refit=Motor(A,{},B,L);
        assert(Refit.Valid && !Refit.Cost && !Refit.Discount && Refit.Parts.empty());
        Refuse(A,Full);
        assert(!Motor(A,B,B,L).Valid && !Motor(A,{},B,4).Valid);
    }
    Account A{90000,{}};
    Build B;
    B.Adjust(0,6);
    const auto Align=Motor(A,{},B,0);
    assert(Align.Valid && !Align.Cost && Pay(A,Align) && A.Owned.empty());
    B.Level[4]=3;
    assert(!Motor(A,{},B,1).Valid);
    const auto Boost=Motor(A,{},B,0);
    assert(Boost.Cost==9700 && Pay(A,Boost) && A.Owned.contains({"perf.boost",3}));
    Build Pack=B;
    Pack.Level.fill(1);
    assert(!Motor(A,B,Pack,1).Valid);
    Pack.Level[4]=3;
    const auto Upgrade=Motor(A,B,Pack,1);
    assert(Upgrade.Cost==14300 && Upgrade.Parts.size()==18 && Pay(A,Upgrade));
    Pack.Level[4]=1;
    const auto Lower=Motor(A,B,Pack,0);
    assert(Lower.Cost==2200 && Lower.Parts.size()==1 && Pay(A,Lower));
    assert(!A.Owned.contains({"tyre",1}) && A.Owned.contains({"perf.tyres",1}));
    assert(Motor(A,Pack,{},0).Cost==0);
    Pack.Level[4]=4;
    assert(!Motor(A,B,Pack).Valid);
    Pack.Level[4]=1;
    Pack.Tune[0]=11;
    assert(!Motor(A,B,Pack).Valid);
    Refuse(A,{});
    Refuse(A,{-1,0,"",{},true});
    Refuse(A,{0,0,"",{{"rims",1}},true});
    std::cout<<"Power OK: 19 parts, 57 levels, 3 packs, no downgrade, free handling\n";
}

// Таблица для независимого сравнения с JS через tools/test/unreal-shop.mjs.
static void Prices(Catalog C)
{
    for (int I=0;I<int(std::size(PosadkaPerf::Parts));++I)
        for (int L=1;L<=3;++L)
        {
            PosadkaPerf::Build B;
            B.Level[I]=L;
            const auto Q=Motor({}, {}, B, 0);
            assert(Q.Valid);
            std::cout<<"motor "<<PosadkaPerf::Parts[I].Id<<' '<<L<<' '<<Q.Cost<<'\n';
        }
    for (const auto& S:C.Slots)
        for (int I=1;I<int(S.Options.size());++I)
        {
            if (S.Id!="kit" && !ValidOwned(C,S.Id,I)) continue;
            const auto& Parts=S.Options[I].Kit;
            assert(Parts.size()<16);
            for (int Mask=0;Mask<(1<<Parts.size());++Mask)
            {
                Account A;
                int J=0;
                for (const auto& [Key,N]:Parts)
                    if ((Mask & (1<<J++)) && N) A.Owned.emplace(Key,N);
                const auto Q=Pick(A,C,S.Id,I);
                assert(Q.Valid);
                std::cout<<S.Id<<' '<<I<<' '<<Mask<<' '<<Q.Cost<<' '<<Q.Discount<<' '<<Q.Parts.size()<<'\n';
            }
        }
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stickers;
    const auto C=PosadkaFixture::Read(Stickers);
    if (Argc==2 && std::string_view(Argv[1])=="--prices") { Prices(C); return 0; }
    CatalogPrices(C);
    Axles(C);
    Kits(C);
    Power(C);
}
