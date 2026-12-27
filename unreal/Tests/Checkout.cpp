// c++ -std=c++20 -O2 unreal/Tests/Checkout.cpp -o checkout
// ./checkout --panel "Карбоновый капот" 24500 11400 600 [yes|no|0.24]
#include "../Source/Posadka35/PosadkaCheckout.h"
#include <cassert>
#include <climits>
#include <iostream>
#include <vector>

using namespace PosadkaShop;
using Lines=std::vector<std::string>;

static Lines Layout(const Checkout& Shop,float W=1280,float H=720)
{
    struct Rect { float Left,Top,Right,Bottom; };
    const auto Bounds=[&](float X,float Y,float B,float D)
    {
        assert(B>0 && D>0 && X>=84 && X+B<=424 && Y>=0 && Y+D<=H);
        return Rect{X,Y,X+B,Y+D};
    };
    std::vector<Rect> Rows;
    Lines Captions;
    Shop.Draw(W,H,254,300,
        [&](float X,float Y,float B,float D,unsigned,float Alpha)
        {
            Bounds(X,Y,B,D);
            assert(Alpha>0 && Alpha<=1);
        },
        [&](const std::string& Name,float X,float Y,float Size,unsigned,float B,bool Center)
        {
            assert(!Name.empty() && Size>=14);
            Rect R=Bounds(Center ? X-B*.5f : X,Y-Size*.5f,B,Size);
            for (const auto& L : Rows)
                assert(L.Right<=R.Left || L.Left>=R.Right || L.Bottom<=R.Top || L.Top>=R.Bottom);
            Rows.push_back(R);
            Captions.push_back(Name);
            if (Name=="НЕТ" || Name=="К ДЕТАЛЯМ") assert(Shop.Pick(W,H,X,Y)==Choice::No);
            if (Name=="ДА" && Shop.Yes) assert(Shop.Pick(W,H,X,Y)==Choice::Yes);
        });
    return Captions;
}

static std::string After(const Lines& Captions,const char* Key)
{
    for (size_t I=1; I<Captions.size(); ++I)
        if (Captions[I-1]==Key) return Captions[I];
    return {};
}

static void Controls()
{
    Checkout S;
    const auto At=[&](float X,float Y){ return S.Pick(1280,720,X,Y); };
    assert(!S.Active() && !S.Installing() && Layout(S).empty() && At(254,248)==Choice::None);
    S.Show("Карбоновый капот",24500,11400,600);
    assert(S.Active() && !S.Installing() && S.Yes);
    S.Move();
    assert(!S.Yes && At(254,248)==Choice::Yes && At(254,300)==Choice::No);
    S.Move();
    S.Tick(2.);
    assert(S.Yes && S.Active());
    // Границы включены слева/сверху, зазор между кнопками и кузов справа неактивны.
    assert(At(146,226)==Choice::None && At(147,226)==Choice::Yes);
    assert(At(360,269)==Choice::Yes && At(361,269)==Choice::None);
    assert(At(254,270)==Choice::None && At(254,277)==Choice::None);
    assert(At(147,278)==Choice::No && At(360,321)==Choice::No);
    assert(At(147,322)==Choice::None && At(640,350)==Choice::None);
    assert(S.Pick(1280,800,254,248)==Choice::None && S.Pick(1280,800,254,288)==Choice::Yes);
    const auto Bill=Layout(S);
    assert(Layout(S,2560,720)==Bill && Layout(S,1280,800)==Bill);
    assert(After(Bill,"На счету")=="24 500 ₽" && After(Bill,"Стоимость")=="12 000 ₽");
    assert(After(Bill,"Скидка")=="-600 ₽" && After(Bill,"К оплате")=="11 400 ₽");
    assert(After(Bill,"Останется")=="13 100 ₽");
    S.Cancel();
    assert(!S.Active() && At(254,300)==Choice::None);

    S.Show("Задний бампер",5900,6200,0);
    assert(!S.Yes && S.Active());
    S.Move();
    assert(!S.Yes && At(254,248)==Choice::None && At(254,300)==Choice::No);
    S.Install("Задний бампер");
    assert(!S.Installing());
    const auto Short=Layout(S);
    assert(After(Short,"ДА")=="К ДЕТАЛЯМ");
    assert(After(Short,"Не хватает")=="300 ₽" && After(Short,"Скидка").empty());
    S.Show("Задний бампер",6200,6200,0);
    assert(S.Yes && After(Layout(S),"Останется")=="0 ₽");
    S.Install("Задний бампер");
    assert(S.Active() && S.Installing() && !S.Yes);
    S.Move();
    S.Show("Новый заказ",12000,1800,0);
    S.Tick(-1.);
    S.Tick(.24);
    assert(!S.Yes && At(254,248)==Choice::None && At(254,300)==Choice::None);
    assert(After(Layout(S),"УСТАНОВКА…")=="Задний бампер");
    S.Tick(.239);
    assert(S.Active() && S.Installing());
    S.Tick(.001);
    assert(!S.Active() && !S.Installing() && Layout(S).empty());
    S.Install("Штатный капот");
    assert(S.Installing());
    for (int I=0; I<48; ++I) S.Tick(.01f);
    assert(!S.Active());
    S.Show("Комплект",INT_MAX,INT_MAX,INT_MAX);
    assert(After(Layout(S),"Стоимость")=="4 294 967 294 ₽");
    assert(Checkout::Rub(-1000)=="-1 000 ₽" && Checkout::Rub(999)=="999 ₽");
}

int main(int Argc,char** Argv)
{
    if (Argc==1)
    {
        Controls();
        std::cout<<"Checkout OK, modal buttons, balances, discount, insufficient funds, 480 ms fitting\n";
        return 0;
    }
    if ((Argc!=6 && Argc!=7) || std::string(Argv[1])!="--panel") return 2;
    Checkout Shop;
    Shop.Show(Argv[2],std::stoi(Argv[3]),std::stoi(Argv[4]),std::stoi(Argv[5]));
    const std::string Mode=Argc==7 ? Argv[6] : "yes";
    if (Mode=="no") Shop.Move();
    else if (Mode!="yes")
    {
        Shop.Install(Argv[2]);
        Shop.Tick(std::stod(Mode));
    }
    Shop.Draw(1280,720,-1,-1,
        [](float X,float Y,float W,float H,unsigned Color,float Alpha)
        { std::cout<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Color<<'\t'<<Alpha<<'\n'; },
        [](const std::string& Name,float X,float Y,float Size,unsigned Color,float W,bool Center)
        { std::cout<<"text\t"<<Name<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Color<<'\t'<<W<<'\t'<<Center<<'\n'; });
}
