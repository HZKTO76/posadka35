// c++ -std=c++20 -O3 unreal/Tests/Fit.cpp -o fit
// node tools/test/unreal-stance.mjs ./fit [каталог PosadkaData]
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaFit.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iterator>

using namespace PosadkaStance;
using PosadkaStyle::Catalog;

// Передаём фактические позы независимой проверке вершин P35M в Node.
static void Emit(const Catalog& C,const Setup& S,const Result& R,double Left,double Right)
{
    std::cout<<"case "<<R.Drop<<" "<<S.Pitch();
    for (int I=0; I<4; ++I)
    {
        const auto& Hub=C.WheelCenters[I/2];
        const double Side=I%2?1:-1;
        std::cout<<' '<<Hub.X<<' '<<Side*(std::abs(Hub.Y)+S.Track(I>=2))+C.Lateral(I,false)
            <<' '<<Hub.Z+R.Lift[I]<<' '<<(I==0?Left:I==1?Right:0.)<<' '<<Side*S.Camber(I>=2)
            <<' '<<C.WheelMesh(*C.Find("tyre"),I)<<' '<<C.WheelMesh(*C.Find("rims"),I);
    }
    std::cout<<' '<<C.Base;
    for (const auto& Slot:C.Slots)
    {
        if (Slot.Wheel() || Slot.Id=="kit" || C.Cosmetic(Slot.Id)) continue;
        const auto& Mesh=PosadkaStyle::FittedMesh(Slot.Options[C.Visible().at(Slot.Id)],C.Visible());
        if (!Mesh.empty()) std::cout<<' '<<Mesh;
    }
    std::cout<<'\n';
}

static void Test(Fit& F,Catalog C,bool Export)
{
    const auto Stock=C.Installed;
    const Setup Low{{50,0,0,0,0,0}};
    const auto Factory=F.Solve({},C,0,0);
    assert(Factory.Drop==0 && Factory.MaxDrop>12);
    for (auto V:Factory.Lift) assert(V==0);
    if (Export) Emit(C,{},Factory,0,0);
    assert(F.Solve(Low,C,0,0).Drop==12);
    const double Turn=F.Solve(Low,C,.6,.7).Drop;
    assert(Turn<10 && Turn>5);
    assert(std::abs(F.Solve(Low,C,-.7,-.6).Drop-Turn)<.01);

    // Сместили правую ступицу, затем выправили. Кеш учитывает оба события.
    F.Bent[1]={-4.,3.,1.,.16};
    const auto Damaged=F.Solve(Low,C,.6,.7);
    assert(Damaged.Drop<Turn && Damaged.Drop>=Turn-3.);
    F.Bent[1]={-24.,11.,12.,-.24};
    assert(F.Solve(Low,C,.6,.7).Drop>=Turn-3.);
    F.Bent={};
    assert(F.Solve(Low,C,.6,.7).Drop==Turn);

    // Губа диффузора — 112 мм от поля. Нужен запас даже когда кузов наклонён.
    C.Focus(C.SectionOf("diffuser"));
    C.Pick(2);
    const double Lip=F.Solve(Low,C,0,0).Drop;
    assert(std::abs(Lip-11)<.001);
    C.Comparing=true;
    assert(F.Solve(Low,C,0,0).Drop==12);
    C.Close();
    int Cases=0;
    for (int Wing=0; Wing<6; ++Wing)
    for (int Set=0; Set<12; ++Set)
    {
        const auto& Kit=C.Find("kit")->Options[Wing];
        C.Installed=Stock;
        C.SetKit(C.Installed,Kit);
        auto& P=C.Installed;
        P["ffender"]=P["rfender"]=Wing;
        P["tyre"]=Set%11;
        P["tyre.rear"]=(10+Set*3)%11;
        P["rimSize"]=Set%4;
        P["rimSize.rear"]=(Set+1)%4;
        P["rims"]=(Wing*12+Set)%23;
        P["rims.rear"]=(19+Set*5)%23;
        if (Set==10) P["fbumper"]=7;
        if (Set==11) P["rbumper"]=6;
        for (int Step=0; Step<=20; ++Step)
        {
            const Setup S{{50,Set%3*10-10,Step,20-Step,Set%4==0 ? 0 : Step,(Set*5+Step)%21}};
            const int Direction=Set%3-1;
            const double Left=Direction*(Direction>0 ? .51 : .735);
            const double Right=Direction*(Direction>0 ? .735 : .51);
            const auto R=F.Solve(S,C,Left,Right);
            assert(R.Drop==std::min(S.Drop(),R.MaxDrop) && R.MaxDrop> -6 && R.MaxDrop<30);
            for (int I=0; I<4; ++I) assert(R.Lift[I]>=-.001 && R.Lift[I]<2);
            assert(std::abs(R.Lift[0]-R.Lift[1])<.01 && std::abs(R.Lift[2]-R.Lift[3])<.01);
            if (Export && Step%10==0) Emit(C,S,R,Left,Right);
            ++Cases;
        }
    }
    C.Installed=Stock;
    assert(F.Solve(Low,C,0,0).Drop==12);
    std::cout<<"Fit OK, "<<Cases<<" combinations, 6 fenders per axle, 4 sizes, 11 tyres, 23 rims\n";
}

static void Time(const Fit& F,const Catalog& C)
{
    using Clock=std::chrono::steady_clock;
    double Sum=0;
    for (int Active:{0,1})
    {
        const int N=Active ? 2000 : 20000;
        const auto Start=Clock::now();
        for (int I=0; I<N; ++I)
        {
            const double Angle=Active ? .69*std::sin(.01*I) : .2;
            Sum+=F.Solve({{50,2,17,20,15,8}},C,Angle,Angle).Drop;
        }
        const double Us=std::chrono::duration<double,std::micro>(Clock::now()-Start).count()/N;
        std::cout<<(Active?"Moving":"Cached")<<" solve "<<Us<<" us\n";
    }
    assert(Sum>0);
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor E;
    Catalog C=PosadkaFixture::Read(E);
    Fit F;
    std::ifstream In(Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime/stance.bin",std::ios::binary);
    std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    if (!F.Load(Data)) return 2;
    assert(!F.Load({}) && !F.Load(std::span(Data).first(Data.size()-1)));
    Data[4]++;
    assert(!F.Load(Data));
    std::cout<<std::setprecision(15);
    Test(F,C,Argc>2 && std::string(Argv[2])=="--cases");
    if (Argc>2 && std::string(Argv[2])=="--bench") Time(F,C);
}
