// Решётка и поле WPO всех машин, без UE. Аргумент — каталог runtime.
#include "../Source/Posadka35/PosadkaBench.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using PosadkaDamage::Field;
using PosadkaDamage::Point;
using PosadkaSoft::Body;

static void Clear(Body& Shell, Field& F)
{
    Shell.Reset();
    F.ClearScratches();
    assert(!Shell.Active() && F.Update(Shell.Positions()));
    for (int I=0;I<Field::Band;++I)
        assert(F.Texels[I].A==0 && F.Texels[I].Vector().Length()==0);
}

static void Crash(Body& Shell, Field& F, const PosadkaDamage::Scenario& S)
{
    Clear(Shell,F);
    const auto Local=[](Point P){return PosadkaSoft::Vec{P.X,P.Y,P.Z};};
    const auto UE=[](Point P){return Point{P.Z,-P.X,P.Y};};
    Shell.Hit(Local(S.Centre),Local(S.Normal),S.Speed,S.Radius,S.Slip);
    F.Scratch(Local(S.Centre),Local(S.Normal),S.Slip,S.Speed,S.Radius);
    assert(Shell.Active());
    for (int Frame=0;Frame<30 && Shell.Active();++Frame)
    {
        Shell.Step(1./60);
        assert(F.Update(Shell.Positions()));
        for (const auto& P:F.Texels)
            assert(std::isfinite(P.X+P.Y+P.Z) && P.A>=0 && P.A<=1);
    }
    assert(!Shell.Active());
    const Point Contact=UE(S.Centre)*100, Normal=UE(S.Normal);
    const double Dent=F.At(Contact).Dot(Normal);
    if (S.Slip) assert(Dent>.15 && Dent<5.);
    else assert(Dent>8 && Dent<145);
    Shell.Step(.1);
    assert(F.Update(Shell.Positions()) && F.At(Contact).Dot(Normal)==Dent);
    std::cout<<"  "<<Dent;
}

// Центр передка, одинаковое сближение, противоположное скольжение.
// Проверяем остаточные смещения самих узлов, до добавления следов на краске.
static void Oblique(Body& Shell)
{
    constexpr int Row=Field::NX*Field::NY;
    const auto& Rest=Shell.Rest();
    for (const double Slip:{-12.,12.,40.})
    {
        Shell.Reset();
        const bool Graze=Slip==40.;
        Shell.Hit({0.,.58,Rest.back().Z},{0.,0.,-1.},Graze ? 1.6 : 16.,.16,Slip);
        assert(Shell.Active());
        Shell.Step(.5);
        assert(!Shell.Active());
        double Left=0.,Right=0.,Side=0.;
        for (int I=0;I<Field::Count;++I)
        {
            const auto D=Shell.Positions()[I]-Rest[I];
            assert(D.Squared()<(Graze ? .05*.05 : 2.25*2.25));
            if (I<Field::Count-Row) continue;
            // Средний ход двух внешних колонок по краям бампера.
            if (I%Field::NX<2) Right-=D.Z/(Field::NY*2);
            if (I%Field::NX>=Field::NX-2) Left-=D.Z/(Field::NY*2);
            Side-=D.X/Row;
        }
        if (Graze) assert(Shell.BrokenBeams()==0);
        else
        {
            // Положительное скольжение при нормали -Z уводит металл вправо (-X).
            assert(Slip>0. ? Right>Left+.10 && Side>.04 : Left>Right+.10 && Side<-.04);
            assert(Shell.BrokenBeams()>0);
        }
    }
    Shell.Reset();
}

int main(int Argc,char** Argv)
{
    const std::string Dir=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime";
    Body Shell;
    Field F;
    PosadkaDamage::Bodies Garage;
    assert(!Garage.Select(0) && !Garage.Select(-1));
    int Model=0;
    std::array<double,PosadkaDamage::Bodies::Size> Scar{};
    std::cout<<"Кузов, см  TestDamage  столб  бок  сзади  стена  ограда\n";
    for (const auto& Car:PosadkaDrive::Fleet)
    {
        const std::string Id=Car.Type;
        std::ifstream In(Dir+"/"+(Id=="sarai" ? "saray" : Id)+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
        assert(!Garage.Load((Model+1)%Garage.Size,Data));
        assert(Garage.Load(Model,Data) && !Garage.Load(Model,Data));
        assert(Garage.Select(Model) && !Garage.Damaged());
        assert(Garage.Grid.At({204,58,50}).Length()<1.e-5);
        Garage.Shell().Hit({-.58,.45,2.15},{0,0,-1},19,.19);
        Garage.Shell().Step(.12);
        assert(Garage.Refresh() && Garage.Damaged());
        Scar[Model++]=-Garage.Grid.At({204,58,50}).X;
        assert(Shell.Load(Data,Car.Kg));
        // У 1118 новый габарит и другая длина свесов исходной решётки.
        if (Model-1==5) PosadkaDamage::Bodies::FitShell(Shell,5);
        Oblique(Shell);
        assert(F.Init(Shell.Rest()));
        Clear(Shell,F);
        // Слабый удар в передок не должен самопроизвольно сминать короткий
        // задний свес. Смотрим все узлы пяти задних сечений, включая крышу.
        Shell.Hit({-.58,.45,2.15},{0,0,-1},1.6,.19);
        assert(Shell.Active());
        for (int Frame=0;Frame<30 && Shell.Active();++Frame)
        {
            Shell.Step(1./60);
            for (int I=0;I<5*Field::NX*Field::NY;++I)
                assert((Shell.Rest()[I]-Shell.Positions()[I]).Squared()<.01*.01);
        }
        assert(!Shell.Active());
        Clear(Shell,F);
        // В точности контрольное попадание TestDamage, включая момент замера.
        Shell.Hit({-.58,.45,2.15},{0,0,-1},19,.19);
        Shell.Step(.12);
        assert(F.Update(Shell.Positions()));
        const double Dent=-F.At({204,58,50}).X;
        assert(Dent==Scar[Model-1]);
        assert(Dent>7 && Dent<145);
        // Чужой файл с той же структурой не заменяет уже смятый кузов.
        assert(!Shell.Load(Data,Car.Kg+.002));
        assert(F.Update(Shell.Positions()) && -F.At({204,58,50}).X==Dent);
        std::cout<<Id<<"  "<<Dent;
        for (const auto& S:PosadkaDamage::Bench) Crash(Shell,F,S);
        std::cout<<std::endl;
    }
    // Смена машины посреди удара. Проверяем возврат незавершённых колебаний,
    // ремонт одного кузова и отсутствие смещений у соседнего.
    assert(!Garage.Select(Model));
    for (int Id=7;Id<PosadkaLineup::Count;++Id)
    {
        const int Base=PosadkaLineup::Cars[Id].Base;
        assert(Garage.Select(Base,Id) && !Garage.Damaged());
        assert(Garage.Shell().BrokenBeams()==0);
        Oblique(Garage.Shell());
        const double X=PosadkaLineup::Layout(Id).Extent.X*.01;
        Garage.Shell().Hit({-.35,.56,X},{0,0,-1},19.,.32);
        Garage.Shell().Step(.15);
        assert(Garage.Refresh() && Garage.Damaged());
        const auto A=Garage.Grid.At({X*100.,35.,56.});
        assert(A.X<-.5 && A.Length()<150.);
        assert(Garage.Select(Base) && Garage.Damaged());
        assert(Garage.Select(Base,Id) && Garage.Damaged());
        assert(Garage.Grid.At({X*100.,35.,56.}).X==A.X);
        Garage.Repair();
        assert(!Garage.Damaged() && Garage.Shell().BrokenBeams()==0);
    }
    std::cout<<"Oblique and grazing contact OK, "<<PosadkaLineup::Count<<" models\n";
    while (Model>0)
    {
        --Model;
        assert(Garage.Select(Model) && Garage.Damaged());
        assert(-Garage.Grid.At({204,58,50}).X==Scar[Model]);
        Garage.Shell().Step(.45);
        assert(Garage.Refresh() && !Garage.Shell().Active());
        Garage.Repair();
        assert(!Garage.Damaged() && Garage.Grid.At({204,58,50}).Length()<1.e-5);
        assert(Garage.AtStrut(1,{133,68,44}).Shift.Length()==0.);
    }
}
