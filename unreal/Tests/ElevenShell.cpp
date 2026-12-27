// c++ -std=c++20 -O1 unreal/Tests/ElevenShell.cpp -o ElevenShell && ./ElevenShell
#include "../Source/Posadka35/PosadkaBodies.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int Argc,char** Argv)
{
    using PosadkaDamage::Bodies;
    using PosadkaDamage::Field;
    using PosadkaSoft::Vec;
    constexpr int Id=PosadkaLineup::Eleven,Base=PosadkaLineup::Cars[Id].Base;
    constexpr int Profile=PosadkaPanels::Profile(Id,Base);
    static_assert(Base==4 && PosadkaLineup::Cars[Id].Source==Base && Profile==10);
    const std::string Dir=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime";
    std::ifstream In(Dir+"/partner.soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    Bodies Garage;
    assert(Garage.Load(Base,Data) && Garage.Select(Base,Id));
    auto& Shell=Garage.Shell();
    auto& Parts=Garage.Panels();
    const auto& Grid=Shell.Rest();
    const auto At=[&](int I,int J,int K){return Grid[I+Field::NX*(J+Field::NY*K)];};
    const auto Close=[](double A,double B){return std::abs(A-B)<.001;};
    assert(Close(.01*PosadkaLineup::Hub(0,Id).X-Grid.back().Z,-.829));
    assert(Close(.01*PosadkaLineup::Hub(2,Id).X-Grid.front().Z,.964));
    assert(Close(Grid.back().Z-Grid.front().Z,4.285));
    assert(Close(At(6,0,8).X,.84));
    // Нижний край стекла, ось петель и металл крыши до рейлингов.
    const auto Hinge=PosadkaPanels::Cut[Profile];
    assert(Close(At(3,4,2).Z,-2.0155) && Close(At(3,4,2).Y,.995));
    assert(Close(At(3,4,3).Z,-1.873) && Close(At(3,4,3).Y,1.186));
    assert(Close(At(3,4,4).Z,Hinge.Deck) && Close(At(3,4,4).Y,Hinge.Top));
    assert(Close(At(3,4,7).Y,1.418) && Close(At(3,4,8).Y,1.42));
    for (int K=0;K<Field::NZ;++K)
    for (int J=0;J<Field::NY;++J)
    for (int I=0;I<Field::NX;++I)
    {
        const auto P=At(I,J,K);
        assert(Close(P.X,-At(Field::NX-1-I,J,K).X));
        assert(Close(P.Y,At(0,J,K).Y) && Close(P.Z,At(0,0,K).Z));
        assert(P.Y<=1.421 && Close(At(I,0,K).Y,.14));
        if (I) assert(P.X>At(I-1,J,K).X+.10);
        if (J) assert(P.Y>At(I,J-1,K).Y+.08);
        if (K) assert(P.Z>At(I,J,K-1).Z+.06);
    }

    const auto Impact=[&](Vec Contact,Vec Normal,double Speed,double Width)
    {
        Garage.Repair();
        Shell.Hit(Contact,Normal,Speed,Width);
        Parts.Hit(Profile,Contact,Normal,Speed,Width);
        for (int I=0;I<24;++I)
        {
            Shell.Step(1./120.);
            Parts.Step(1./120.,Shell,{});
        }
        assert(Garage.Refresh());
        for (const auto& P:Shell.Positions()) assert(std::isfinite(P.Squared()));
    };
    // Умеренный удар открывает дверь на петлях, сильный отрывает её
    // вместе с деформированным листом.
    const auto RearImpact=[&](double Speed)
    {
        Impact({0,.51,-2.15},{0,0,1},Speed,.46);
        for (int I=0;I<12;++I) if (I!=2) assert(!Parts.Broken(I));
        return Garage.Grid.At({-215,0,51}).X;
    };
    assert(std::abs(RearImpact(1.6))<1. && !Shell.BrokenBeams() && !Parts.Broken(12));
    assert(RearImpact(14.)>5. && Parts.Broken(12)==1);
    const auto Gate=Parts.Get(12,{});
    assert(Gate.Mode==1 && !Parts.Frozen(12) && Parts.HatchOnHinges());
    for (double Side:{-1.,1.})
    {
        const Vec Pin{Side*Hinge.DeckPin,Hinge.Top,Hinge.Deck};
        assert((Gate.Origin+Gate.Apply(Pin)-Pin).Squared()<1.e-10);
    }
    const Vec Lip{0,Hinge.Bottom,-PosadkaPanels::Shapes[Profile].DeckEdge};
    const auto Rise=Gate.Origin+Gate.Apply(Lip)-Lip;
    assert(Rise.Y>.2 && Rise.Z<-.2);
    // При обрыве замка и одной петли третий стоп ещё подключён.
    Impact({.41,.51,-2.15},{0,0,1},21.,.16);
    assert(Parts.Broken(12)==5 && Parts.Get(12,{}).Mode==1 && Parts.HatchOnHinges());
    const auto Crush=RearImpact(25.);
    assert(Crush>5. && Crush<150. && Shell.BrokenBeams()>0);
    assert(Parts.Broken(12)==7 && Parts.Get(12,{}).Mode==2 && Parts.Frozen(12));
    assert(!Parts.HatchOnHinges());
    for (int Other:{Base,PosadkaLineup::Ten,PosadkaLineup::Twelve})
    {
        assert(Garage.Select(Base,Other) && !Garage.Damaged() && !Garage.Panels().Broken(12));
        assert(!Garage.Shell().BrokenBeams() && Garage.Grid.At({-215,0,51}).Length()==0.);
        if (Other==PosadkaLineup::Twelve)
            for (std::size_t I=0;I<Grid.size();++I) if (Grid[I].Z>0)
                assert((Grid[I]-Garage.Shell().Rest()[I]).Squared()<1.e-10);
    }
    assert(Garage.Select(Base,Id) && Garage.Damaged() && Garage.Panels().Frozen(12));
    assert(Close(Crush,Garage.Grid.At({-215,0,51}).X));
    Garage.Repair();
    assert(!Garage.Damaged() && !Parts.Broken(12) && !Parts.Frozen(12) && Parts.HatchOnHinges());
    assert(!Shell.BrokenBeams() && Garage.Grid.At({-215,0,51}).Length()==0.);
    // Боковой удар в заднюю дверь не выбивает замок с противоположной стороны.
    for (int Door:{10,11})
    {
        const double Side=Door==10 ? 1. : -1.;
        Impact({Side*.84,.78,-.80},{-Side,0,0},14.,.20);
        assert(Side*Garage.Grid.At({-80,-84*Side,78}).Y>5.);
        for (int I=8;I<=12;++I) assert(Parts.Broken(I)==(I==Door ? 1 : 0));
    }
    std::cout<<"2111: "<<Grid.size()<<" nodes, wagon roof, tailgate, impacts and reset OK\n";
}
