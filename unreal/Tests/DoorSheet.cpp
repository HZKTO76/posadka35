// c++ -std=c++20 -O2 Tests/DoorSheet.cpp -o DoorSheet
// ./DoorSheet Content/PosadkaData/runtime Saved/DoorReview/original
// Сравниваем одну и ту же вершину до поворота на петлях. До и после
// компилируются с одними данными и теми же вызовами физики.
#include "DebrisFixture.h"
#include "DoorTrial.h"
#include <iomanip>

namespace
{
using namespace DoorTrial;
using PosadkaDamage::Field;
using PosadkaDamage::Point;
using DebrisFixture::Cloud;

void Check(bool Ok,const char* Message)
{
    if (!Ok) throw std::runtime_error(Message);
}

struct Support final : Scene
{
    Cloud SkinPoints;
    mutable int Calls=0;
    Cloud Skin(int I) const override
    {
        if (I!=8) return {};
        ++Calls;
        return SkinPoints;
    }
    bool Trace(Vec,Vec,Plane&) const override { return false; }
};

struct Diff { double Median,P95,Peak; };

Diff Compare(const Cloud& Mesh,const Field& Shape,const Field& Ref)
{
    std::vector<double> Values;
    Values.reserve(Mesh.size());
    for (Vec P:Mesh)
    {
        const Point At{P.Z*100.,-P.X*100.,P.Y*100.};
        const double Mm=(Shape.At(At)-Ref.At(At)).Length()*10.;
        Check(std::isfinite(Mm),"nonfinite skin");
        Values.push_back(Mm);
    }
    std::sort(Values.begin(),Values.end());
    return {Values[Values.size()/2],Values[Values.size()*95/100],Values.back()};
}

Field Surface(Bodies& Car)
{
    Check(Car.Refresh(),"body field");
    Field Live;
    const auto& Parts=Car.Panels();
    if (const auto* After=Parts.Frozen(8)) Live.Texels=After->Texels;
    else Check(Parts.BuildLive(8,Car.Grid,Live),"door field");
    return Live;
}

void Run(Bodies& Car,const Cloud& Mesh)
{
    std::vector<Field> Control(73);
    for (auto T:{Trial::Control,Trial::Aperture,Trial::Post})
    {
        Car.Repair();
        Stand Test;
        Test.Test=T;
        for (int Step=1;Step<=72;++Step)
        {
            Test.Advance(Car,Step-1);
            if (Step<36 || Step%4) continue;
            const auto& Panels=Car.Panels();
            Check(Panels.Get(8,{}).Mode==1 && Panels.HasLive(8) && !Panels.Frozen(8),"frozen hinged door");
            auto Door=Surface(Car);
            if (T==Trial::Control) Control[Step].Texels=Door.Texels;
            const auto& Base=Control[Step];
            const auto D=Compare(Mesh,Door,Base);
            double Gap=0.;
            for (int Pin:{-1,1})
            {
                // В тех же координатах, что Pivot ± Pin в HitClosure.
                const Point At{90.,-78.8,59.+Pin*19.6};
                const auto R=Panels.Get(8,{});
                const auto Local=[](Point P){return Vec{-P.Y,P.Z,P.X}*.01;};
                Gap=std::max(Gap,1000.*Norm(R.Origin+R.Apply(Local(At+Door.At(At)))-Local(At+Car.Grid.At(At))));
            }
            const char* Name=T==Trial::Control ? "control":T==Trial::Post ? "post":"aperture";
            std::cout<<Name<<','<<Step<<','<<Mesh.size()<<','<<D.Median<<','<<D.P95<<','<<D.Peak
                     <<','<<Gap<<','<<Test.Hits<<'\n';
#ifndef REPORT_ONLY
            Check(Gap<5.,"hinge alignment");
            if (T==Trial::Aperture) Check(D.Peak<.01,"door stretched into second impact");
            if (T==Trial::Post && Step==72)
                Check(Test.Hits==1 && D.Peak>1. && D.Peak<40. && D.Median<D.Peak*.25,"missing or global dent");
#endif
        }
    }
}

#ifndef REPORT_ONLY
void Early(Bodies& Car,const Cloud& Mesh)
{
    // Первое смятие ещё не затихло. Меняем скорость второго удара и
    // направление юза по стойке. Отделившийся от проёма лист не должен
    // унаследовать ни дополнительную борозду, ни смещение этих узлов.
    Field First;
    for (double Slide:{-10.,10.})
    {
        Car.Repair();
        Stand Test;
        Test.Test=Trial::Control;
        for (int I=0;I<24;++I) Test.Advance(Car,I);
        auto& Rack=Car.Panels();
        auto& Shell=Car.Shell();
        Check(Shell.Active() && Rack.Broken(8)==1,"early impact setup");
        const auto Before=Surface(Car);
        const Vec At{.83,.57,.12},Normal{-1.,0.,0.};
        const double Speed=Slide<0. ? 8.:24.;
        Shell.Hit(At,Normal,Speed,.09,Slide);
        Rack.Hit(3,At,Normal,Speed,.09,Slide);
        for (int I=0;I<16;++I) Test.Advance(Car,I+24);
        const auto Door=Surface(Car);
        Check(Rack.Broken(8)==1,"early empty aperture");
        if (First.Texels.empty()) First.Texels=Door.Texels;
        Check(Compare(Mesh,Door,First).Peak<.01,"inherited early strike");
        bool Mark=false;
        for (int I=Field::Band;I<3*Field::Band;++I)
        {
            Mark|=Car.Grid.Texels[I].A!=Before.Texels[I].A;
            Check(Before.Texels[I].A==Door.Texels[I].A,"inherited groove");
        }
        Check(Mark,"no second scratch on body");
    }
}
#endif

void Release(Bodies& Car,const Cloud& Mesh)
{
    Support Scene;
    Scene.SkinPoints=SampleSkin(Mesh);
    Check(!Scene.SkinPoints.empty(),"mesh sampling");
    Field Reference;
    for (int WithSkin:{0,1})
    {
        Car.Repair();
        Stand Test;
        Test.Test=Trial::Control;
        for (int I=0;I<36;++I) Test.Advance(Car,I);
        const auto Before=Surface(Car);
        auto& Rack=Car.Panels();
        auto& Shell=Car.Shell();
        const Vec At{.83,.58,.78},Normal{-1.,0.,0.};
        Shell.Hit(At,Normal,39.,.46,9.);
        Rack.Hit(3,At,Normal,39.,.46,9.);
        for (int I=0;I<36;++I)
        {
            Shell.Step(Tick);
            Rack.Step(Tick,Shell,{},WithSkin ? &Scene:nullptr);
        }
        Check(Rack.Frozen(8) && Rack.Broken(8)==7,"hinge rupture");
        const auto& Door=*Rack.Frozen(8);
        if (!WithSkin) Reference.Texels=Door.Texels;
        const double Error=Compare(Mesh,Door,Reference).Peak;
        std::cerr<<"skin "<<WithSkin<<" calls "<<Scene.Calls<<" difference_mm "<<Error
                 <<" peak_change_mm "<<Compare(Mesh,Door,Before).Peak<<'\n';
        Check(Scene.Calls==WithSkin && Error<.01,"different release sources");
#ifndef REPORT_ONLY
        for (int I=Field::Band;I<3*Field::Band;++I)
            Check(Door.Texels[I].A==Before.Texels[I].A,"scratch copied after opening");
#endif
        Car.Repair();
        Check(!Rack.Frozen(8) && !Rack.HasLive(8) && !Rack.Active(),"stale field after repair");
    }
}
}

int main(int Argc,char** Argv)
{
    Check(Argc==3,"runtime and 2114 panels required");
    Bodies Car;
    Check(Car.Load(3,DebrisFixture::Read(std::filesystem::path(Argv[1])/"torp.soft")) && Car.Select(3,3),"torp");
    const auto Mesh=DebrisFixture::Mesh(std::filesystem::path(Argv[2])/"torp_10.p35");
    std::cout<<"case,step,vertices,median_mm,p95_mm,peak_mm,pin_delta_mm,contacts\n"<<std::setprecision(10);
    Run(Car,Mesh);
    Release(Car,Mesh);
#ifndef REPORT_ONLY
    Early(Car,Mesh);
#endif
}
