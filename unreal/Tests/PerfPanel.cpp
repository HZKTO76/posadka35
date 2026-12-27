// g++ -std=c++20 -O2 unreal/Tests/PerfPanel.cpp -o /tmp/PerfPanel
#include "../Source/Posadka35/PosadkaPerfPanel.h"
#include <cassert>
#include <iostream>
#include <map>

using namespace PosadkaPerf;
using A=Action;

static void RowsAndSliders()
{
    Build B;
    assert(Panel::Count(0)==19 && Panel::Count(1)==17);
    for (int Tab : {0,1})
    {
        const int Count=Panel::Count(Tab);
        int First=0;
        for (int I=0; I<Count; ++I)
        {
            First=Panel::FirstFor(Tab,I,First);
            assert(First==std::max(0,I-Panel::Rows+1));
            assert(Panel::FirstFor(Tab,First,First)==First);
            const float Y=24+Panel::ListTop+(I-First)*Panel::RowHeight;
            const auto Pick=[&](float X,float Offset)
            { return Panel{1280,720,X,Y+Offset}.Pick(B,Tab,I,First,false); };
            const Hit Title=Pick(80,15);
            assert(Title.Command==A::Focus && Title.Row==I);
            if (!Tab)
            {
                for (int L=0; L<4; ++L)
                {
                    const Hit Tier=Pick(272+39*L,30);
                    assert(Tier.Command==A::Level && Tier.Row==I && Tier.Value==L);
                }
            }
            else
            {
                if (Need(I)>=0)
                {
                    assert(Pick(200,34).Command==A::Focus);
                    B.Level[Need(I)]=1;
                }
                for (int L=-10; L<=10; ++L)
                {
                    const Hit Slide=Pick(Panel::Rail+(L+10)*Panel::Length/20,34);
                    assert(Slide.Command==A::Slide && Slide.Row==I && Slide.Value==L);
                }
                B.Level.fill(0);
            }
        }
        for (int I=Count-1; I>=0; --I)
        {
            First=Panel::FirstFor(Tab,I,First);
            assert(First==std::min(Count-Panel::Rows,I));
        }
    }
    assert(Panel::ValueAt(-900)==-10 && Panel::ValueAt(1900)==10);
    assert(Panel::NextKit(B)==1);
    for (int L=0; L<4; ++L)
    {
        B.Level.fill(L);
        assert(Panel::KitOf(B)==L && Panel::NextKit(B)==(L+1)%4);
    }
    B.Level[4]=1;
    assert(Panel::KitOf(B)==-1 && Panel::NextKit(B)==1);
}

static void CheckLayout(float W,float H)
{
    const float Top=(H-672)*.5f;
    const Build B;
    const Stats Before{90,13.14,40.5,161}, After{171,9.27,42.5,203};
    const auto Pick=[&](float X,float V,bool Compare=false)
    { return Panel{W,H,X,Top+V}.Pick(B,0,0,0,Compare); };
    assert(Pick(955,245).Command==A::None);
    assert(Pick(90,10).Command==A::Block);
    assert(Pick(331,30).Command==A::Reset);
    assert(Pick(80,90).Command==A::Tab && Pick(80,90).Value==0);
    assert(Pick(233,90).Command==A::Tab && Pick(233,90).Value==1);
    assert(Pick(355,90).Command==A::Tab && Pick(355,90).Value==1);
    assert(Pick(421,491).Command==A::Focus && Pick(421,491).Row==18);
    assert(Pick(84,555).Command==A::Kit && Pick(84,555).Value==1);
    for (int L=0; L<4; ++L)
    {
        const Hit Kit=Pick(181+L*70,555);
        assert(Kit.Command==A::Kit && Kit.Value==L);
    }
    assert(Pick(84,605).Command==A::Compare);
    assert(Pick(84,605,true).Command==A::Compare);
    assert(Pick(84,651).Command==A::Close && Pick(300,651).Command==A::Apply);
    assert(Pick(84,651,true).Command==A::Block && Pick(355,145,true).Command==A::Block);
    assert(Pick(W-360,H-65-Top).Command==A::Block);

    for (int Tab : {0,1})
        for (int Focus=0; Focus<Panel::Count(Tab); ++Focus)
        {
            const int First=Panel::FirstFor(Tab,Focus,0);
            Panel P{W,H,270,Top+Panel::ListTop+(Focus-First)*Panel::RowHeight+31};
            assert(P.InList());
            std::map<std::string,unsigned> Labels;
            auto Box=[&](float X,float Y,float Width,float Height,unsigned,float Alpha)
            {
                assert(X>=0 && Y>=0 && Width>0 && Height>0 && Alpha>0 && Alpha<=1);
                assert((X+Width<=435 && Y+Height<=H-24) ||
                       (X>=W-788 && Y>=H-115 && X+Width<=W-36 && Y+Height<=H-24));
            };
            auto Text=[&](const std::string& S,float X,float Y,float Size,unsigned Color,float Max,bool Centre)
            {
                assert(!S.empty() && Y>=0 && Y<=H && Size>=14 && Max>0);
                const float Left=X-(Centre ? Max*.5f : 0);
                assert((Left>=36 && Left+Max<=435) ||
                       (Left>=W-788 && Y>=H-115 && Left+Max<=W-36));
                Labels[S]=Color;
            };
            const Hit A1=P.Draw(B,Tab,Focus,First,false,Before,After,Box,Text);
            const Hit A2=P.Pick(B,Tab,Focus,First,false);
            assert(A1.Command==A2.Command && A1.Row==A2.Row && A1.Value==A2.Value);
            assert(Labels["+81"]==Panel::Good && Labels["−3,8"]==Panel::Good);
            assert(Labels["+2,0"]==Panel::Bad && Labels["+42"]==Panel::Good);
            assert(Labels.contains(Tab ? Tuning(Focus) : Name(Focus)));
            if (Tab && !B.Unlocked(Focus))
                assert(Labels[std::string(Name(Need(Focus)))+" — нужен уровень 1"]==Panel::Gold);
            Labels.clear();
            P.Draw(B,Tab,Focus,First,true,Before,{},Box,Text);
            assert(Labels.contains("До изменений") && Labels.contains("—"));
            assert(!Labels.contains("Детали") && !Labels.contains("Enter    Принять"));
        }
}

static bool ReadStats(Stats& S)
{
    return (std::cin>>S.Horsepower>>S.Sprint>>S.Braking>>S.Top)
        && std::isfinite(S.Horsepower) && std::isfinite(S.Sprint)
        && std::isfinite(S.Braking) && std::isfinite(S.Top);
}

int main(int Argc,char** Argv)
{
    if (Argc==1)
    {
        RowsAndSliders();
        CheckLayout(1280,720);
        CheckLayout(1280,800);
        CheckLayout(1720,720);
        std::cout<<"PerfPanel OK, 76 part buttons, 357 slider positions, locks, kits, bench, comparison\n";
        return 0;
    }
    // --panel читает Tab Focus First Comparing, 19 уровней, 17 настроек,
    // две четвёрки л.с., 0–100 (с), 100–0 (м), максимальная скорость (км/ч).
    if (Argc!=2 || std::string(Argv[1])!="--panel") return 2;
    int Tab,Focus,First,Compare;
    Build B;
    Stats Before,After;
    if (!(std::cin>>Tab>>Focus>>First>>Compare)) return 2;
    for (int& L : B.Level) if (!(std::cin>>L)) return 2;
    for (int& V : B.Tune) if (!(std::cin>>V)) return 2;
    if (Tab<0 || Tab>1 || Focus<0 || Focus>=Panel::Count(Tab) || Compare<0 || Compare>1 ||
        !B.Valid() || !ReadStats(Before) || !ReadStats(After)) return 2;
    Panel{1280,720}.Draw(B,Tab,Focus,First,Compare!=0,Before,After,
        [](float X,float Y,float W,float H,unsigned Color,float Alpha)
        { std::cout<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Color<<'\t'<<Alpha<<'\n'; },
        [](const std::string& S,float X,float Y,float Size,unsigned Color,float W,bool Centre)
        { std::cout<<"text\t"<<S<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Color<<'\t'<<W<<'\t'<<Centre<<'\n'; });
}
