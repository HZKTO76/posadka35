// Подайте настоящий каталог через node tools/test/unreal-style.mjs ./cursor
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaPartsTour.h"
#include "../Source/Posadka35/PosadkaWheelPath.h"
#include <set>
#include <fstream>

namespace
{
using namespace PosadkaRail;
using PosadkaOrbit::Camera;
using PosadkaStyle::Action;
using PosadkaStyle::Card;
using PosadkaStyle::Catalog;

void CheckTour(Catalog C, double Rate)
{
    const auto Saved=C.Installed;
    const int Expected[]={Headlight,FrontRim,Spoiler};
    Cursor K;
    WheelPath Wheel;
    Camera Rig;
    PosadkaStyle::Reveal Entrance;
    PartsTour Tour;
    Tour.Running=true;
    int Opened=0,Previews=0,WheelSteps=0,Rims=0;
    constexpr double Finish=36.60;
    const double Dt=1./Rate;
    for (int I=0; I<int((Finish+1.5)*Rate); ++I)
    {
        const auto E=Tour.Advance(Dt);
        if (E.At>0)
        {
            assert(Tour.Elapsed>=E.At-1.e-8 && Tour.Elapsed<E.At+Dt+1.e-8);
            assert(!Rig.Flying() && Entrance.Part.Alpha==1);
            if (Wheel.Active() && !C.Editing) assert(Wheel.Pointer.ShowLabel);
        }
        if (E.Arrow>=0)
        {
            assert(!C.Editing && C.PinMode && !Wheel.Active() && K.Step(C,E.Arrow));
            Rig.Look(K.ViewFor(C));
        }
        else if (E.Action==Action::TogglePins)
        {
            C.Do(E.Action);
            K.Release();
            if (C.PinMode)
            {
                assert(K.Focus(C,Hood,false));
                Rig.Look(K.ViewFor(C));
            }
            else Rig.Home();
        }
        else if (E.Action==Action::Open)
        {
            assert(Opened<3 && K.Index==Expected[Opened] && C.PinMode && !C.Editing);
            bool CatalogOpen=K.Axle<0;
            if (!CatalogOpen)
            {
                assert(K.Axle==0);
                if (!Wheel.Active())
                {
                    assert(WheelSteps==0 && Wheel.Enter(C,K));
                    assert(!Wheel.Inner() && Wheel.Item==0);
                }
                else if (WheelSteps==1)
                {
                    assert(Wheel.Confirm(C)==WheelPath::Command::Move && Wheel.Inner());
                }
                else
                {
                    assert(WheelSteps==2 && Wheel.Confirm(C)==WheelPath::Command::Catalog);
                    CatalogOpen=true;
                    C.Target=PosadkaStyle::Axle::Front;
                }
                ++WheelSteps;
                Rig.Look(Wheel.Plan(C));
            }
            if (CatalogOpen)
            {
                C.Do(E.Action,Wheel.Active() ? Wheel.Pointer.Section : K.Section);
                assert(C.Editing && C.Section==K.Section);
                Rig.ShowCard(true);
                Rig.Look(C.View());
                ++Opened;
            }
        }
        else if (E.Action==Action::NextOption)
        {
            const auto Before=C.Visible();
            C.Do(E.Action);
            assert(C.Editing && C.Visible()!=Before);
            if (Wheel.Active())
            {
                assert(Wheel.Inner() && C.Current().Id=="rims" && C.Target==PosadkaStyle::Axle::Front);
                assert(C.Visible().at("rims")!=Before.at("rims"));
                assert(C.Visible().at("rims.rear")==Saved.at("rims.rear"));
                ++Rims;
            }
            Rig.Look(C.View());
            ++Previews;
        }
        else if (E.Action==Action::Close)
        {
            if (C.Editing)
            {
                C.Do(E.Action);
                Rig.ShowCard(false);
                if (Wheel.Active()) assert(Wheel.Inner() && WheelSteps==3 && Rims==2);
            }
            else
            {
                assert(Wheel.Active() && K.Index==FrontRim);
                Wheel.Back(C);
                assert(!Wheel.Inner() && Wheel.Active()==(WheelSteps==4));
            }
            if (K.Index==FrontRim) ++WheelSteps;
            Rig.Look(Wheel.Active() ? Wheel.Plan(C) : K.ViewFor(C));
            assert(!C.Editing && C.Visible()==Saved);
        }
        else assert(E.Action==Action::None);
        const auto Shot=Rig.Tick(Dt);
        Entrance.Tick(Dt,C,false);
        if (Wheel.Active() && !C.Editing)
        {
            std::vector<PosadkaPins::Mark> Marks;
            auto Hub=C.WheelCenters[0];
            Hub.Y+=C.Lateral(1,false)+C.Ride.Track(false);
            Wheel.Project(C,Shot,Rig,1280,720,Dt,Hub,Marks);
            assert(!Marks.empty() && Wheel.Pointer.Selected==0);
        }
        else if (K.Active() && !C.Editing)
            K.Animate(PosadkaPins::Project(C.Points(),Shot,1280,720,K.Section,K.Axle,Rig.Flying()),Dt,Rig);
        assert(C.Installed==Saved);
    }
    assert(!Tour.Running && !C.Editing && !C.PinMode && !K.Active());
    assert(!Wheel.Active() && WheelSteps==6 && Rims==2 && !Rig.Flying());
    assert(Opened==3 && Previews==5 && C.Installed==Saved);
    assert(Tour.Elapsed>=Finish-1.e-8 && Tour.Elapsed<Finish+Dt+1.e-8);
    std::cout<<"PartsTour OK: "<<Rate<<" fps, "<<Tour.Elapsed<<" s, "<<Rims<<" rim previews\n";
}

void Traverse(const Catalog& C)
{
    const auto Anchors=C.Points();
    for (int I=0; I<Count; ++I)
    for (int J=1; J<Count; ++J)
    {
        if (I==J) continue;
        Camera Rig;
        Cursor K;
        if (I)
        {
            assert(K.Focus(C,I,false));
            Rig.Look(K.ViewFor(C));
            Rig.Tick(2.);
        }
        assert(K.Focus(C,J,false));
        Rig.Look(K.ViewFor(C));
        do
        {
            const auto Shot=Rig.Tick(1./60);
            const auto Pins=PosadkaPins::Project(Anchors,Shot,1280,720,K.Section,K.Axle,Rig.Flying());
            K.Animate(Pins,1./60,Rig);
            assert(K.Selected==0 && K.X>=23 && K.X<=1257 && K.Y>=30 && K.Y<=624);
        }
        while (Rig.Flying());
    }
}

void Cycle(const Catalog& C, int Direction)
{
    Cursor K;
    assert(K.Focus(C,Hood,false));
    std::set<bool> Sides;
    for (int I=0; I<14; ++I)
    {
        assert(K.Step(C,Direction));
        if (K.Index==Skirt) Sides.insert(K.Flip);
    }
    assert(Sides.size()==2);
    assert(!K.Step(C,-1) && !K.Step(C,4));
    assert(!K.Focus(C,-1,false) && !K.Focus(C,Count,false));
    K.Release();
    assert(!K.Active() && K.Section==-1 && K.Selected==-1);
}

void Check(Catalog& C, bool Flip, int Rate)
{
    const auto Saved=C.Installed;
    Camera Rig;
    Cursor K;
    auto FrameWithPins=[&](double Dt)
    {
        const auto S=Rig.Tick(Dt);
        const auto Marks=PosadkaPins::Project(C.Points(),S,1280,720,K.Section,K.Axle,Rig.Flying());
        K.Animate(Marks,Dt,Rig);
        assert(K.Selected==0 && K.X>=23 && K.X<=1257 && K.Y>=30 && K.Y<=624);
        if (Rig.Progress()<.84) assert(!K.ShowLabel);
        return Marks;
    };
    int CountFrames=0;
    for (int I=1; I<Count; ++I)
    {
        Cursor Hovered;
        assert(K.Focus(C,I,Flip));
        Rig.Look(K.ViewFor(C));
        for (int J=0; J<Rate*2; ++J)
        {
            FrameWithPins(1./Rate);
            ++CountFrames;
            if (!Rig.Flying() && K.Elapsed>.3) break;
        }
        assert(!Rig.Flying());
        const auto Marks=FrameWithPins(0);
        assert(K.Selected==0);
        const auto& M=Marks.front();
        assert(M.Section==K.Section && M.Axle==K.Axle);
        assert(std::hypot(M.X-K.X,M.Y-K.Y)<1.e-5);
        assert(PosadkaPins::Pick(Marks,K.X,K.Y)==0);
        assert(Hovered.At(C,M,Flip) && Hovered.Index==I);
        Card P{1280,720};
        int Lines=0, Labels=0;
        P.DrawPins(C,Marks,[](auto...){},
            [&](const std::string& S,double X,double Y,auto...)
            {
                ++Labels;
                assert(!S.empty() && X>100 && X<1180 && Y>30 && Y<654);
            },
            [&](double X,double Y,double A,double B,auto...)
            {
                assert(X>0 && Y>0 && A<1280 && B<720);
                ++Lines;
            },&K);
        assert(Labels==1 && Lines>=66);
        if (K.Axle>=0) C.Target=K.Axle==0 ? PosadkaStyle::Axle::Front : PosadkaStyle::Axle::Rear;
        C.Do(Action::Open,K.Section);
        assert(C.Editing && C.PinMode && C.Section==K.Section);
        C.Do(Action::NextOption);
        C.Do(Action::Close);
        assert(!C.Editing && C.PinMode && C.Installed==Saved);
    }
    // Рамка и фон используют одну камеру, а точка движется и при прерывании на полпути.
    assert(K.Index==Plate);
    const double Start=K.X;
    assert(K.Step(C,2) && K.Index==Frame);
    Rig.Look(K.ViewFor(C));
    assert(!Rig.Flying());
    const auto Current=FrameWithPins(.12);
    assert(std::abs(K.X-Start)>1 && std::abs(K.X-Current.front().X)>1);
    const double Interrupted=K.X;
    assert(K.Step(C,3) && K.Index==Plate);
    FrameWithPins(0);
    assert(std::abs(K.X-Interrupted)<1e-8);
    FrameWithPins(.3);
    assert(std::abs(K.X-Start)<1e-8);
    std::cout<<"Cursor OK: "<<Rate<<" fps, opposite="<<Flip<<", "<<CountFrames<<" frames\n";
}
}

int main(int Argc, char** Argv)
{
    PosadkaStickers::Editor E;
    auto C=PosadkaFixture::Read(E);
    if (Argc==3 && std::string(Argv[1])=="--layers")
    {
        assert(E.Init());
        std::ifstream File(Argv[2],std::ios::binary);
        std::ostringstream Bytes;
        Bytes<<File.rdbuf();
        assert(File && PosadkaGarageSave::Restore(Bytes.str(),C,E));
    }
    for (int Rate:{12,30,60,144}) CheckTour(C,Rate);
    Traverse(C);
    C.Do(Action::TogglePins);
    assert(C.PinMode);
    assert((Card{1280,720,100,670}.Pick(C).Command==Action::TogglePins));
    assert((Card{1280,720,935,670}.Pick(C).Command==Action::Open));
    assert((Card{1280,720,935,670,false,false,false}.Pick(C).Command==Action::None));
    assert((Card{1280,720,1100,670}.Pick(C).Command==Action::Close));
    Cycle(C,0);
    Cycle(C,1);
    for (int Rate : {30,60,144})
        for (bool Flip : {false,true}) Check(C,Flip,Rate);
}
