// c++ -std=c++20 -O2 unreal/Tests/Reveal.cpp -o /tmp/Reveal
// node tools/test/unreal-style.mjs /tmp/Reveal
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaLacquerPanel.h"
#include "ReadCatalog.h"
#include <limits>

using namespace PosadkaStyle;

static void CheckCard(const Catalog& Menu,float W,Rise Frame)
{
    Card Hud{W,720,451,208+Frame.Offset};
    Hud.Entrance=Frame;
    bool Arrow=false,Logo=false;
    int Rims=0;
    const auto Hit=Hud.Draw(Menu,"",
        [&](float X,float Y,float,float,unsigned,float Alpha)
        {
            assert(Alpha>0 && Alpha<=Frame.Alpha);
            if (X==431 && std::abs(Y-206-Frame.Offset)<.001) Arrow=true;
        },
        [](auto...){},
        [&](int Id,float,float Y,auto...)
        {
            if (Id>=Card::FirstRim)
            {
                assert(Id==Card::FirstRim+Rims);
                const int Row=Rims ? (Rims+1)/3 : 0;
                assert(std::abs(Y-76-Row*RimCards::Step-Frame.Offset)<.001);
                ++Rims;
                return;
            }
            Logo=true;
            assert(std::abs(Y-174-Frame.Offset)<.001);
        });
    assert(Rims==(Frame.Alpha>0 ? RimCards::Count : 0));
    assert(Hit.Command==Hud.Pick(Menu).Command);
    assert(Arrow==(Frame.Alpha>0) && Logo==Arrow);
    assert(Hit.Command==(Arrow ? Action::NextOption : Action::None));
    Hud.Y=208;
    if (Frame.Offset>3) assert(Hud.Pick(Menu).Command==Action::None);
}

static void CheckPaint(const PosadkaLacquer::Studio& Studio,float W,Rise Frame)
{
    using A=PosadkaLacquer::Action;
    PosadkaLacquer::Panel Hud{W,720,216,194+Frame.Offset,Frame};
    if (!Frame.Alpha)
    {
        assert(!Hud.InPanel(Studio) && Hud.Pick(Studio).Act==A::None);
        return;
    }
    bool Track=false;
    const auto Hit=Hud.Draw(Studio,0,
        [&](float X,float Y,float,float,unsigned,float Alpha)
        {
            if (X==54 && std::abs(Y-189-Frame.Offset)<.001) Track=true;
            assert(Alpha>0 && Alpha<=Frame.Alpha);
        },[](auto...){});
    assert(Track && Hit.Act==A::Slider && Hit.Index==0 && Hit.Value==180);
    assert(Hud.Pick(Studio).Act==Hit.Act && Hud.Pick(Studio).Value==Hit.Value);
    Hud.X=450;
    Hud.Y=51+Frame.Offset;
    assert(Hud.InPanel(Studio) && Hud.Pick(Studio).Act==A::Zone);
    Hud.Y=51;
    if (Frame.Offset>2) assert(Hud.Pick(Studio).Act==A::None);
    Hud.X=W-400;
    Hud.Y=655+Frame.Offset;
    if (Hud.Y<720) assert(Hud.Pick(Studio).Act==A::CopyBody);
}

int main()
{
    PosadkaStickers::Editor Stamps;
    Catalog Menu=PosadkaFixture::Read(Stamps);
    PosadkaLacquer::Studio Studio;
    Studio.Open(Menu);
    Studio.Select(1);
    Menu.Do(Action::OpenWheels);
    for (int Rate:{24,30,60,144})
    {
        Reveal Motion;
        Motion.Tick(0,Menu,false);
        for (int I=0;I<=Rate;++I)
        {
            const auto Frame=Motion.Part;
            for (float W:{1280.f,1680.f}) CheckCard(Menu,W,Frame);
            Motion.Tick(1./Rate,Menu,false);
            assert(Motion.Part.Alpha>=Frame.Alpha && Motion.Part.Offset<=Frame.Offset);
            if (I>=Rate*.42) assert(Frame.Alpha==1 && Frame.Offset==0);
        }
        Motion.Tick(0,Menu,true);
        for (int I=0;I<=Rate;++I)
        {
            const auto Frame=Motion.Paint;
            for (float W:{1280.f,1680.f}) CheckPaint(Studio,W,Frame);
            Motion.Tick(1./Rate,Menu,true);
            assert(Motion.Paint.Alpha>=Frame.Alpha && Motion.Paint.Offset<=Frame.Offset);
            if (I>=Rate*.46) assert(Frame.Alpha==1 && Frame.Offset==0);
        }
    }
    Reveal Motion;
    Motion.Tick(.46*.42,Menu,true);
    assert(std::abs(Motion.Paint.Alpha-.35)<.001 && std::abs(Motion.Paint.Offset-16)<1);
    Motion.Tick(.46*.34,Menu,true);
    assert(std::abs(Motion.Paint.Alpha-.86)<.001 && Motion.Paint.Offset<.001);
    Motion.Tick(.18,Menu,false);
    const auto Partial=Motion.Part;
    Menu.Do(Action::NextOption);
    Motion.Tick(std::numeric_limits<double>::quiet_NaN(),Menu,false);
    assert(Motion.Part.Alpha==Partial.Alpha && Motion.Part.Offset==Partial.Offset);
    Motion.Tick(.24,Menu,false);
    assert(Motion.Part.Alpha==1 && !Motion.Part.Offset);
    Menu.Do(Action::Magnify);
    Motion.Tick(0,Menu,false);
    assert(Motion.Part.Alpha==1);
    Menu.Do(Action::Magnify);
    Motion.Tick(0,Menu,false);
    assert(!Motion.Part.Alpha);
    Menu.Do(Action::OpenWrap);
    Motion.Tick(0,Menu,false);
    assert(Motion.Part.Alpha==1 && !Motion.Part.Offset);
    Menu.Close();
    Motion.Tick(0,Menu,false);
    assert(Motion.Part.Alpha==1 && Motion.Paint.Alpha==1);
    std::cout<<"Reveal OK: catalog and paint, 24/30/60/144 fps, pointer and HUD\n";
}
