// c++ -std=c++20 -O2 Tests/LeafSnapshot.cpp -o snapshot
// ./snapshot Content/PosadkaData/runtime
#include "DebrisFixture.h"
#include <cstring>
#include <memory>
#include <stdexcept>

namespace
{
using PosadkaDamage::Field;
using PosadkaDamage::Point;
void Check(bool Pass,const char* Reason)
{
    if (!Pass) throw std::runtime_error(Reason);
}
bool Same(const Field& A,const Field& B)
{
    return A.Texels.size()==4*Field::Band && A.Texels.size()==B.Texels.size() &&
           !std::memcmp(A.Texels.data(),B.Texels.data(),A.Texels.size()*sizeof(PosadkaDamage::Pixel));
}
}

int main(int Count,char** Args)
{
    if (Count!=2) return 2;
    auto Car=std::make_unique<PosadkaDamage::Bodies>();
    const auto Root=std::filesystem::path(Args[1]);
    Check(Car->Load(3,DebrisFixture::Read(Root/"torp.soft")) && Car->Select(3,3),"load");
    auto& Shell=Car->Shell();
    const auto& Rest=Shell.Rest();
    Shell.Hit({.83,.57,.12},{-1.,0.,0.},16.,.27);
    for (int I=0;I<24;++I) Shell.Step(1./120.);
    const auto& Frame=Shell.Positions();
    Field Complete,Sites,Snapshot,Other;
    Check(Complete.Init(Rest) && Complete.Update(Frame) && Sites.InitSites(Rest),"init");
    Check(Sites.Texels.empty(),"unneeded full grid");
    const Point P[]={{-350,-130,0},{0,0,70},{71,-83,42},{71,-83,94},{230,101,171}};
    Point D[5];
    Check(Sites.SampleStruts(Frame,P,D),"sites");
    for (int I=0;I<5;++I) Check((D[I]-Complete.At(P[I])).Length()==0.,"hinge interpolation");
    const auto Verify=[&](const Field* Presented,const char* Reason)
    {
        Check(Snapshot.CaptureSites(Sites,Frame) && Snapshot.Texels.empty(),"capture");
        Snapshot.Materialize(Presented);
        Check(Same(Complete,Snapshot),Reason);
    };
    Verify(nullptr,"no rendered field");
    Verify(&Complete,"matched field");
    Check(Other.Init(Rest) && Other.Update(Rest) && !Same(Other,Complete),"uncrushed");
    Verify(&Other,"different positions");
    Check(Other.SampleStruts(Frame,P,D),"projected points");
    Verify(&Other,"new samples, old texture");

    const auto Bend=[](Point,Point V){return V+Point{1.,0.,0.};};
    Check(Other.Update(Frame,Bend) && !Same(Other,Complete),"custom field");
    Verify(&Other,"external correction");
    Check(Other.Update(Frame) && Other.Overlay(Complete,{0,0,70},{30,40,15},Bend) && !Same(Other,Complete),"overlay");
    Verify(&Other,"panel overlay");
    Other=Complete;
    Sites.Scratch({.83,.57,.12},{-1.,0.,0.},6.,11.,.17);
    Complete.CopyScratches(Sites);
    Check(Complete.Update(Frame) && !Same(Other,Complete),"wear");
    Verify(&Other,"new scratch");
    Other.CopyScratches(Sites);
    Verify(&Other,"copied scratch, old texture");
    Other=Complete;
    Other.ClearScratches();
    Sites.ClearScratches();
    Complete.ClearScratches();
    Check(Complete.Update(Frame),"reset field");
    Verify(&Other,"repair");

    auto Shorter=Rest;
    for (auto& V:Shorter) V.Z*=.87;
    Check(Other.Init(Shorter) && Other.Update(Shorter),"alternate rest shape");
    Snapshot=Other;
    Verify(nullptr,"reused snapshot with obsolete binding");
    Verify(&Other,"different binding");
    Shorter.pop_back();
    Check(!Snapshot.CaptureSites(Sites,Shorter),"incomplete frame");
    Snapshot.Materialize(&Complete);
    Check(Snapshot.Texels.empty(),"stale snapshot after failed capture");
    std::cout<<"LeafSnapshot OK: sparse hinge samples, all bands, stale inputs, overlays, wear, repair and binding changes\n";
}
