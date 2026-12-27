// c++ -std=c++20 -O2 unreal/Tests/RidePanel.cpp -o ride
// ./ride --panel 75 4 8 12 4 6 1 -1 0 84 [предел арки в мм]
// Шесть настроек, строка, руль, сравнение, текущее положение в мм.
#include "../Source/Posadka35/PosadkaRidePanel.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace PosadkaStance;
using A=Action;

static void Controls()
{
    Setup S;
    const auto At=[&](float X, float Y, bool Compare=false)
    {
        return Panel{1280,720,X,Y}.Pick(S,0,0,Compare,170);
    };
    const int Left[]={50,-10,20,20,20,20}, Right[]={170,10,0,0,0,0};
    for (int I=0; I<6; ++I)
    {
        const float Y=191+72*I;
        auto Title=At(256,Y-40);
        assert(Title.Command==A::Focus && Title.Row==I);
        assert(Panel::ValueAt(I,-500)==Left[I] && Panel::ValueAt(I,1600)==Right[I]);
        // Каждое деление достижимо мышью и клавиатурой, включая ноль наклона.
        int Count=std::abs(Right[I]-Left[I]);
        S.Value[I]=Left[I];
        assert(Panel::Step(S,I,-1)==Left[I]);
        for (int J=0; J<=Count; ++J)
        {
            const float X=116+280.f*J/Count;
            const auto H=At(X,Y);
            assert(H.Command==A::Slide && H.Row==I && H.Value==S.Value[I]);
            assert(S.Valid());
            // Центр голубого бегунка и наведение мыши должны совпасть во
            // всех положениях, включая четыре шкалы с обратным ходом.
            int Matches=0;
            Panel{1280,720}.Draw(S,I,0,false,170,
                [&](float U,float V,float W,float D,unsigned Color,float)
                {
                    if (Color==0x41ceff && W==14 && std::abs(U+W/2-X)<.001f &&
                        std::abs(V+D/2-Y)<.001f) ++Matches;
                },[](auto&&...){});
            assert(Matches==1);
            const int Previous=S.Value[I];
            S.Value[I]=Panel::Step(S,I,1,true);
            if (J<Count) assert(Panel::Step(S,I,-1,true)==Previous);
        }
        assert(S.Value[I]==Right[I] && Panel::Step(S,I,1)==Right[I]);
    }
    assert(Panel::Step(S,0,-1)==164 && Panel::Step(S,0,-1,true)==169);
    S.Value[0]=53;
    assert(Panel::Step(S,0,-1)==50);
    for (int I=0; I<3; ++I)
    {
        const auto H=At(186+I*96,590);
        assert(H.Command==A::Steer && H.Value==I-1);
    }
    assert(At(368,665).Command==A::Reset);
    assert(At(200,665).Command==A::Compare);
    assert(At(750,665).Command==A::View);
    assert(At(910,665).Command==A::Apply);
    assert(At(1099,665).Command==A::Close);
    assert(At(85,66).Command==A::Block && At(427,66).Command==A::None);
    assert(At(218,665,true).Command==A::Compare);
    for (float Y : {72.f,148.f,590.f,665.f}) assert(At(350,Y,true).Command==A::Block);
    assert(At(640,350,true).Command==A::None);
    for (float X : {750.f,910.f,1099.f}) assert(At(X,665,true).Command==A::None);
    assert(At(390,551).Row==5 && At(390,551).Value==0);
    assert(At(116,551).Row==5 && At(116,551).Value==20);
}

static void Guidance()
{
    Setup S{{120,1,7,9,3,4}};
    const auto Initial=S;
    ArchGuide G;
    assert(!G.Align(S) && S==Initial);
    G.Clearance=71;
    G.Ready=true;
    G.Axle={{{-8,80,4},{6,103,10}}};
    for (float Width:{1280.f,1720.f,2560.f}) for (float Height:{720.f,800.f})
    {
        const float Y=(Height-720)*.5f+665;
        const Panel P{Width,Height,Width-710,Y,G};
        const Panel Normal{Width,Height,P.X,Y};
        assert(P.Pick(S,3,0,false,120).Command==A::Align);
        assert(P.Pick(S,3,0,true,120).Command==A::None);
        assert(Normal.Pick(S,3,0,false,120).Command==A::None);
        std::set<std::string> Labels;
        const auto H=P.Draw(S,3,0,false,120,[](auto...){},
            [&](const std::string& Text,auto...){Labels.insert(Text);});
        assert(H.Command==A::Align && Labels.count("F    Подогнать по аркам"));
        assert(Labels.count("120 мм  ·  просвет 71 мм"));
        assert(Labels.count("+80 мм  ·  выступ 8 мм"));
        assert(Labels.count("+103 мм  ·  до арки 6 мм"));
    }
    assert(G.Align(S) && (S==Setup{{120,1,4,10,3,4}}));
}

static void Layout(float Width,float Height,bool Comparing,double Actual,double Limit=0)
{
    Setup S{{65,10,20,0,20,10}};
    std::set<std::string> Captions;
    const float Top=(Height-720)*.5f+66;
    const Panel P{Width,Height,228,Top+72+2*72+53};
    const auto Bounds=[&](float X,float Y,float W,float H)
    {
        assert(X>=85 && X+W<=Width-85 && Y>=Top && Y+H<=Height && W>0 && H>0);
        assert(X+W<=427 || (X>=Width-601 && Y>=Top+578 && Y+H<=Top+620));
    };
    const auto Hit=P.Draw(S,2,1,Comparing,Actual,
        [&](float X,float Y,float W,float H,unsigned,float Alpha)
        {
            Bounds(X,Y,W,H);
            assert(Alpha>0 && Alpha<=1);
        },
        [&](const std::string& Name,float X,float Y,float Size,unsigned,float W,bool Center)
        {
            assert(!Name.empty() && Size>=14);
            Captions.insert(Name);
            Bounds(Center ? X-W/2 : X,Y-Size/2,W,Size);
        },Limit);
    const auto Pick=P.Pick(S,2,1,Comparing,Actual);
    assert(Hit.Command==Pick.Command && Hit.Row==Pick.Row && Hit.Value==Pick.Value);
    if (Comparing)
    {
        assert(Captions.count("До изменений") && !Captions.count("Просвет"));
        return;
    }
    assert(Hit.Command==A::Slide && Hit.Row==2 && Hit.Value==12);
    for (const auto* Text : {"Просвет","Наклон","Колея спереди","Колея сзади","Развал спереди","Развал сзади",
                             "65 мм","Нос вниз  1,4°","+85 мм","0 мм","−11,5°","−5,7°"})
        assert(Captions.count(Text));
    assert(bool(Captions.count("Предел арки    79 мм"))==(Limit>70));
    assert(bool(Captions.count("Высота сейчас    79 мм"))==(Actual>70 && Limit<70));
    assert(Captions.count("Tab    Ракурс"));
    assert((Panel{Width,Height,Width-472,Top+595}.Pick(S,2,1,false,Actual).Command==A::View));
    S.Value[1]=-10;
    assert(Panel::Reading(S,1)=="Нос вверх  1,4°");
}

int main(int Argc,char** Argv)
{
    if (Argc==1)
    {
        Controls();
        Guidance();
        Layout(1280,720,false,65.4);
        Layout(1280,800,false,79.1);
        Layout(1720,720,false,79.1,79.1);
        Layout(1280,720,false,65.4,79.1);
        Layout(1720,720,true,79.1);
        std::cout<<"RidePanel OK, all 226 slider positions, steering, reset, comparison, clearance\n";
        return 0;
    }
    if ((Argc!=12 && Argc!=13) || std::string(Argv[1])!="--panel") return 2;
    Setup S;
    for (int I=0; I<6; ++I) S.Value[I]=std::stoi(Argv[2+I]);
    const int Focus=std::stoi(Argv[8]), Steer=std::stoi(Argv[9]), Compare=std::stoi(Argv[10]);
    const double Clearance=std::stod(Argv[11]), Limit=Argc==13 ? std::stod(Argv[12]) : 0.;
    if (!S.Valid() || Focus<0 || Focus>=6 || Steer<-1 || Steer>1 || Compare<0 || Compare>1 ||
        !std::isfinite(Clearance) || !std::isfinite(Limit)) return 2;
    Panel{1280,720}.Draw(S,Focus,Steer,Compare!=0,Clearance,
        [](float X,float Y,float W,float H,unsigned Color,float Alpha)
        { std::cout<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Color<<'\t'<<Alpha<<'\n'; },
        [](const std::string& Name,float X,float Y,float Size,unsigned Color,float W,bool Center)
        { std::cout<<"text\t"<<Name<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Color<<'\t'<<W<<'\t'<<Center<<'\n'; },Limit);
}
