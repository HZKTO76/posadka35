// c++ -std=c++20 -O2 unreal/Tests/FleetOrbit.cpp -o fleet-orbit
// node tools/test/unreal-style.mjs ./fleet-orbit
#include "../Source/Posadka35/PosadkaFleetOrbit.h"
#include "../Source/Posadka35/PosadkaRail.h"
#include "../Source/Posadka35/PosadkaMatizStyle.h"
#include "ReadCatalog.h"
#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
using namespace PosadkaOrbit;
void Same(Shot A,Shot B)
{
    assert((A.Eye-B.Eye).Length()<1.e-7 && (A.Target-B.Target).Length()<1.e-7 && std::abs(A.Fov-B.Fov)<1.e-7);
}
void Inside(const Shot& S,double Aspect,Vec P)
{
    const auto Axis=S.Target-S.Eye;
    const auto F=Axis*(1./Axis.Length());
    const double H=std::hypot(F.X,F.Y);
    const Vec Right{-F.Y/H,F.X/H,0.},Up{-F.Z*F.X/H,-F.Z*F.Y/H,H};
    const auto Ray=P-S.Eye;
    const double Half=Ray.Dot(F)*std::tan(S.Fov*Pi/360.);
    assert(Half>0 && std::abs(Right.Dot(Ray))<.96*Half && std::abs(Up.Dot(Ray))*Aspect<.96*Half);
}
void Clear(Shot S)
{
    assert(std::isfinite(S.Fov+S.Target.Length()+S.Eye.Length()));
    assert(S.Eye.Z>=12.-1.e-7 && S.Eye.Z<=445.+1.e-7);
    assert(std::max(std::abs(S.Eye.X),std::abs(S.Eye.Y))<=760.+1.e-7);
    assert(std::abs(S.Eye.X)>254.99 || std::abs(S.Eye.Y)>115.99 || S.Eye.Z>205.99);
}
void Body(int Id,double Aspect,Shot S)
{
    Clear(S);
    const auto Box=PosadkaLineup::Layout(Id).Parked;
    for (double X:{-Box.X,Box.X})
    for (double Y:{-Box.Y,Box.Y})
    for (double Z:{0.,2.*Box.Z}) Inside(S,Aspect,{X,Y,Z});
}
void Pins(int Id,double Aspect,Camera Rig)
{
    using namespace PosadkaPins;
    PosadkaStyle::Catalog Menu;
    PosadkaMatiz::Populate(Menu,{});
    for (auto A:Menu.Points())
    {
        const double Sign=A.Point.X<0 ? -1. : 1.;
        Rig.Look({Sign>0 ? 0. : -Pi,.14,5.5,{0.,A.Point.Z*.01,A.Point.X*.01}});
        const auto View=Rig.Tick(2.,Aspect,true);
        auto Marks=Project({A},View,720*Aspect,720,-1,-1,false,Id);
        if (Menu.Slots[A.Section].Id=="vinyl")
        {
            // Наклейка находится на двери. Из положения строго перед
            // автомобилем её метка скрыта, с любого борта должна быть видна.
            assert(Marks.empty());
            for (int Side:{-1,1})
            {
                Rig.Look({Side*Pi*.5,.14,5.5,{0.,A.Point.Z*.01,0.}});
                const auto Along=Rig.Tick(2.,Aspect,true);
                Marks=Project({A},Along,720*Aspect,720,-1,-1,false,Id);
                assert(Marks.size()==1 && Marks[0].Section==A.Section);
                assert(Pick(Marks,Marks[0].X,Marks[0].Y)==0);
            }
            continue;
        }
        assert(Marks.size()==1 && Marks[0].Section==A.Section);
        if (A.Point.Z<50.)
        {
            A.Point.X*=-1.;
            assert(Project({A},View,720*Aspect,720,-1,-1,false,Id).empty());
        }
    }
}
void Wheels(int Id,double Aspect,Camera Rig,const PosadkaStyle::Catalog& C)
{
    const bool Special=PosadkaLineup::Offroad(Id) || Id==PosadkaLineup::Matiz || Id==5;
    const auto Radius=28.48*PosadkaLineup::WheelScale(Id);
    for (const char* Key:{"rims","tyre"})
    for (int Side:{1,-1}) for (int A:{0,1})
    {
        auto V=C.Find(Key)->Axles[A];
        auto Hub=C.WheelCenters[A];
        if (Special)
        {
            const auto P=PosadkaLineup::Hub(2*A+1,Id);
            V.T=V.T+Vec{P.Y-Hub.Y,P.Z-Hub.Z,P.X-Hub.X}*.01;
            Hub={P.X,P.Y,P.Z};
        }
        V.Yaw*=Side;
        Rig.ShowCard(true);
        Rig.Look(V);
        for (int I=0;I<96;++I) Clear(Rig.Tick(1./60,Aspect,true));
        const auto S=Rig.Tick(0.,Aspect,true);
        for (int I=0;I<96;++I)
        {
            const double T=I*Pi/48;
            Inside(S,Aspect,{Hub.X+Radius*std::cos(T),Side*(Hub.Y+8.9),Hub.Z+Radius*std::sin(T)});
        }
        // При возврате к ранее сохранённому плану повторного масштабирования нет.
        const auto Saved=Rig.Pose();
        assert(std::abs(Saved.Dist-V.Dist*PosadkaLineup::WheelScale(Id))<1.e-7);
        Rig.Orbit(0,0,1.55);
        double Before=(S.Eye-S.Target).Length();
        for (int I=0;I<45;++I)
        {
            const auto Zoom=Rig.Tick(1./60,Aspect,true);
            const double Distance=(Zoom.Eye-Zoom.Target).Length();
            assert(Distance>=Before);
            Before=Distance;
        }
        Rig.Look(Saved);
        Same(S,Rig.Tick(2.,Aspect,true));
        // При быстром выборе следующего узла камера не прыгает в начало дуги.
        Rig.Home();
        for (int I=0;I<7;++I) Clear(Rig.Tick(1./60,Aspect,true));
        const auto Interrupted=Rig.Tick(0.,Aspect,true);
        Rig.Look(PosadkaRail::Plan(A ? PosadkaRail::RearRim : PosadkaRail::FrontRim,Side<0));
        Same(Interrupted,Rig.Tick(0.,Aspect,true));
        for (int I=0;I<10;++I) Clear(Rig.Tick(1./60,Aspect,true));
    }
}
}
int main()
{
    PosadkaStickers::Editor Editor;
    const auto C=PosadkaFixture::Read(Editor);
    for (double Aspect:{16./9.,21./9.,32./9.})
    {
        Camera Switch;
        for (int Id=0;Id<PosadkaLineup::Count;++Id)
        {
            Camera Rig;
            SetVehicle(Rig,Id,true);
            const auto First=Rig.Tick(0,Aspect,true);
            Body(Id,Aspect,First);
            if (!Id)
            {
                if (Aspect==16./9.) Same(First,Camera{}.Tick(0));
                Switch=Rig;
            }
            else
            {
                const auto Previous=Switch.Tick(0.,Aspect,true);
                SetVehicle(Switch,Id);
                Switch.Home();
                Same(Previous,Switch.Tick(0.,Aspect,true));
                for (int I=0;I<60;++I) Clear(Switch.Tick(1./60,Aspect,true));
                Same(First,Switch.Tick(0.,Aspect,true));
            }
            if (Id==PosadkaLineup::Matiz) Pins(Id,Aspect,Rig);
            Wheels(Id,Aspect,Rig,C);
            for (int I=0;I<360;++I)
            {
                Rig.Orbit(Pi/60.,I<180 ? .008 : -.008);
                Body(Id,Aspect,Rig.Tick(1./60,Aspect,true));
            }
            Rig.Home();
            Same(First,Rig.Tick(2.,Aspect,true));
        }
    }
    std::cout<<"FleetOrbit: "<<PosadkaLineup::Count<<" models, 16:9 / 21:9 / 32:9, body, wheels, fast changes, M150 pins OK\n";
}
