// c++ -std=c++20 -O2 unreal/Tests/LacquerPanel.cpp -o lacquer
// ./lacquer --panel 8 2 1 500 38 [сравнение [H S V металлик гладкость лак]]
// Аргументы: цвет и покрытие (-1 оставляет штатное), палитра, цена, фокус.
// node tools/test/unreal-style.mjs ./lacquer unreal/Content/PosadkaData --studio [ширина зона сравнение палитра]
#include "../Source/Posadka35/PosadkaLacquerPanel.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>
#include <set>
#include <type_traits>
#include <vector>

using namespace PosadkaLacquer;
using A=Action;

static Editor Stock()
{
    Editor E;
    E.Open({},0xdcdad3,{15,61,100});
    return E;
}

static const Editor& Current(const Editor& E) { return E; }
static const Editor& Current(const Studio& S) { return S.Page(); }

template<class State>
static std::set<std::string> Frame(Panel P,const State& UI,int Charge)
{
    constexpr bool Multi=std::is_same_v<State,Studio>;
    const Editor& E=Current(UI);
    std::set<std::string> Lines;
    struct Rect { float L,T,R,B; };
    std::vector<Rect> Area;
    const auto Bounds=[&](float X,float Y,float W,float H)
    {
        assert(X>=0 && Y>=0 && W>0 && H>0 && X+W<=(Multi ? P.W-36 : 399) && Y+H<=P.H);
        // Баланс и длинная ошибка записи. Между шапкой и кнопками не загораживаем колесо.
        assert(Y>=68 || Y+H<=24 || X+W<=P.W-371);
        assert(Y>=108 || Y+H<=72 || X+W<=P.W-415);
        assert(X+W<=399 || Y+H<=(P.H-672)*.5f+78 || Y>=P.H-66);
        return Rect{X,Y,X+W,Y+H};
    };
    bool Chip=false;
    int Samples=0;
    const auto Drawn=P.Draw(UI,Charge,
        [&](float X,float Y,float W,float H,unsigned Tint,float Alpha)
        {
            Bounds(X,Y,W,H);
            assert(Tint<=0xffffff && Alpha>0 && Alpha<=1);
            if (W==58 && H==48 && int(Tint)==(E.Comparing ? E.OriginalRGB() : E.RGB())) Chip=true;
            if constexpr (Multi)
                if (W==66 && H==13)
                {
                    assert(Samples<5 && int(Tint)==UI.Pages[Samples].RGB());
                    ++Samples;
                }
        },
        [&](const std::string& Text,float X,float Y,float Size,unsigned,float Width,bool Center)
        {
            const auto R=Bounds(Center ? X-Width*.5f : X,Y-Size*.5f,Width,Size);
            assert(Size>=14 && !Text.empty());
            for (const auto& B:Area)
                assert(R.L>=B.R || R.R<=B.L || R.T>=B.B || R.B<=B.T);
            Area.push_back(R);
            Lines.insert(Text);
        });
    const auto Picked=P.Pick(UI);
    assert(Chip==UI.Active);
    if constexpr (Multi)
    {
        assert(Samples==(UI.Active && !UI.BodyOnly && !UI.Comparing ? 5 : 0));
        if (Picked.Act!=A::None) assert(P.InPanel(UI));
    }
    assert(Drawn.Act==Picked.Act && Drawn.Index==Picked.Index && Drawn.Value==Picked.Value);
    return Lines;
}

static void Zones(Studio S,float W,float H)
{
    assert(S.Active && !S.Pending());
    const float T=(H-672)*.5f;
    auto At=[&](float X,float Y){ return Panel{W,H,X,Y}; };
    const Panel Body=At(W-336,H-45), Axle=At(W-150,H-45);
    assert(!Body.InPanel(S) && !Axle.InPanel(S));
    assert(Body.Pick(S).Act==A::None && Axle.Pick(S).Act==A::None);
    assert(At(454,T+13).InPanel(S) && At(454,T+13).Pick(S).Act==A::None);
    assert(!At(856,T+50).InPanel(S) && !At(W-390,92).InPanel(S));
    assert(!At(W-180,42).InPanel(S) && !At(700,360).InPanel(S));
    assert(Frame(At(454,T+40),S,0).count("Enter    Готово"));
    S.Page().Sample(S.Page().RGB()==Colors[8].RGB ? 7 : 8);
    const int BodyRGB=S.Page().RGB();
    for (int I=0; I<5; ++I)
    {
        const auto Button=At(454+I*90,T+52);
        const auto Hit=Button.Pick(S);
        assert(Hit.Act==A::Zone && Hit.Index==I && Button.InPanel(S));
        const auto Edge=At(412+I*90,T+26).Pick(S);
        assert(Edge.Act==A::Zone && Edge.Index==I && At(496+I*90,T+26).Pick(S).Act==A::None);
        S.Select(I);
        S.Page().Palette=I%2;
        assert(S.Zone==I && S.Pending() && S.Page().Pending()==(I==0));
        const auto Bill=Frame(Button,S,500);
        assert(Bill.count("Q / E    Зона") && Bill.count("ПЕРЕДНЯЯ ОСЬ") && Bill.count("ЗАДНЯЯ ОСЬ"));
        assert(Bill.count("Всего  500 ₽") && Bill.count("Enter    Купить"));
        assert(Frame(Button,S,-1).count("Примерка") && Frame(Button,S,0).count("Бесплатно"));
        assert(At(188,T+170).Pick(S).Act==(I%2 ? A::Color : A::Slider));
        if (I)
        {
            assert(Body.Pick(S).Act==A::CopyBody && Axle.Pick(S).Act==A::CopyAxle);
            assert(Body.InPanel(S) && Axle.InPanel(S));
            assert(Frame(Body,S,500).count("Как кузов"));
            assert(Frame(Axle,S,500).count(I<=2 ? "На заднюю ось" : "На переднюю ось"));
        }
        S.Compare(true);
        const auto Original=Frame(Button,S,500);
        assert(Original.count("ДО ИЗМЕНЕНИЙ") && !Original.count("Как кузов") && !Original.count("Основа"));
        assert(!Button.InPanel(S) && !Axle.InPanel(S) && !Body.InPanel(S));
        assert(Button.Pick(S).Act==A::None && Body.Pick(S).Act==A::None && Axle.Pick(S).Act==A::None);
        assert(At(204,T+604).Pick(S).Act==A::Compare);
        S.Compare(false);
    }
    S.CopyBody();
    S.CopyAxle();
    assert(S.Pages[4].RGB()==BodyRGB && S.Pages[2].RGB()==BodyRGB);
    S.Select(1);
    assert(Frame(Axle,S,S.Cost()).count("Всего  "+std::to_string(S.Cost())+" ₽"));
    S.Zone=5;
    assert(!Axle.InPanel(S) && Axle.Pick(S).Act==A::None);
    S.Close();
    assert(!Body.InPanel(S) && !At(204,T+604).InPanel(S));
    assert(Frame(Axle,S,0).empty());

    S.OpenBody({},0x456789);
    S.Page().Sample(8);
    for (bool Palette:{false,true})
    {
        S.Page().Palette=Palette;
        for (int I=0;I<5;++I)
        {
            const auto Chip=At(454+90*I,T+52);
            assert(!Chip.InPanel(S) && Chip.Pick(S).Act==A::None);
            const auto Labels=Frame(Chip,S,500);
            assert(Labels.count("Бесплатно") && Labels.count("Enter    Установить"));
            assert(!Labels.count("Q / E    Зона") && !Labels.count("Основа") && !Labels.count("Обод"));
            assert(!Labels.count("ПЕРЕДНЯЯ ОСЬ") && !Labels.count("ЗАДНЯЯ ОСЬ") && !Labels.count("Как кузов"));
        }
        assert(!Body.InPanel(S) && !Axle.InPanel(S));
        assert(At(188,T+170).Pick(S).Act==(Palette ? A::Color : A::Slider));
        assert(At(299,T+651).Pick(S).Act==A::Apply && At(110,T+651).Pick(S).Act==A::Close);
        S.Compare(true);
        assert(Frame(At(204,T+604),S,0).count("#456789"));
        assert(At(299,T+651).Pick(S).Act==A::None);
        S.Compare(false);
    }
}

static void WheelCard(Studio S,float W,float H)
{
    const float T=(H-548)*.5f;
    S.Select(3);
    auto HitAt=[&](float X,float Y)
    {
        const Panel P{W,H,X,Y,{},true};
        const auto Drawn=P.Draw(S,150,[&](float U,float V,float B,float D,unsigned,float Alpha)
        {
            assert(U>=84 && V>=0 && U+B<=W-84 && V+D<=H && Alpha>0 && Alpha<=1);
            assert(U+B<=426 || V>=H-66);
        },[](auto...){});
        const auto Hit=P.Pick(S);
        assert(Hit.Act==Drawn.Act && Hit.Index==Drawn.Index && Hit.Value==Drawn.Value);
        assert(Hit.Act==A::None || P.InPanel(S));
        return Hit;
    };
    for (int I=0;I<5;++I)
    {
        const auto Z=HitAt(165+I*58,T+14);
        assert(Z.Act==A::Zone && Z.Index==I);
    }
    for (int I=0;I<6;++I)
    {
        const float V=T+117+65*I;
        assert(HitAt(99,V).Act==A::Nudge && HitAt(99,V).Value==-1 && HitAt(411,V).Value==1);
        const int Limit=I ? 100 : 360;
        for (int N=0;N<=Limit;++N)
        {
            const auto Hit=HitAt(122+266.f*N/Limit,V);
            assert(Hit.Act==A::Slider && Hit.Index==I && Hit.Value==N);
        }
    }
    assert(HitAt(155,T+527).Act==A::Toggle && HitAt(324,T+527).Act==A::Reset);
    assert(HitAt(144,H-45).Act==A::CopyBody && HitAt(280,H-45).Act==A::CopyAxle);
    assert(HitAt(515,H-45).Act==A::Compare);
    assert(HitAt(W-330,H-45).Act==A::Apply && HitAt(W-162,H-45).Act==A::Close);
    S.Page().Palette=true;
    for(int I=0;I<36;++I)
    {
        const auto C=HitAt(116+55*(I%6),T+104+40*(I/6));
        assert(C.Act==A::Color && C.Index==I);
    }
    for(int I=0;I<6;++I)
    {
        const auto C=HitAt(116+164*(I%2),T+374+35*(I/2));
        assert(C.Act==A::Coating && C.Index==I);
    }
    S.Compare(true);
    assert(HitAt(515,H-45).Act==A::Compare && HitAt(W-330,H-45).Act==A::None);
    assert(HitAt(144,H-45).Act==A::None && HitAt(165,T+14).Act==A::None);
}

static void Check(float W,float H)
{
    Editor E=Stock();
    const float T=(H-672)*.5f;
    auto At=[&](float X,float Y){ return Panel{W,H,X,T+Y}; };
    assert(At(36,0).InPanel() && !At(396,100).InPanel());
    assert(At(720,144).Pick(E).Act==A::None);
    assert(At(115,102).Pick(E).Act==A::Toggle && At(313,102).Pick(E).Act==A::Reset);
    assert(At(110,651).Pick(E).Act==A::Close && At(299,651).Pick(E).Act==A::Apply);
    assert(At(204,604).Pick(E).Act==A::Compare);
    const auto Initial=Frame(At(112,602),E,-1);
    assert(Initial.count("#DCDAD3") && Initial.count("Слоновая кость") && Initial.count("Enter    Готово"));
    for (int I=0; I<6; ++I)
    {
        E.Focus=I;
        const int Limit=I ? 100 : 360;
        const float Y=170+66*I;
        assert(At(-800,Y).Read(I)==0 && At(2200,Y).Read(I)==Limit);
        for (int N=0; N<=Limit; ++N)
        {
            const Panel P=At(54+324.f*N/Limit,Y);
            const auto Picked=P.Pick(E);
            assert(Picked.Act==A::Slider && Picked.Index==I && Picked.Value==N && P.Read(I)==N);
            E.Set(I,Picked.Value);
            if (N==0 || N==Limit) Frame(P,E,0);
        }
    }
    const auto Sliders=Frame(At(206,170),E,-1);
    assert(Sliders.count("360°") && Sliders.count("100 %") && Sliders.count("Enter    Установить"));
    E.Reset();
    E.Palette=true;
    for (int I=0; I<36; ++I)
    {
        const auto P=At(78+(I%6)*55,156+(I/6)*40);
        const auto Picked=P.Pick(E);
        assert(Picked.Act==A::Color && Picked.Index==I);
        E.Sample(Picked.Index);
        assert(E.RGB()==Colors[I].RGB && Frame(P,E,500).count(Colors[I].Name));
    }
    assert(At(105,156).Pick(E).Act==A::None && At(84,375).Pick(E).Act==A::None);
    for (int I=0; I<6; ++I)
    {
        const auto P=At(134+164*(I%2),426+35*(I/2));
        const auto Picked=P.Pick(E);
        assert(Picked.Act==A::Coating && Picked.Index==I);
        E.Coat(Picked.Index);
        assert(E.Focus==36+I && Frame(P,E,500).count(Coats[I].Name));
    }
    const auto Paid=Frame(At(278,651),E,500);
    assert(Paid.count("500 ₽") && Paid.count("Enter    Купить") && Paid.count("#E06AA0"));
    assert(Frame(At(112,600),E,0).count("Бесплатно"));
    E.Comparing=true;
    const auto Before=Frame(At(204,604),E,500);
    assert(Before.count("#DCDAD3") && !Before.count("500 ₽") && !Before.count("#E06AA0"));
    assert(At(204,604).Pick(E).Act==A::Compare);
    for (float Y : {102.f,156.f,426.f,651.f}) assert(At(116,Y).Pick(E).Act==A::None);
    E.Close();
    assert(Frame(At(204,604),E,500).empty() && At(204,604).Pick(E).Act==A::None);
}

template<class State>
static void Print(const State& UI,int Charge,float Width=1280)
{
    Panel{Width,720}.Draw(UI,Charge,
        [](float X,float Y,float W,float H,unsigned Color,float Alpha)
        { std::cout<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Color<<'\t'<<Alpha<<'\n'; },
        [](const std::string& Name,float X,float Y,float Size,unsigned Color,float W,bool Center)
        { std::cout<<"text\t"<<Name<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Color<<'\t'<<W<<'\t'<<Center<<'\n'; });
}

int main(int Argc,char** Argv)
{
    if (Argc==1)
    {
        Check(1280,720);
        Check(1280,800);
        Check(2560,720);
        Studio S;
        S.Active=true;
        for (auto& E:S.Pages) E=Stock();
        Zones(S,1280,720);
        Zones(S,1680,720);
        Zones(S,1280,800);
        WheelCard(S,1280,720);
        WheelCard(S,1680,720);
        WheelCard(S,1280,800);
        std::cout<<"LacquerPanel OK, 866 slider values, 36 colors, 6 coatings, 5 zones, copy, charge, comparison\n";
        return 0;
    }
    if (std::string(Argv[1])=="--studio")
    {
        const int Width=Argc>2 ? std::stoi(Argv[2]) : 1280, Zone=Argc>3 ? std::stoi(Argv[3]) : 2;
        if (Width<1280 || Zone<0 || Zone>=5 || Argc>6) return 2;
        PosadkaStickers::Editor Stickers;
        Studio S;
        S.Open(PosadkaFixture::Read(Stickers));
        Zones(S,float(Width),720);
        const int Samples[]={27,4,13,4,13}, Finishes[]={2,4,1,4,1};
        for (int I=0; I<5; ++I)
        {
            S.Select(I);
            S.Page().Sample(Samples[I]);
            S.Page().Coat(Finishes[I]);
        }
        S.Select(Zone);
        S.Page().Palette=Argc<=5 || std::stoi(Argv[5])!=0;
        S.Page().Focus=S.Page().Palette ? Samples[Zone] : 3;
        S.Compare(Argc>4 && std::stoi(Argv[4])!=0);
        Print(S,S.Cost(),float(Width));
        return 0;
    }
    if ((Argc!=7 && Argc!=8 && Argc!=14) || std::string(Argv[1])!="--panel") return 2;
    Editor E=Stock();
    E.Sample(std::stoi(Argv[2]));
    E.Coat(std::stoi(Argv[3]));
    E.Palette=std::stoi(Argv[4])!=0;
    const int Charge=std::stoi(Argv[5]);
    E.Focus=std::stoi(Argv[6]);
    if (Argc==14)
        for (int I=0; I<6; ++I)
        {
            const int N=std::stoi(Argv[I+8]);
            if (N>=0) E.Set(I,N);
        }
    E.Comparing=Argc>=8 && std::stoi(Argv[7])!=0;
    Print(E,Charge);
}
