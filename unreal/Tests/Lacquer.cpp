// Мастерская без UE. Целочисленные шкалы должны сохранять точность исходного RGB.
#include "../Source/Posadka35/PosadkaLacquer.h"
#include <cassert>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <set>
#include <string_view>

using namespace PosadkaLacquer;

static constexpr std::array<int,3> Factory{15,61,100};

static void Limits()
{
    static_assert(Mix{}.Valid() && Mix{}.Empty());
    static_assert(Mix{0}.Valid() && !Mix{0}.Empty());
    static_assert(Mix{0xffffff,{0,100,0}}.Valid());
    static_assert(!Mix{0x1000000}.Valid() && !Mix{-2}.Valid());
    static_assert(!Mix{-1,{0,-1,100}}.Valid() && !Mix{0,{-1,-1,0}}.Valid());
    static_assert(!Mix{-1,{0,101,0}}.Valid() && !Mix{-1,{0,0,-2}}.Valid());
    for (int H=0; H<=360; ++H)
    {
        assert(FromHSV(H,0,50)==0x808080);
        assert(FromHSV(H,100,0)==0);
        assert(FromHSV(H,0,100)==0xffffff);
    }
    const int Wheel[]={0xff0000,0xffff00,0x00ff00,0x00ffff,0x0000ff,0xff00ff,0xff0000};
    for (int I=0; I<7; ++I) assert(FromHSV(I*60,100,100)==Wheel[I]);
    assert(FromHSV(-4,112,101)==0xff0000 && FromHSV(371,100,100)==0xff0000);
    assert(FromHSV(20,-8,107)==0xffffff && FromHSV(142,33,-100)==0);
}

static void Material()
{
    for (int I=0;I<int(Coats.size());++I) assert(PearlStrength(Coats[I].Surface)==(I==2 ? 1. : 0.));
    assert(PearlStrength(Mix{}.Surface)==0. && PearlStrength({45,78,0})==0.);
    assert(PearlStrength({56,78,100})==.5 && PearlStrength({45,63,100})==.5);
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-12;};
    const auto Gloss=Parameters({0,100,100}), Matte=Parameters({100,0,0});
    assert(Near(Gloss[0],.05) && Gloss[1]==0 && Gloss[2]==1 && Near(Gloss[3],.04) && Gloss[4]==0);
    assert(Near(Matte[0],.90) && Matte[1]==1 && Matte[2]==0 && Near(Matte[3],.58) && Matte[4]==0);
    assert(Parameters({-1,120,150})==Gloss && Parameters({105,-10,-1})==Matte);
    assert(Near(Parameters(Coats[1].Surface)[4],.885));
    assert(Near(Parameters({90,50,75})[4],.9*.352*1.18));
    for (int I=0; I<=100; ++I)
    {
        const auto P=Parameters({I,I,100-I});
        for (const double V:P) assert(std::isfinite(V) && V>=0 && V<=1);
        assert(Near(P[0],.90-.0085*I) && Near(P[1],.01*I) && Near(P[2],1.-.01*I));
        if (I) assert(P[3]<=Parameters({I,I-1,0})[3]);
    }
}

static void ExactRGB()
{
    std::set<int> Unique;
    Editor E;
    for (int I=0; I<int(Colors.size()); ++I)
    {
        const int ColorRGB=Colors[I].RGB;
        assert(*Colors[I].Name && Unique.insert(ColorRGB).second);
        E.Open({},ColorRGB,Factory);
        E.Sample(I);
        assert(E.Active && E.RGB()==ColorRGB && !E.Pending() && E.Draft.Empty());
        const auto Marks=E.Value;
        for (int J=0; J<6; ++J)
        {
            E.Set(J,Marks[J] ? 0 : 35);
            assert(E.Pending() && E.Draft.Valid());
            E.Set(J,Marks[J]);
            assert(!E.Pending() && E.Draft.Empty() && E.RGB()==ColorRGB);
        }
        E.Sample((I+7)%36);
        E.Coat(I%6);
        assert(E.Draft.Tint==Colors[(I+7)%36].RGB && E.Draft.Surface==Coats[I%6].Surface);
        for (int J=5; J>=0; --J) E.Set(J,Marks[J]);
        assert(E.Value==Marks && !E.Pending() && E.RGB()==ColorRGB);
    }
    assert(Unique.size()==36 && Coats.size()==6);
    assert(std::string_view(Colors[0].Name)=="Слоновая кость" && Colors[0].RGB==0xdcdad3);
    assert(std::string_view(Coats[3].Name)=="Мат" && Coats[3].Surface[1]==15);
    assert(std::string_view(Coats[5].Name)=="Хром" && Coats[5].Surface[1]==96);

    // У серого цвет не меняется до увеличения насыщенности. При нулевой
    // яркости сохраняем обе настройки, в том числе переход через 360°.
    E.Open({},0x808080,Factory);
    E.Set(0,240);
    assert(!E.Pending() && E.Value[0]==240 && E.RGB()==0x808080);
    E.Set(1,100);
    assert(E.Pending() && E.RGB()==0x000080);
    E.Set(1,0);
    assert(!E.Pending() && E.RGB()==0x808080 && E.Value[0]==240);
    E.Open({},0,Factory);
    E.Set(0,120);
    E.Set(1,100);
    assert(!E.Pending() && !E.RGB());
    E.Set(2,100);
    assert(E.RGB()==0x00ff00);
    E.Set(0,360);
    assert(E.RGB()==0xff0000);
    E.Set(2,0);
    assert(!E.Pending() && E.Draft.Empty());
    E.Open({},0xff0000,Factory);
    E.Set(0,360);
    assert(!E.Pending() && E.Value[0]==360);
    E.Set(0,181);
    E.Set(0,0);
    assert(!E.Pending());
}

static void ExistingMix()
{
    Editor E;
    const Mix Installed{0x1f394e,Coats[2].Surface};
    E.Open(Installed,Colors[0].RGB,Factory);
    assert(E.OriginalRGB()==Installed.Tint && E.RGB()==Installed.Tint);
    const auto Base=E.Value;
    for (int J=0; J<6; ++J)
    {
        E.Set(J,-999);
        assert(E.Value[J]==0 && E.Draft.Valid());
        E.Set(J,999);
        assert(E.Value[J]==(J ? 100 : 360) && E.Draft.Valid());
        E.Set(J,Base[J]);
        assert(!E.Pending() && E.Draft==Installed);
    }
    E.Sample(0);
    assert(E.Draft.Tint==-1 && E.Draft.Surface==Installed.Surface);
    for (int J=0; J<3; ++J) E.Set(J+3,Factory[J]);
    assert(E.Pending() && E.Draft.Empty());
    E.Reset();
    assert(!E.Pending() && E.Value==Base && E.Draft==Installed);
    E.Palette=true;
    E.Coat(4);
    E.Sample(19);
    const auto Preview=E.Draft;
    E.Comparing=true;
    E.Set(1,77);
    E.Sample(1);
    E.Coat(2);
    E.Step(1,0);
    E.Reset();
    assert(E.Pending() && E.Draft==Preview && E.Original==Installed && E.Focus==19);
    E.Comparing=false;
    E.Set(-1,0);
    E.Set(6,100);
    E.Sample(36);
    E.Coat(-1);
    assert(E.Draft==Preview);
    E.Close();
    E.Set(0,9);
    E.Sample(3);
    E.Coat(1);
    assert(!E.Active && !E.Comparing && !E.Palette && !E.Pending() && E.Drag==-1 && E.Draft.Empty());
    E.Open({-4},0,Factory);
    assert(!E.Active);
    E.Open({},0xffffff,{0,-1,0});
    assert(!E.Active);
}

static void Navigation()
{
    Editor E;
    E.Open({},0x347c5c,Factory);
    E.Step(1,0);
    assert(!E.Focus && !E.Pending());
    E.Palette=true;
    E.Step(-1,0);
    E.Step(0,-1);
    assert(!E.Focus && !E.Pending());
    for (int I=0; I<6; ++I)
    {
        E.Sample(30+I);
        E.Step(0,1);
        const int Col=I/3;
        assert(E.Focus==36+Col && E.Draft.Surface==Coats[Col].Surface && E.RGB()==Colors[30+I].RGB);
        E.Step(0,-1);
        assert(E.Focus==31+3*Col && E.RGB()==Colors[E.Focus].RGB);
    }
    E.Coat(0);
    E.Step(1,0);
    E.Step(0,1);
    E.Step(0,1);
    assert(E.Focus==41 && E.Draft.Surface==Coats[5].Surface);
    E.Step(0,1);
    E.Step(1,0);
    assert(E.Focus==41);
    E.Step(-1,0);
    assert(E.Focus==40 && E.Draft.Surface==Coats[4].Surface);
    E.Sample(4);
    E.Step(1,0);
    E.Step(0,1);
    assert(E.Focus==11 && E.RGB()==Colors[11].RGB);
}

// Данные для tools/test/unreal-lacquer.mjs. Имена и числа разделены табуляцией.
static void Palette()
{
    Editor E;
    for (const auto& C:Colors)
    {
        E.Open({},C.RGB,Factory);
        std::cout<<C.Name<<'\t'<<C.RGB<<'\t'<<E.Value[0]<<'\t'<<E.Value[1]<<'\t'<<E.Value[2]<<'\n';
    }
    std::cout<<std::setprecision(17);
    for (const auto& C:Coats)
    {
        std::cout<<C.Name;
        for (int V:C.Surface) std::cout<<'\t'<<V;
        for (double V:Parameters(C.Surface)) std::cout<<'\t'<<V;
        std::cout<<'\n';
    }
}

static void CheckHSV()
{
    std::uint32_t R=42;
    for (int I=0; I<12000; ++I)
    {
        R=1664525u*R+1013904223u;
        const int H=R%361, S=(R/361)%101, V=(R/36461)%101;
        std::cout<<H<<'\t'<<S<<'\t'<<V<<'\t'<<FromHSV(H,S,V)<<'\n';
    }
    // Весь диапазон sRGB8 проверяем на стороне C++ без вывода 16 млн строк.
    Editor E;
    for (int I=0; I<=0xffffff; ++I)
    {
        assert(Detail::Join(Detail::Split(I))==I);
        if (I%229) continue;
        E.Open({},I,Factory);
        const auto Start=E.Value;
        E.Sample(I%36);
        E.Coat(I%6);
        for (int J=0; J<6; ++J) E.Set(J,Start[J]);
        assert(E.RGB()==I && !E.Pending());
    }
}

int main(int Argc,char** Argv)
{
    if (Argc==2 && std::string_view(Argv[1])=="--palette") { Palette(); return 0; }
    if (Argc==2 && std::string_view(Argv[1])=="--hsv") { CheckHSV(); return 0; }
    if (Argc!=1) return 1;
    Limits();
    Material();
    ExactRGB();
    ExistingMix();
    Navigation();
    std::cout<<"Lacquer OK: 36 colours, 6 finishes, HSV, paint parameters, exact restoration and navigation\n";
}
