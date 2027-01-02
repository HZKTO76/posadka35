// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/Panels.cpp -o Panels
// ./Panels unreal/Content/PosadkaData/runtime
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/Posadka35/PosadkaDoorway.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaSamaraParts.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaPanels;
using Field=PosadkaDamage::Field;
const Frame Road{67.,-942.5,-2.,.325,-3.6,2.1};
const char* Name="Panels";

void Require(bool Pass,const char* Message)
{
    if (!Pass)
    {
        std::cerr<<Name<<": "<<Message<<'\n';
        std::exit(1);
    }
}

Vec World(const Pose& P,Frame F,Vec Local={})
{
    return F.Place()+Turn(P.Origin+P.Apply(Local),-F.Yaw);
}

void CheckProfiles()
{
    for (int V=0; V<PosadkaLineup::Count; ++V)
    {
        const auto& Car=PosadkaLineup::Cars[V];
        Name=Car.Spec.Type;
        const int I=Profile(V,Car.Base);
        Require(I>=0 && I<int(std::size(Shapes)),"invalid body profile");
    }
    for (int V:{1,2,10,11,12,13,PosadkaLineup::Priora,PosadkaLineup::Kalina,PosadkaLineup::Ten,PosadkaLineup::Eleven,PosadkaLineup::Twelve,
                PosadkaLineup::Troyka,PosadkaLineup::Tico,PosadkaLineup::Lanos})
    {
        Name=PosadkaLineup::Cars[V].Spec.Type;
        const int I=Profile(V,PosadkaLineup::Cars[V].Base);
        const auto P=PosadkaLineup::Layout(V).Light;
        Require((I>=14 || I==4 || I==2 || I==8 || I==10 || I==11) && std::abs(Shapes[I].LensX*100-P.Y)<.01 &&
                std::abs(Shapes[I].LensY*100-P.Z)<.01,"lamp and mounting coordinates differ");
    }
    {
        Name="tico";
        constexpr int I=Profile(PosadkaLineup::Tico,2);
        const auto& S=Shapes[I];
        Panel Hood,Hatch;
        Hood.Hit(I,0,{0.,.70,S.Nose},{0.,0.,-1.},14.,.17);
        Hatch.Hit(I,12,{0.,.63,-S.RearBumper},{0.,0.,1.},14.,.17);
        Require(Hood.Moving && Norm(Hood.Pivot-Vec{0.,.89,.72})<.00001,"Tico bonnet pivot");
        Require(Hatch.Moving && Norm(Hatch.Pivot-Vec{0.,1.36,-1.42})<.00001 &&
                std::abs(Hatch.Half.X-.5492)<.00001 && std::abs(Hatch.Joint[2].At.X-.37)<.00001,
                "Tico hatch opening");
        Require(std::abs(S.FrontBumper+S.RearBumper-3.34)<.00001,"Tico overhangs");
        Hatch.Axis.Mode=1;
        Hatch.Pitch=1.23;
        const auto Open=Hatch.Local(12);
        for (int K:{1,2})
        {
            const Vec Pin=Hatch.Joint[K].At;
            Require(Norm(Open.Origin+Open.Apply(Pin)-Pin)<.00001,"Tico hinge moved");
        }
    }
    {
        Name="lanos";
        constexpr int I=Profile(PosadkaLineup::Lanos,3);
        const auto& S=Shapes[I];
        Panel Hood,Hatch;
        Hood.Hit(I,0,{0.,.72,S.Nose},{0.,0.,-1.},14.,.17);
        Hatch.Hit(I,12,{0.,.65,-S.RearBumper},{0.,0.,1.},14.,.17);
        Require(Hood.Moving && Norm(Hood.Pivot-Vec{0.,.94,.755})<.00001,"T100 bonnet pivot");
        Require(Hatch.Moving && Norm(Hatch.Pivot-Vec{0.,1.365,-1.33})<.00001 &&
            std::abs(Hatch.Half.X-.663)<.00001 && std::abs(Hatch.Joint[2].At.X-.42)<.00001,
            "T100 hatch hinges");
        Require(std::abs(S.FrontBumper-2.037)<.00001 && std::abs(S.RearBumper-2.024)<.00001 &&
            std::abs(S.DeckEdge-1.970)<.00001,"T100 overhangs");
        Hatch.Axis.Mode=1;
        Hatch.Pitch=1.23;
        const auto Open=Hatch.Local(12);
        for (int K:{1,2})
        {
            const Vec Pin=Hatch.Joint[K].At;
            Require(Norm(Open.Origin+Open.Apply(Pin)-Pin)<.00001,"T100 hatch hinge moved");
        }
    }
    Name="sarai";
    Require(std::abs(Cut[0].Back+1.026)<.001 && Cut[0].Deck==-1.8 && Cut[0].Top==1.415,
            "2104 rear door and hatch hinges");
    // Проём и передок кабриолета не зависят от формовки закрытых кузовов.
    const auto& Cabrio=Shapes[Profile(8,PosadkaLineup::Cars[8].Base)];
    Name="natasha";
    Require(Cabrio.LensX==.454 && Cabrio.LensY==.562 && Cabrio.Grille==.280,"wrong cabriolet front");
    Require(Cut[8].Middle<Cut[2].Middle-.2 && Cut[2].Back< -1. &&
            Profile(13,4)!=Profile(4,4),"wrong Samara door geometry");
    {
        constexpr int Id=PosadkaLineup::Torp;
        Name=PosadkaLineup::Cars[Id].Spec.Type;
        Panel Door;
        Door.Hit(Profile(Id,PosadkaLineup::Cars[Id].Base),12,{0.,.6,-1.96},{0,0,1},14.,.25);
        Require(Door.Moving && Norm(Door.Pivot-Vec{0.,1.34,-1.25})<.00001,"2114 hinge outside roof edge");
        Door.Axis.Mode=1;
        Door.Pitch=1.23;
        const auto Up=Door.Local(12);
        const Vec Edge=Up.Origin+Up.Apply({0.,1.3291,-1.2418});
        Require(Edge.Y<1.34 && Edge.Z< -1.25,"2114 glass through roof");
    }
    for (int V:{PosadkaLineup::Klassik,PosadkaLineup::Troyka})
    {
        Name=PosadkaLineup::Cars[V].Spec.Type;
        const int I=Profile(V,PosadkaLineup::Cars[V].Base);
        const bool Three=V==PosadkaLineup::Troyka;
        Require(I==(Three ? 14 : 22),"wrong round-headlight classic");
        const double Length=Three ? 411.6 : 426.44;
        const auto& S=Shapes[I];
        const auto L=PosadkaLineup::Layout(V);
        const auto Same=[](double A,double B){return std::abs(A-B)<.00001;};
        Require(L.SteeringFirst==PosadkaFleet::Cabin(PosadkaLineup::Cars[V].Source).SteeringFirst,"classic steering split");
        Require(Same(2.*(L.Extent.X+3.),Length) && Same(2.*(L.Extent.Y+2.),Three ? 167.094 : 167.12) &&
                Same(2.*L.Extent.Z+39.,145.5),"classic dimensions");
        Require(Same(L.Parked.X,Three ? 207.2 : 215.) && Same(L.Parked.Y,Three ? 84.75 : 87.8) && Same(L.Parked.Z,73.),"classic parked bounds");
        Require(Same(L.Light.X,Three ? 210.2 : 218.) && Same(L.Tail.X,Three ? -207.4 : -216.) &&
                Same(L.Tail.Y,Three ? 55.19 : 50.55) && Same(L.Tail.Z,Three ? 75.12 : 72.13),
                "classic light offsets");
        Require(Same(S.FrontBumper,Three ? 2.072 : 2.1418) && Same(S.RearBumper,Three ? 2.044 : 2.1226) &&
                Same(100.*(S.FrontBumper+S.RearBumper),Length),"classic bumper ends");
        for (int Id:{1,2})
        {
            const double Sign=Id==1 ? 1. : -1., End=Id==1 ? S.FrontBumper : -S.RearBumper;
            Panel Bar;
            Bar.Hit(I,Id,{0.,.45,End},{0.,0.,-Sign},14.,.17);
            Require(Bar.Moving && Same(Bar.Center.Y,.45) && Same(Bar.Half.Y,.073) &&
                    Same(Bar.Center.Z,End-Sign*.105) && Same(Bar.Joint[0].At.Z,End-Sign*.055),
                    "classic bumper height or mount");
        }
        Require(Same(Cut[I].Front,.86) && Same(Cut[I].Middle,-.24) && Same(Cut[I].Back,-1.025),
                "classic door edges");
        Panel Hood,Lid;
        const double Nose=Three ? 1.9672 : 2.0482;
        Hood.Hit(I,0,{0.,.784,Nose},{0.,0.,-1.},14.,.17);
        Require(Hood.Moving && Norm(Hood.Pivot-Vec{0.,.9803,.82033})<.00001 &&
                Norm(Hood.Joint[0].At-Vec{0.,.784,Nose})<.00001,"classic hood hinge or latch");
        Lid.Hit(I,12,{0.,.63,-S.RearBumper},{0.,0.,1.},14.,.17);
        Require(Lid.Moving && Norm(Lid.Pivot-Vec{0.,.983,-1.29})<.00001 &&
                Same(Lid.Center.Y-Lid.Half.Y,.56) && Same(Lid.Half.X,.68725) &&
                Same(Lid.Center.Z-Lid.Half.Z,Three ? -1.94117 : -2.0182),"classic boot aperture");
        for (auto* Piece:{&Hood,&Lid})
        {
            Piece->Axis.Mode=1;
            Piece->Pitch=.58;
            const auto Open=Piece->Local(Piece==&Hood ? 0 : 12);
            for (int K:{1,2})
            {
                const Vec Pin=Piece->Joint[K].At;
                Require(Norm(Open.Origin+Open.Apply(Pin)-Pin)<.00001,"classic hinge moved");
            }
            const Vec Latch=Piece->Joint[0].At;
            Require((Open.Origin+Open.Apply(Latch)-Latch).Y>.38,"classic panel did not lift");
        }
    }
    for (int V:{10,11})
    {
        Name=PosadkaLineup::Cars[V].Spec.Type;
        const int I=Profile(V,1);
        const auto& S=Shapes[I];
        const auto L=PosadkaLineup::Layout(V);
        Require(I!=1 && std::abs(S.FrontBumper+S.RearBumper-(V==10 ? 4.235 : 4.2259))<1.e-5,
            "classic sedan overhangs");
        Require(std::abs(L.Tail.Y-55.7)<.01 && std::abs(L.Tail.Z-77.06)<.01,"rear lamp mount");
        Panel Lid;
        Lid.Hit(I,12,{0.,.63,-S.RearBumper},{0,0,1},14.,.17);
        Require(Lid.Moving && Norm(Lid.Pivot-Vec{0.,.983,-1.29})<.00001,"classic boot hinge");
        Require(std::abs(Lid.Half.X-.68725)<1.e-5,"classic boot width");
    }
    for (int V:{PosadkaLineup::Priora,PosadkaLineup::Ten,PosadkaLineup::Eleven,PosadkaLineup::Twelve})
    {
        Name=PosadkaLineup::Cars[V].Spec.Type;
        const int I=Profile(V,PosadkaLineup::Cars[V].Base);
        const auto& S=Shapes[I];
        const bool Hatch=V==PosadkaLineup::Twelve,Wagon=V==PosadkaLineup::Eleven;
        const double Length=V==PosadkaLineup::Priora ? 435. : Wagon ? 428.5 : Hatch ? 417. : 426.5;
        Require(std::abs(100.*(S.RearBumper+S.FrontBumper)-Length)<.001,"wrong overhangs");
        Panel Lid;
        Lid.Hit(I,12,{0.,.63,-S.RearBumper},{0,0,1},14.,.17);
        const Vec Pivot=Wagon ? Vec{0.,1.39,-1.71} : Hatch ? Vec{0.,1.3865,-1.234} : Vec{0.,1.032,-1.4316};
        Require(Lid.Moving && Norm(Lid.Pivot-Pivot)<.00001,"lid hinge outside aperture");
        Require(std::abs(Lid.Joint[0].At.Z+S.DeckEdge-(Wagon ? .0774 : .027))<.00001,"latch outside lid");
        Lid.Axis.Mode=1;
        Lid.Pitch=.58;
        const Pose Open=Lid.Local(12);
        for (int K:{1,2})
        {
            const Vec Pin=Lid.Joint[K].At;
            Require(Norm(Open.Origin+Open.Apply(Pin)-Pin)<.00001,"hinge moved with glass");
        }
        const Vec Latch=Lid.Joint[0].At;
        const Vec Lift=Open.Origin+Open.Apply(Latch)-Latch;
        Require(Lift.Y>(Wagon ? .30 : .38),"lid did not rise");
        if (Wagon)
        {
            Require(I==10 && Norm(Latch-Vec{0.,.532,-2.024})<.00001,"wagon latch drift");
            Require(Lift.Z<-.34 && std::abs(Lid.Joint[2].At.X-.41)<.00001,"wagon tailgate hinge drift");
            Require(std::abs(Lid.Half.X-.5541)<.00001,"wagon tailgate width includes rear lights");
            const Vec Visor=Open.Origin+Open.Apply({0.,1.403,-1.70});
            Require(Visor.Z> -1.70 && Visor.Y<1.40,"wagon visor crossed roof");
        }
        Lid.Joint[1].Broken=true;
        const auto Tilt=Lid.Local(12);
        const Vec Last=Lid.Joint[2].At;
        Require(Norm(Tilt.Origin+Tilt.Apply(Last)-Last)<.00001,"remaining hinge moved");
        Panel Front;
        Front.Hit(I,1,{0.,.35,S.FrontBumper},{0,0,-1},14.,.17);
        Require(Front.Moving && std::abs(Front.Center.Z-S.FrontBumper+.105)<.00001 &&
                std::abs(Front.Joint[0].At.Z-S.FrontBumper+.055)<.00001,"front mount drift");
        Panel Rear;
        Rear.Hit(I,2,{0.,.35,-S.RearBumper},{0,0,1},14.,.17);
        Require(Rear.Moving && std::abs(Rear.Center.Z+S.RearBumper-.105)<.00001,"rear mount drift");
    }
    for (int I=0; I<int(std::size(Shapes)); ++I)
    {
        const auto& S=Shapes[I];
        const auto Label="profile "+std::to_string(I);
        Name=Label.c_str();
        const auto Strike=[&](int Id)
        {
            Panel Part;
            Part.Hit(I,Id,{S.LensX,S.LensY,S.Nose},{0,0,-1},16.,.10);
            Require(Part.Moving && Part.Half.X>0. && Part.Center.Y==(Id==5 ? S.GrilleHeight : S.LensY),
                    "invalid front attachment");
            for (const auto& Bolt:Part.Joint)
                Require(Bolt.Speed>0. && std::abs(Bolt.At.X)<Cut[I].Side &&
                        Bolt.At.Y>0. && Bolt.At.Y<S.Height,"invalid lamp or grille mount");
            return Part;
        };
        const auto Left=Strike(3),Right=Strike(4),Grille=Strike(5);
        Require(Left.Center.X==S.LensX && Right.Center.X==-S.LensX &&
                Left.Joint[0].Speed>Right.Joint[0].Speed,"lamp load transferred to opposite side");
        Require(Grille.Center.X==0. && Grille.Half.X==S.Grille,"wrong grille width");
        if (I==Profile(PosadkaLineup::Troyka,PosadkaLineup::Klassik))
        {
            Require(Norm(Left.Center-Vec{.53512,.67,1.97216})<.00001 && std::abs(Left.Half.X-.1698)<.00001 &&
                    std::abs(.6184-Left.Center.X)<Left.Half.X && std::abs(.4506-Left.Center.X)<Left.Half.X,
                    "2103 dual headlamp mount");
            Require(Norm(Grille.Center-Vec{0.,.66961,1.97324})<.00001 && std::abs(Grille.Half.X-.37005)<.00001,
                    "2103 grille mount");
        }
        if (I==Profile(PosadkaLineup::Klassik,PosadkaLineup::Klassik))
        {
            Require(Norm(Left.Center-Vec{.5368,.67,2.0342})<.00001 && std::abs(Left.Half.X-.164)<.00001 &&
                    std::abs(.6159-Left.Center.X)<Left.Half.X && std::abs(.4565-Left.Center.X)<Left.Half.X,
                    "2106 dual headlamp mount");
            Require(Norm(Grille.Center-Vec{0.,.6692,2.0481})<.00001 && std::abs(Grille.Half.X-.3726)<.00001,
                    "2106 grille mount");
        }
        if (I==Profile(PosadkaLineup::Priora,PosadkaLineup::Priora))
        {
            Require(Norm(Left.Center-Vec{.673,.6385,1.98})<.00001,"2170 low beam mount");
            Require(Norm(Grille.Center-Vec{0.,.614,2.095})<.00001,"2170 grille mount");
            Require(std::abs(Left.Joint[1].At.X-.79288)<.00001,"2170 headlamp outside wing");
        }
        if (I==Profile(PosadkaLineup::Kalina,PosadkaLineup::Kalina))
        {
            Require(I==11 && Norm(Left.Center-Vec{.5111,.6356,1.875})<.00001,"Kalina headlamp mount");
            Require(Norm(Grille.Center-Vec{0.,.61,1.955})<.00001,"Kalina grille mount");
        }
        Name="Panels";
    }
}

struct Fixture
{
    int Model=0;
    PosadkaSoft::Body Shell;
    Rack Parts;
    int Peak=0;

    void Load(int Index,const std::string& Dir)
    {
        Model=Profile(Index,Index);
        Name=Index ? PosadkaFleet::Cabin(Index).Id : "saray";
        std::ifstream File(Dir+"/"+Name+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        Require(Shell.Load(Bytes),"P35S");
    }

    void Hit(Vec P,Vec N,double Speed,double Radius,double Slip=0.)
    {
        Shell.Hit(P,N,Speed,Radius,Slip);
        Parts.Hit(Model,P,N,Speed,Radius,Slip);
    }

    void Expect(int Hood,int Front,int Rear) const
    {
        Require(Parts.Get(0,Road).Mode==Hood,"hood mode");
        Require(Parts.Get(1,Road).Mode==Front,"front mode");
        Require(Parts.Get(2,Road).Mode==Rear,"rear mode");
    }

    int Sparks() const
    {
        int Count=0;
        for (const auto& S:Parts.Sparks) if (S.Life>0)
        {
            Require(std::isfinite(S.X+S.Y+S.Z+S.Vx+S.Vy+S.Vz+S.Life+S.Heat) &&
                    S.Heat>=0 && S.Heat<=1 && S.Z>=Road.Z,"nonphysical spark");
            ++Count;
        }
        return Count;
    }

    void Advance(int Frames,double Dt=1./60.)
    {
        for (int N=0;N<Frames;++N)
        {
            const int Torn=Shell.BrokenBeams();
            Shell.Step(Dt);
            Require(Shell.BrokenBeams()>=Torn,"beams recovered without repair");
            Parts.Step(Dt,Shell,Road);
            Peak=std::max(Peak,Sparks());
            for(int I=0;I<Rack::Count;++I)
            {
                const auto P=Parts.Get(I,Road);
                Require(P.Origin.Squared()<1e5 && std::abs(P.Right.Squared()-1.)<1.e-7 &&
                        std::abs(P.Up.Squared()-1.)<1.e-7 && std::abs(P.Right.Dot(P.Up))<1.e-7 &&
                        Norm(Cross(P.Right,P.Up)-P.Forward)<1.e-7,"invalid pose");
                if (P.Mode<2) Require(!Parts.Frozen(I),"snapshot before release");
                if (I==3 || I==4)
                    Require(!Parts.Frozen(I) && !Parts.SheetBreaks(I),"rigid lamp has a sheet");
            }
        }
    }

    double Crush() const
    {
        double PeakMove=0.;
        for(std::size_t I=0;I<Shell.Rest().size();++I)
            PeakMove=std::max(PeakMove,Norm(Shell.Rest()[I]-Shell.Positions()[I]));
        return PeakMove;
    }

    void Repair()
    {
        Shell.Reset();
        Parts.Reset();
        Peak=0;
        Expect(0,0,0);
        Require(!Parts.Active() && !Shell.Active() && Sparks()==0 && Crush()==0.,"repair");
        Require(!Shell.BrokenBeams(),"broken beams after repair");
        for(int I=0;I<Rack::Count;++I)
            Require(!Parts.Frozen(I) && !Parts.Broken(I) && !Parts.SheetBreaks(I) && Parts.Get(I,Road).Mode==0,
                    "panel after repair");
    }

    void Independent(int I) const
    {
        const Frame Moved{69.5,-937.,-1.4,-.83,0.,0.};
        const Pose Before=Parts.Get(I,Road),After=Parts.Get(I,Moved);
        Require(Before.Mode>=2,"not free");
        for(Vec P:{Vec{},Vec{.7,.95,1.},Vec{-.33,.24,-2.}})
            Require(Norm(World(Before,Road,P)-World(After,Moved,P))<1e-8,"follows chassis");
    }

    void Settle(int Hood,int Front,int Rear)
    {
        for (int I=0;I<1200 && (Shell.Active() || Parts.Active());++I) Advance(1);
        Expect(Hood,Front,Rear);
        Require(!Parts.Active() && !Shell.Active() && !Sparks(),"assembly did not settle");
    }

    void Corner(int Side)
    {
        Repair();
        Hit({Side*.72,.64,2.05},{0,0,-1},16.,.10);
        Advance(12);
        const int Near=Side>0 ? 3:4,Far=Side>0 ? 4:3;
        Require(Parts.Broken(Near)==15 && Parts.Get(Near,Road).Mode==2,"struck lamp held");
        Independent(Near);
        Require(!Parts.Broken(Far) && !Parts.Get(Far,Road).Mode,"opposite lamp lost");
        Require(Parts.Get(Near+3,Road).Mode==1 && !Parts.Get(Far+3,Road).Mode,"wrong wing");
        Require(Parts.Get(5,Road).Mode==1 && Parts.Broken(5)==(Side>0?10:5),"wrong grille mounts");
    }

    void FrontPanels() const
    {
        for(int I=3;I<8;++I)
        {
            Require(Parts.Get(I,Road).Mode==2 && Parts.Broken(I)==15,"front attachment retained");
            Independent(I);
        }
        // Одна текстура кузова, ошибочно назначенная всем листам, тоже
        // могла бы показывать вмятину. Проверяем отдельно их поля смещений.
        for(int I:{0,1,5,6,7})
        {
            const auto* F=Parts.Frozen(I);
            Require(F && F->Texels.size()==Field::Rows*Field::Width,"missing sheet");
            double PeakShift=0.;
            for(int K=0;K<Field::Band;++K)
            {
                const double D=F->Texels[K].Vector().Length();
                Require(std::isfinite(D) && D<225.,"invalid sheet displacement");
                PeakShift=std::max(D,PeakShift);
            }
            Require(PeakShift>1.,"flat sheet");
            for(int J=0;J<I;++J) if(const auto* Prior=Parts.Frozen(J))
            {
                Require(F->Texels.data()!=Prior->Texels.data(),"shared sheet");
                // Левое и правое крылья при центральном ударе симметричны.
                if (I!=7 || J!=6)
                    Require(std::memcmp(F->Texels.data(),Prior->Texels.data(),Field::Band*sizeof(F->Texels[0]))!=0,
                            "same displacement on unrelated sheets");
            }
        }
    }

    void CheckDaewoo(int Id)
    {
        Name=PosadkaLineup::Cars[Id].Spec.Type;
        Model=Profile(Id,PosadkaLineup::Cars[Id].Base);
        const auto& S=Shapes[Model];
        // Различаем отказ защёлки и отрыв пятой двери от кузова.
        for (double Speed:{2.,13.,25.})
        {
            Repair();
            Hit({0.,.48,-S.RearBumper},{0.,0.,1.},Speed,.72);
            Advance(12);
            const int State=Speed<10. ? 0 : Speed<20. ? 1 : 2;
            Require(Parts.Get(12,Road).Mode==State && Parts.HatchOnHinges()==(State!=2),
                    "Daewoo latch/hinge state");
            Require(!Parts.Broken(1),"Daewoo rear impact broke front lights");
            if (State==2) Independent(12);
        }
        for (double Speed:{2.,17.})
        {
            Repair();
            Hit({0.,.48,S.FrontBumper},{0.,0.,-1.},Speed,.72);
            Advance(12);
            for (int K:{1,3,4,5})
                Require(Parts.Get(K,Road).Mode==(Speed<10. ? 0 : 2),"Daewoo lamp, grille or bumper mount");
            for (int Style:{0,1,2})
                Require(PosadkaSamara::FogEnabled(true,PosadkaSamara::HasFog(Id,Style),
                    !Parts.Broken(1))==(Style!=0 && Speed<10.),"Daewoo fog lamp after impact");
            Require(Parts.HatchOnHinges() && !Parts.Broken(12),"Daewoo front impact broke hatch");
        }
        Repair();
    }

    void CheckTroyka()
    {
        Name=PosadkaLineup::Cars[PosadkaLineup::Troyka].Spec.Type;
        Model=Profile(PosadkaLineup::Troyka,1);
        Corner(-1);
        Corner(1);
        const auto CheckFog=[&](bool Expected)
        {
            for (int Style:{0,1,2})
            {
                const bool Lens=PosadkaSamara::HasFog(PosadkaLineup::Troyka,Style);
                const bool Intact=!Parts.Broken(1);
                Require(PosadkaSamara::FogEnabled(true,Lens,Intact)==Expected,"2103 lamp power after impact");
                Require(!PosadkaSamara::FogEnabled(false,Lens,Intact),"2103 fog lights on in garage");
            }
        };
        Repair();
        Hit({0.,.45,2.072},{0.,0.,-1.},2.,.40);
        Advance(12);
        CheckFog(true);
        // У коротких крыльев 2103 при первом значении скорости на каждом
        // борту удерживается одно крепление. Более сильный удар отрывает оба.
        for (double Speed:{33.,40.})
        {
            Repair();
            Hit({0.,.45,2.072},{0.,0.,-1.},Speed,1.2);
            Advance(12);
            Expect(2,2,0);
            CheckFog(false);
            for (int Id:{3,4,5})
                Require(Parts.Get(Id,Road).Mode==2 && Parts.Broken(Id)==15,"2103 front lamps or grille held");
            if (Speed==40.) FrontPanels();
            else for (int Id:{6,7})
                Require(Parts.Get(Id,Road).Mode==1 && Parts.Broken(Id)==14,"2103 wing mount");
        }
        Repair();
        Hit({0.,.45,-2.044},{0.,0.,1.},25.,1.2);
        Advance(24,1./120.);
        Expect(0,0,2);
        CheckFog(true);
        Require(Parts.Broken(12)==7 && Parts.Frozen(12),"2103 boot hinges");
        Independent(12);
    }

    void Run(const Shape& Report)
    {
        for(int Side:{-1,1})
        {
            const int Door=Side<0 ? 9:8;
            Repair();
            const auto Pull=PosadkaDoorway::Locate(PosadkaLineup::Torp,8.,-Side*148.5);
            const auto Other=PosadkaDoorway::Locate(PosadkaLineup::Torp,8.,Side*148.5);
            const auto Back=PosadkaDoorway::Locate(PosadkaLineup::Torp,-91.,-Side*148.5);
            Require(Pull.Leaf()==Door && Back.Leaf()==Door+2 && Pull.Fixed(Parts),"repaired pull");
            Hit({Side*.83,.57,.12},{-1.*Side,0,0},16.,.27);
            Advance(20);
            Require(Parts.Get(Door,Road).Mode==1 && Parts.Broken(Door)==1,"door latch and hinges");
            Require(Parts.Get(Door,Road).Forward.X*Side<-.25,"wrong door swing");
            Require(!Pull.Fixed(Parts) && Other.Fixed(Parts) && Back.Fixed(Parts),"reach on swinging door");
            for(int K=0;K<Rack::Count;++K)
                if(K!=Door) Require(!Parts.Broken(K),"transferred door damage");
            // Повторный удар вдоль передней стойки рвёт оставшиеся петли.
            Hit({Side*.83,.58,.78},{-1.*Side,0,0},39.,.46);
            Advance(14);
            Require(Parts.Frozen(Door) && Parts.Broken(Door)==7,"door did not separate");
            Require(!Pull.Fixed(Parts) && Other.Fixed(Parts),"reach on detached door");
            Independent(Door);
            Settle(0,0,0);
        }
        Repair();
        Hit({0,.45,2.15},{0,0,-1},2.,.40);
        Advance(12);
        Expect(0,0,0);
        Require(!Peak && !Shell.BrokenBeams(),"parking touch");
        for(int I=0;I<Rack::Count;++I)
            Require(!Parts.Broken(I) && !Parts.SheetBreaks(I) && !Parts.Get(I,Road).Mode,"weak impact tore panel");
        Corner(-1);
        Corner(1);

        Repair();
        Hit({-.72,.55,0},{1,0,0},18.,.20,6.);
        Advance(12);
        Expect(0,0,0);
        Require(Peak>0 && Crush()>.015,"side scrape");

        Repair();
        Hit({-.59,.45,2.02},{.6,0,-.8},13.,.19);
        Advance(12);
        Expect(1,1,0);
        Require(Parts.Broken(0)==1 && Parts.Broken(1)==5,"wrong corner or hood latches");

        // Те же два удара, что в APosadkaCivilCar::TestDamage на пяти машинах потока.
        Repair();
        Hit({-.58,.45,2.15},{0,0,-1},19.,.19);
        Advance(1,.1);
        for(int I=0;I<Rack::Count;++I) Require(!Parts.Frozen(I),"premature freeze");
        const int FirstBreaks=Shell.BrokenBeams();
        Hit({0,.45,2.15},{0,0,-1},33.,1.2);
        Advance(3,.1);
        Expect(2,2,0);
        Require(Parts.Frozen(0) && Parts.Frozen(1) && !Parts.Frozen(2),"repeat collision");
        Require(Shell.BrokenBeams()>FirstBreaks && Parts.Get(3,Road).Mode>=2 && Parts.Get(4,Road).Mode>=2,
                "repeat collision did not propagate");

        Repair();
        Hit({0,.45,2.15},{0,0,-1},33.,1.2);
        // Эталон без скорости шасси получает ту же решётку и импульс.
        Rack Still=Parts;
        Frame Stop=Road;
        Stop.Vx=Stop.Vy=0;
        for(int I=0;I<12;++I)
        {
            Advance(1);
            Still.Step(1./60.,Shell,Stop);
        }
        Expect(2,2,0);
        Require(Peak>0 && Parts.Broken(0)==7 && Parts.Broken(1)==15 && !Parts.Broken(2),"front mounts");
        const int Fractures=Shell.BrokenBeams();
        Require(Fractures>0,"no broken beams in frontal crash");
        FrontPanels();
        const double Displacement=Crush();
        Require(Displacement>.1 && Displacement<2.25,"crush distance");
        const int FrontSparks=Peak;
        const Vec Speed{-Road.Vy,0,Road.Vx};
        for(int I=0;I<2;++I)
        {
            Independent(I);
            const Vec Drift=World(Parts.Get(I,Road),Road)-World(Still.Get(I,Stop),Stop);
            Require(Drift.Dot(Speed)>.02 && Norm(Cross(Drift,Speed))<1.e-7,"inherited velocity");
            const auto* Snap=Parts.Frozen(I);
            Require(Snap && Snap->Texels.size()==Field::Rows*Field::Width,"no WPO snapshot");
        }
        const auto Saved=Parts.Frozen(1)->Texels;
        const auto Grille=Parts.Frozen(5)->Texels;
        Settle(3,3,0);
        for(int I=0;I<8;++I) if(I!=2)
        {
            Independent(I);
            Require(Parts.Get(I,Road).Mode==3,"debris not at rest");
        }
        const int FrontBreaks=Shell.BrokenBeams();
        const Vec Rest=World(Parts.Get(1,Road),Road);
        Hit({0,.45,-2.15},{0,0,1},25.,1.2);
        Advance(12);
        Expect(3,3,2);
        Require(Shell.BrokenBeams()>FrontBreaks,"rear impact did not break more beams");
        Require(Parts.Frozen(5) && Parts.Frozen(5)->Texels.size()==Grille.size() &&
                !std::memcmp(Grille.data(),Parts.Frozen(5)->Texels.data(),Grille.size()*sizeof(Grille[0])),
                "grille changed after rear impact");
        Require(Norm(World(Parts.Get(1,Road),Road)-Rest)<1e-9,"second impact moves debris");
        Require(Parts.Frozen(1) && Parts.Frozen(1)->Texels.size()==Saved.size() &&
                !std::memcmp(Saved.data(),Parts.Frozen(1)->Texels.data(),Saved.size()*sizeof(Saved[0])),
                "second impact deforms debris");

        Repair();
        Hit({0,.45,-2.15},{0,0,1},25.,1.2);
        Advance(24,1./120.);
        Expect(0,0,2);
        Require(Parts.Broken(2)==15 && Parts.Frozen(2) && Peak>0 && Shell.BrokenBeams()>0,"rear mounts");
        Require(Parts.Broken(12)==7 && Parts.Frozen(12),"boot hinges");
        Independent(12);
        for(int I=3;I<12;++I)
            Require(!Parts.Broken(I) && !Parts.Get(I,Road).Mode,"rear impact hit front");
        Independent(2);
        Settle(0,0,3);
        Independent(2);
        Repair();
        std::cout<<Name<<' '<<Report.Nose<<' '<<Report.Hinge<<' '<<Report.Height<<' '<<Report.Lip<<' '<<Report.Width
                 <<' '<<Displacement<<' '<<FrontSparks<<' '<<Fractures<<'\n';
    }
};
}

int main(int Argc,char** Argv)
{
    const bool Source=Argc==3 && !std::strcmp(Argv[2],"--source-geometry");
    if(Argc!=2 && !Source) return 2;
    CheckProfiles();
    for(int I=0;I<7;++I)
    {
        Fixture Car;
        Car.Load(I,Argv[1]);
        // На «Наташе» остался исходный капот klin. JS сверяет панели до
        // формовки, SamaraEdges — готовую штамповку. Удары всегда по игровой машине.
        // Сохраняем и исходный профиль 1 для сравнения капота до формовки 2106.
        const int Body=Source && I==2 ? Profile(8,I) : Source && I==1 ? 1 : Car.Model;
        Car.Run(Shapes[Body]);
        if (I==1) Car.CheckTroyka();
        if (I==2) Car.CheckDaewoo(PosadkaLineup::Tico);
        if (I==3) Car.CheckDaewoo(PosadkaLineup::Lanos);
    }
}
