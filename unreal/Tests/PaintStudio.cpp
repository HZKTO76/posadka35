// node tools/test/unreal-style.mjs ./PaintStudio
#include "../Source/Posadka35/PosadkaPaintStudio.h"
#include "ReadCatalog.h"

using namespace PosadkaLacquer;
using PosadkaStyle::Catalog;

static void Defaults(Catalog C)
{
    Studio S;
    assert(!S.Active && !S.Pending() && !S.Matches(C));
    S.Open(C);
    assert(S.Active && S.Matches(C) && !S.Pending() && S.Zone==0);
    assert((S.Page().StockMix()==Mix{0xdcdad3,{15,61,100}}));
    for (int I=1;I<=4;++I)
    {
        S.Select(I);
        const auto& E=S.Page();
        assert(E.Draft.Empty() && E.RGB()==(I%2 ? 0xc5c5c5 : 0xdadada));
        assert(E.Value[3]==95 && E.Value[4]==(I%2 ? 83 : 90) && E.Value[5]==0);
        S.CopyAxle();
        assert(!S.Pending());
        S.CopyBody();
        assert(E.Draft==S.Pages[0].StockMix());
        S.Page().Reset();
    }
    assert(!S.Cost());
    C.Installed.at("color")=1;
    C.Installed.at("rimFace")=1;
    C.Installed.at("rimFace.rear")=2;
    C.Installed.at("rimLip")=3;
    C.Installed.at("rimLip.rear")=4;
    constexpr int Expected[]={0x9c1530,0xeff3f6,0x202329,0x555a61,0xd7ba89};
    constexpr std::array<int,3> Finishes[]={{15,61,100},{69,72,100},{10,68,100},{8,19,10}};
    for (int F=0;F<4;++F)
    {
        C.Installed.at("finish")=F;
        S.Open(C);
        assert(S.Matches(C) && !S.Pending() && S.Page().StockMix().Surface==Finishes[F]);
        for (int I=0;I<=4;++I) assert(S.Pages[I].RGB()==Expected[I]);
        S.Select(2);
        S.CopyBody();
        assert(S.Page().Draft==S.Pages[0].StockMix());
    }
}

static void Prices(const Catalog& Source)
{
    for (int Mask=0;Mask<32;++Mask)
    {
        auto C=Source;
        Studio S;
        S.Open(C);
        for (int I=0;I<5;++I)
            if (Mask&(1<<I)) { S.Select(I); S.Page().Sample(6+I); S.Page().Coat(I); }
        const int Price=(Mask&1 ? 500 : 0)+(Mask&2 ? 150 : Mask&8 ? 100 : 0)+(Mask&4 ? 150 : Mask&16 ? 100 : 0);
        assert(S.Pending()==bool(Mask) && S.Cost()==Price && S.Matches(C));
        assert(C.Lacquer.Empty() && C.WheelLacquer==Source.WheelLacquer);
        const auto Preview=S.VisibleWheels();
        S.Apply(C);
        assert(C.WheelLacquer==Preview && C.Lacquer==S.Pages[0].Draft && C.Installed==Source.Installed);
        assert(S.Matches(C)==!Mask);
        S.Open(C);
        assert(S.Matches(C) && !S.Cost());
        for (int I=0;I<5;++I)
        {
            const auto& E=S.Pages[I];
            const Mix Want=Mask&(1<<I) ? Mix{Colors[6+I].RGB,Coats[I].Surface} : Mix{};
            assert(E.Original==Want && E.Draft==Want);
        }
    }
}

static void Transfer(Catalog C)
{
    Studio S;
    C.Lacquer={0x1f394e,{41,69,88}};
    C.Installed.at("rimFace.rear")=3;
    S.Open(C);
    S.CopyBody();
    S.CopyAxle();
    assert(!S.Pending());
    S.Select(3);
    S.CopyBody();
    assert(S.Cost()==100 && S.Page().Draft==C.Lacquer);
    S.CopyAxle();
    assert(S.Cost()==150 && S.Pages[1].Draft==C.Lacquer);
    S.Apply(C);
    S.Open(C);
    S.Select(1);
    S.CopyBody();
    S.CopyAxle();
    assert(!S.Pending());
    S.Select(0);
    S.Page().Palette=true;
    S.Page().Sample(26);
    S.Page().Coat(2);
    S.Select(2);
    assert(S.Page().Palette);
    S.CopyBody();
    S.CopyAxle();
    assert(S.Pages[4].Draft==S.Pages[0].Draft && S.Pages[2].Draft==S.Pages[4].Draft);
    assert(S.Cost()==650 && S.Pages[1].Draft==C.Lacquer);
    S.Page().Palette=false;
    S.Page().Drag=2;
    S.Select(4);
    assert(!S.Page().Palette && S.Pages[2].Drag==-1);
    S.Page().Set(3,85);
    S.CopyAxle();
    assert(S.Pages[2].Value[3]==85 && S.Pages[2].Draft==S.Pages[4].Draft);
    S.Page().Reset();
    S.CopyAxle();
    assert(S.Cost()==500 && S.VisibleWheels()==C.WheelLacquer);
    S.Select(0);
    S.Page().Reset();
    assert(!S.Pending() && !S.Page().Palette);

    // Заводская привязка спереди становится точным RGB на другой оси.
    // При копировании обратно сохраняется исходная привязка, без переплаты.
    C.WheelLacquer={};
    S.Open(C);
    S.Select(1);
    S.CopyAxle();
    assert(S.Cost()==100 && S.Pages[3].Draft==Mix{0xc5c5c5});
    S.Select(3);
    S.CopyAxle();
    assert(S.Cost()==100 && S.Pages[1].Draft.Empty());
    S.Page().Reset();
    S.CopyAxle();
    assert(S.Cost()==150 && S.Pages[1].Draft==Mix{0x202329});
}

static void Guard(Catalog C)
{
    Studio S;
    S.Open(C);
    S.Select(-1);
    S.Select(5);
    assert(!S.Zone);
    S.Select(1);
    S.Page().Coat(5);
    S.Page().Drag=0;
    const auto Wheels=S.VisibleWheels();
    S.Compare(true);
    for (const auto& E:S.Pages) assert(E.Comparing && E.Drag==-1);
    assert(S.Comparing && S.VisibleWheels()==C.WheelLacquer && !S.Matches(C));
    S.Select(4);
    S.Page().Reset();
    S.CopyAxle();
    S.CopyBody();
    S.Apply(C);
    assert(S.Zone==1 && C.WheelLacquer!=Wheels);
    S.Compare(false);
    assert(S.Matches(C) && S.VisibleWheels()==Wheels && S.Cost()==150);
    for (const char* Key:{"rimFace","rimFace.rear","rimLip","rimLip.rear","color","finish"})
    {
        C.Installed.at(Key)=1;
        assert(!S.Matches(C));
        C.Installed.at(Key)=0;
    }
    C.WheelLacquer[2].Tint=7;
    assert(!S.Matches(C));
    C.WheelLacquer={};
    C.Lacquer.Tint=8;
    assert(!S.Matches(C));
    C.Lacquer={};
    for (auto& E:S.Pages)
    {
        const auto Saved=E.Draft;
        E.Draft.Surface={0,100,-1};
        assert(!S.Matches(C));
        S.Apply(C);
        assert(C.WheelLacquer[0].Empty() && C.Lacquer.Empty());
        E.Draft=Saved;
    }
    S.Close();
    assert(!S.Active && !S.Matches(C) && !S.Pending());
    auto& Swatch=C.Slots[C.SectionOf("rimLip")].Options[0].Color;
    for (const char* Bad:{"","abc","01234g","-00001","#123456","1122334"})
    {
        Swatch=Bad;
        S.Open(C);
        assert(!S.Active);
        for (const auto& E:S.Pages) assert(!E.Active);
    }
    Swatch="DADADA";
    S.Open(C);
    assert(S.Active);
    C.Installed.erase("rimLip.rear");
    S.Open(C);
    assert(!S.Active);
}

static void Material()
{
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-12;};
    assert(Near(RimParameters(Mix{}.Surface,false,true)[0],.36741749758470343));
    assert(Near(RimParameters(Mix{}.Surface,true,true)[0],.2118574363247127));
    for (bool Lip:{false,true})
    {
        const auto P=RimParameters({82,67,16},Lip,true);
        assert(Near(P[0],Lip ? .3496814713626295 : .37124496877754876));
        assert(Near(P[1],.82) && Near(P[2],.16) && Near(P[3],.08097907489710493));
        for (int I=0;I<=100;++I)
        {
            const std::array<int,3> Surface{100,I,100-I};
            const auto Base=Parameters(Surface);
            for (bool Stamped:{false,true})
            {
                const auto V=RimParameters(Surface,Lip,Stamped);
                for (int J=0;J<4;++J)
                {
                    assert(V[J]>=0 && V[J]<=1);
                    if (J || !Stamped || I<=65) assert(Near(V[J],Base[J]));
                }
            }
        }
    }
}

static void BodyOnly(Catalog C)
{
    Studio S;
    Mix Saved;
    C.Lacquer={0x607a77,{55,62,88}};
    C.WheelLacquer[1]={0xb39163,{74,90,42}};
    const auto Before=C;
    S.Open(C);
    S.Select(2);
    S.Page().Sample(12);
    assert(!S.ApplyBody(Saved) && Saved.Empty());
    S.OpenBody(Saved,0x456789);
    assert(S.Active && S.BodyOnly && !S.Comparing && !S.Zone && !S.Pending());
    assert((S.Page().StockMix()==Mix{0x456789,{25,61,70}}));
    assert(S.Page().RGB()==0x456789 && !S.ApplyBody(Saved));
    for (int I=1;I<=4;++I)
    {
        S.Select(I);
        S.CopyBody();
        S.CopyAxle();
        assert(!S.Zone && !S.Pages[I].Active && !S.Pending());
    }
    S.Page().Sample(8);
    S.Page().Coat(3);
    const Mix Want{Colors[8].RGB,Coats[3].Surface};
    assert(S.Page().Draft==Want && S.Pending() && !S.Cost() && !S.Matches(C));
    S.Page().Drag=2;
    S.Compare(true);
    S.Page().Reset();
    assert(S.Comparing && S.Page().Comparing && S.Page().Drag==-1 && S.Page().OriginalRGB()==0x456789);
    assert(!S.ApplyBody(Saved) && Saved.Empty() && S.Page().Draft==Want);
    S.Compare(false);
    S.Apply(C);
    assert(C.Lacquer==Before.Lacquer && C.WheelLacquer==Before.WheelLacquer && C.Installed==Before.Installed);
    Mix Stale{1};
    assert(!S.ApplyBody(Stale) && Stale==Mix{1});
    assert(S.ApplyBody(Saved) && Saved==Want && !S.ApplyBody(Saved));
    S.Close();
    assert(!S.Active && !S.BodyOnly && !S.ApplyBody(Saved));
    S.OpenBody(Saved,0x456789);
    assert(!S.Pending() && S.Page().Draft==Want && S.Page().OriginalRGB()==Want.Tint);
    S.Page().Set(3,99);
    S.Page().Reset();
    assert(!S.Pending() && S.Page().Draft==Saved);
    S.Page().Draft.Tint=0x1000000;
    assert(!S.ApplyBody(Saved) && Saved==Want);
    S.OpenBody({-2},0);
    assert(!S.Active && !S.BodyOnly);
    S.OpenBody({},-1);
    assert(!S.Active && !S.BodyOnly);
    S.OpenBody(Saved,0x456789);
    S.Open(C);
    assert(!S.BodyOnly && S.Matches(C) && S.Page().Draft==C.Lacquer && S.VisibleWheels()==C.WheelLacquer);
}

int main()
{
    PosadkaStickers::Editor Stickers;
    const auto C=PosadkaFixture::Read(Stickers);
    Defaults(C);
    Prices(C);
    Transfer(C);
    Guard(C);
    Material();
    BodyOnly(C);
    std::cout<<"PaintStudio OK: 5 zones, 32 prices, exact transfers, comparison, stale carts, stamped steel\n";
}
