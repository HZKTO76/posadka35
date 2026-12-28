// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/RepeatImpact.cpp -o RepeatImpact
// ./RepeatImpact unreal/Content/PosadkaData/runtime
// Два удара по одному кузову. Проверяем снятый лист, смену машины,
// возврат после ремонта и отрыв бампера при добивании с другой стороны.
#include "../Source/Posadka35/PosadkaBodies.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaPanels;
using PosadkaDamage::Bodies;
using PosadkaDamage::Field;

constexpr double Tick=1./120.;
constexpr int Bumper=1;
int Variant=0;

void Check(bool Ok,const char* Why)
{
    if (Ok) return;
    std::cerr<<PosadkaLineup::Cars[Variant].Spec.Type<<" "<<Why<<'\n';
    std::exit(1);
}

bool Same(const Field& A,const Field& B)
{
    return A.Texels.size()==4*Field::Band && A.Texels.size()==B.Texels.size() &&
        std::memcmp(A.Texels.data(),B.Texels.data(),A.Texels.size()*sizeof(PosadkaDamage::Pixel))==0;
}

void Select(Bodies& Garage,int Id)
{
    Check(Garage.Select(PosadkaLineup::Cars[Id].Base,Id),"vehicle selection");
}

void Strike(Bodies& Garage,int Model,Vec At,Vec In,double Speed,double Radius)
{
    Garage.Shell().Hit(At,In,Speed,Radius,6.);
    Garage.Panels().Hit(Model,At,In,Speed,Radius,6.);
}

void Advance(PosadkaSoft::Body& Shell,Rack& Panels,int Steps)
{
    for (int I=0;I<Steps;++I)
    {
        Shell.Step(Tick);
        Panels.Step(Tick,Shell,{});
    }
}

void Repair(Bodies& Garage,const Field& Pristine)
{
    Garage.Repair();
    Check(!Garage.Damaged() && !Garage.Shell().Active() && !Garage.Shell().BrokenBeams() &&
          !Garage.Panels().Active() && Same(Garage.Grid,Pristine),"repair left damage on body");
    for (int I=0;I<Rack::Count;++I)
    {
        const auto& P=Garage.Panels();
        Check(!P.HasLive(I) && !P.Frozen(I) && !P.Broken(I) && !P.SheetBreaks(I) &&
              !P.Get(I,{}).Mode,"repair left panel damage");
    }
}

void CheckPose(const Pose& Before,const Pose& After,Frame Moved)
{
    // Get возвращает локальную позу. Смена системы координат машины
    // не должна переносить обломок в мире, даже после смены автомобиля.
    auto World=[&](Vec V){return Turn(V,-Moved.Yaw);};
    Check(Before.Mode>=2 && Before.Mode==After.Mode &&
          Norm(Before.Origin-Moved.Place()-World(After.Origin))<1.e-9 &&
          Norm(Before.Right-World(After.Right))<1.e-9 && Norm(Before.Up-World(After.Up))<1.e-9 &&
          Norm(Before.Forward-World(After.Forward))<1.e-9,"detached part moved with vehicle");
}

void FrontThenRear(Bodies& Garage,int Model)
{
    const auto& S=Shapes[Model];
    auto& Shell=Garage.Shell();
    auto& Panels=Garage.Panels();
    Strike(Garage,Model,{0,.45,S.FrontBumper},{0,0,-1},33.,1.2);
    Advance(Shell,Panels,12);
    Check(Garage.Refresh() && Panels.Get(Bumper,{}).Mode==2,"front bumper still attached at 100 ms");
    Check(Panels.HasLive(Bumper),"missing live bumper before second impact");
    // Контрольная копия без удара сзади. Повторный удар не должен
    // сдвинуть срок фиксации с 14-го на 26-й такт или смять обломок.
    auto Reference=Panels;
    auto Uninterrupted=Shell;
    Field Control=Garage.Grid;
    Strike(Garage,Model,{-.22,.62,-S.RearBumper},{0,0,1},14.,.26);
    Advance(Shell,Panels,1);
    Advance(Uninterrupted,Reference,1);
    Check(Garage.Refresh() && Control.Update(Uninterrupted.Positions()),"refresh after rear impact");
    Field A,B;
    Check(Panels.BuildLive(Bumper,Garage.Grid,A) && Reference.BuildLive(Bumper,Control,B) && Same(A,B),
          "rear strike changed front sheet in flight");
    Advance(Shell,Panels,1);
    Advance(Uninterrupted,Reference,1);
    Check(Reference.Frozen(Bumper),"control bumper did not freeze");
    Check(Panels.Frozen(Bumper) && !Panels.HasLive(Bumper),"second impact delayed front freeze");
    Check(Same(*Panels.Frozen(Bumper),*Reference.Frozen(Bumper)),"second impact imprinted onto detached bumper");
    const Field Saved=*Panels.Frozen(Bumper);
    Advance(Shell,Panels,18);
    Check(Garage.Refresh() && Garage.Damaged() && Panels.Broken(2),"rear impact not applied");
    Check(Panels.Frozen(Bumper) && Same(Saved,*Panels.Frozen(Bumper)),"frozen sheet changed in flight");
    const auto Prior=Panels.Get(Bumper,{});
    const auto Lamp=Panels.Get(3,{});
    const int RearMask=Panels.Broken(2),Fractures=Shell.BrokenBeams();
    const Field Dented=Garage.Grid;

    // Соседняя модификация по возможности использует тот же исходный .soft.
    int Other=(Variant+1)%PosadkaLineup::Count;
    for (int I=0;I<PosadkaLineup::Count;++I)
        if (I!=Variant && PosadkaLineup::Cars[I].Base==PosadkaLineup::Cars[Variant].Base)
        {
            Other=I;
            break;
        }
    Select(Garage,Other);
    Check(!Garage.Damaged() && !Garage.Shell().BrokenBeams() && !Garage.Panels().Frozen(Bumper),
          "damage leaked across vehicles");
    Garage.Repair();
    Select(Garage,Variant);
    Check(Garage.Damaged() && Shell.BrokenBeams()==Fractures && Panels.Broken(2)==RearMask &&
          Same(Dented,Garage.Grid) && Panels.Frozen(Bumper) && Same(Saved,*Panels.Frozen(Bumper)),
          "vehicle switch lost panel, beam or scratch data");
    constexpr Frame Moved{17.,-12.,.4,.93,3.,-4.};
    CheckPose(Prior,Panels.Get(Bumper,Moved),Moved);
    CheckPose(Lamp,Panels.Get(3,Moved),Moved);
}

double DelayedTear(Bodies& Garage,int Model)
{
    const auto& S=Shapes[Model];
    auto& Shell=Garage.Shell();
    auto& Panels=Garage.Panels();
    const Vec Edge{.72,.45,S.FrontBumper-.05};
    Strike(Garage,Model,{.59,.45,Edge.Z},{-.6,0,-.8},13.,.19);
    Advance(Shell,Panels,24);
    Check(Panels.Get(Bumper,{}).Mode==1 && Panels.Broken(Bumper),"missing partial tear");
    const auto Hood=Panels.Get(0,{});
    Check(Hood.Mode==1,"missing hood on hinges");
    Strike(Garage,Model,{-.59,.45,Edge.Z},{.6,0,-.8},22.,.19);
    // Удар меняет момент на оставшихся петлях, но время ещё не прошло.
    const auto Loaded=Panels.Get(0,{});
    const Vec Corner{S.Width,S.Lip,S.Nose};
    Check(Norm(Hood.Origin+Hood.Apply(Corner)-Loaded.Origin-Loaded.Apply(Corner))<1.e-9,
          "hood teleported before solver step");
    double Peak=0.;
    // На такте разрыва измеряем обе кромки в неподвижной системе машины.
    // При смене оставшейся опоры скачок оси не должен подменять вращение.
    for (int I=0;I<24;++I)
    {
        Shell.Step(Tick);
        for (int J=0;J<4;++J)
        {
            const auto Before=Panels.Get(Bumper,{});
            const int Mask=Panels.Broken(Bumper);
            Panels.Step(Tick/4,Shell,{});
            if (Panels.Broken(Bumper)==Mask) continue;
            const auto After=Panels.Get(Bumper,{});
            for (Vec P:{Edge,Vec{-Edge.X,Edge.Y,Edge.Z}})
            {
                const double Cm=100.*Norm(Before.Origin+Before.Apply(P)-After.Origin-After.Apply(P));
                Check(std::isfinite(Cm),"nonfinite tear");
                Peak=std::max(Peak,Cm);
            }
        }
    }
    Check(Panels.Get(Bumper,{}).Mode>=2 && Panels.Broken(Bumper)==15 && Panels.Frozen(Bumper),
          "second corner strike did not release bumper");
    return Peak;
}
}

int main(int Count,char** Arg)
{
    Check(Count==2,"runtime directory expected");
    Bodies Garage;
    for (int I=0;I<Bodies::Size;++I)
    {
        std::ifstream Input(std::string(Arg[1])+"/"+Bodies::File(I)+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
        Check(Garage.Load(I,Data),"soft body data");
    }
    double Highest=0.;
    for (;Variant<PosadkaLineup::Count;++Variant)
    {
        const auto& Car=PosadkaLineup::Cars[Variant];
        const int Model=Profile(Variant,Car.Base);
        Select(Garage,Variant);
        const Field Pristine=Garage.Grid;
        FrontThenRear(Garage,Model);
        Repair(Garage,Pristine);
        const double Peak=DelayedTear(Garage,Model);
        std::cout<<Car.Spec.Type<<" tear_step_cm "<<Peak<<'\n';
        Check(Peak<2.,"bumper jumped while tearing away");
        Highest=std::max(Highest,Peak);
        Repair(Garage,Pristine);
    }
    std::cout<<"cars "<<Variant<<" max_tear_step_cm "<<Highest<<'\n';
}
