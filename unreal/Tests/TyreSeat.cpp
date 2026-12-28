// g++ -std=c++20 -O2 Tests/TyreSeat.cpp -o TyreSeat
// node ../tools/test/unreal-style.mjs ./TyreSeat Content/PosadkaData Content/PosadkaData/runtime/stance.bin
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include "../Source/Posadka35/PosadkaFleetFit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "ReadCatalog.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
// Независимая выборка поперечного сечения шины в плоскости пятна контакта.
// Проверяем фактическую высоту после Material WPO и наклона ступицы.
struct ProfileCheck
{
    double Scale,Width,Angle,Collapse,Amount;
    bool Split;
    template<class Rows>
    double Lower(const Rows& Profile) const
    {
        assert(!Profile.empty());
        double Depth=0.;
        for (const auto& [Y,R]:Profile)
        {
            const double Floor=28.48-Amount;
            double X=R,Side=Y;
            if (Split && Amount>0.)
            {
                const auto Wall=PosadkaDrive::Smooth(Floor-3.5,Floor,X);
                const auto Edge=PosadkaDrive::Smooth(4.,8.3,std::abs(Y));
                Side+=std::copysign(Wall*Edge*std::min(.31*Amount,1.28),Y);
                const double Shoulder=PosadkaDrive::Smooth(7.,8.3,std::abs(Y));
                X-=std::max(0.,X-Floor+.0005*Shoulder*std::max(0.,27.25-X));
            }
            if (!Split) X*=1.-Collapse;
            Depth=std::max(Depth,X*Scale*std::cos(Angle)-Side*Width*std::sin(Angle));
        }
        return Depth-.4*Scale*(Split ? 1. : 1.-Collapse);
    }
};

struct Result
{
    int Rows=0,Limited=0,Extreme=0;
    double ActualRim=100.;int ActualCount=0;
    double Prior=0.,After=0.,Repaired=0.,MaxTravel=0.,RimGap=100.,MaxLimit=0.;
};

void Test(int Id,const PosadkaStyle::Catalog& C,const PosadkaStance::Fit& Map,int I,bool Split,Result& R)
{
    const double Scale=PosadkaLineup::WheelScale(Id),Width=PosadkaLineup::WheelWidthScale(Id);
    const PosadkaStance::FleetFit Fit{Id,&Map};
    PosadkaDrive::State Drive;
    Drive.Spec=PosadkaLineup::Cars[Id].Spec;
    auto& Damage=Drive.Tyres;
    assert(Damage.Pierce(I));
    if (Split) Damage.SetRim(I/2,C.Diameter(I>=2));
    for (double Tilt:{0.,.1,.2})
    for (double Air:{1.,.95,.5,0.})
    {
        Damage.Air[I]=Air;
        ProfileCheck Check{Scale,Width,Tilt,0.,0.,Split};
        const double Rest=Fit.TyreSeat(C,I,Check);
        Check.Collapse=Damage.Collapse(I);
        Check.Amount=PosadkaTyres::MaterialDrop(Damage,I);
        const double Height=Fit.TyreSeat(C,I,Check);
        const auto Lower=Fit.TyreSeat(C,I,PosadkaTyres::Seat(Damage,Id,I,Split,Tilt));
        assert(Lower>=0. && std::isfinite(Lower));
        if (Air==1.) assert(Lower==0.);
        const double Centre=Rest-Lower;
        if (Split)
        {
            const double Lip=Scale*Damage.RimRadius[I/2]*std::cos(Tilt)+7.68*Width*std::sin(Tilt);
            R.RimGap=std::min(R.RimGap,Centre-Lip);
            if (const auto* Rim=C.Find("rims"); Rim && (!Id || C.Visible().at(PosadkaStyle::WheelKey("rims",I>=2))))
            {
                bool Sampled=false;
                for (const auto& [Y,Radius]:Map.WheelProfile(C.WheelMesh(*Rim,I)))
                {
                    R.ActualRim=std::min(R.ActualRim,Centre-Radius*Scale*std::cos(Tilt)+Y*Width*std::sin(Tilt));
                    Sampled=true;
                }
                R.ActualCount+=Sampled;
            }
        }
        for (double Z:{-1.,0.,3.})
        for (double Drop:{0.,.06,.12})
        {
            Drive.Lowering=Drop;
            const double Travel=PosadkaTyres::StandTravel(Drive,Lower,Z);
            assert(Travel>=-100.*Drive.Rebound() && Travel<=100.*Drive.Compression());
            const double Excess=std::max(0.,Lower+Z-100.*Drive.Rebound());
            const double Error=Rest+Z+Travel-Height;
            if (Drop==0.)
            {
                ++R.Rows;
                R.Prior=std::max(R.Prior,std::abs(Rest-Height));
                R.After=std::max(R.After,std::abs(Error));
                R.MaxTravel=std::max(R.MaxTravel,std::abs(Travel));
                assert(Excess==0.);
            }
            if (Drop==.12)
            {
                ++R.Extreme;
                if (Excess>0.) ++R.Limited;
                R.MaxLimit=std::max(R.MaxLimit,Excess);
            }
            assert(std::abs(Error-Excess)<1.e-6);
            const double Restored=PosadkaTyres::RepairedTravel(Drive,Damage,I,Travel,true,false,1.);
            R.Repaired=std::max(R.Repaired,std::abs(Restored));
            assert(Restored==0.);
            const double Road=Drive.RestStroke(-100.*Drive.Spec.WheelRadius*Damage.Collapse(I)/.98,0.,true);
            assert(std::abs(PosadkaTyres::RepairedTravel(Drive,Damage,I,Road,false,true,.98))<1.e-8);
            assert(PosadkaTyres::RepairedTravel(Drive,Damage,I,-4.,false,false,.98)==-4.);
        }
    }
    Damage.Overturned=true;
    assert(PosadkaTyres::RepairedTravel(Drive,Damage,I,2.,false,true,1.)==0.);
    if (Split) assert(Fit.TyreSeat(C,I,PosadkaTyres::Seat(Damage,Id,I,true,.2))==0.);
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    PosadkaStickers::Editor Editor;
    const auto Source=PosadkaFixture::Read(Editor);
    std::ifstream File(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(File),{}};
    PosadkaStance::Fit Map;
    if (!Map.Load(Data)) return 2;
    std::cout<<"variant,car,cases,old_gap_cm,new_gap_cm,repair_cm,max_travel_cm,min_lip_cm,limited_at_120mm,extreme_cases,max_limited_gap_cm,profile_count,rim_profile_gap_cm\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const auto& Model=PosadkaLineup::Cars[Id];
        PosadkaStyle::FleetWheels Wheels;
        if (Id)
        {
            const auto Centre=[&](int I)
            {
                constexpr PosadkaOrbit::Vec Front[]={{},{.691510737,.280800008,1.27},{.701519765,.280800008,1.29},
                    {.707212260,.280800008,1.295},{.717848379,.280800008,1.305},{.727474455,.280800008,1.30},
                    {.727769193,.280800008,1.305}};
                constexpr PosadkaOrbit::Vec Rear[]={{},{.692722920,.280800008,-1.15},{.704660990,.280800008,-1.17},
                    {.710060015,.280800008,-1.175},{.720410243,.280800008,-1.185},{.730199906,.280800008,-1.18},
                    {.730361555,.280800008,-1.185}};
                if (!PosadkaLineup::CustomHubs(Id)) return (I<2 ? Front : Rear)[Model.Source];
                const auto H=PosadkaLineup::Hub(I,Id);
                return PosadkaOrbit::Vec{H.Y,H.Z,H.X}*.01;
            };
            if (!Wheels.Init(Source,Model.Base,Centre(1),Centre(3),false,Id==PosadkaLineup::Matiz,Id==PosadkaNiva::Model,
                PosadkaStyle::FleetWheels::BodyIndex(Id),true,PosadkaLineup::Offroad(Id))) return 2;
        }
        auto C=Id ? Wheels.Menu : Source;
        Result R;
        for (int I=0;I<4;++I) Test(Id,C,Map,I,!Id || PosadkaLineup::SplitRims(Id),R);
        for (int Size=0;Size<4;++Size)
        for (int Tyre=0;Tyre<11;++Tyre)
        {
            for (bool Rear:{false,true})
            {
                C.Installed.at(PosadkaStyle::WheelKey("rimSize",Rear))=Size;
                C.Installed.at(PosadkaStyle::WheelKey("rims",Rear))=1;
                C.Installed.at(PosadkaStyle::WheelKey("tyre",Rear))=Tyre;
            }
            for (int I=0;I<4;++I) Test(Id,C,Map,I,true,R);
        }
        assert(R.Rows>0 && R.Prior>3. && R.After<1.e-6 && R.Repaired==0.);
        assert(R.MaxTravel<=12.5 && R.RimGap>.3 && R.ActualCount>0 && R.ActualRim>.3);
        assert(R.Limited>0 && R.Limited<R.Extreme);
        std::cout<<Id<<','<<Model.Spec.Type<<','<<R.Rows<<','<<R.Prior<<','<<R.After<<','<<R.Repaired<<','
            <<R.MaxTravel<<','<<R.RimGap<<','<<R.Limited<<','<<R.Extreme<<','<<R.MaxLimit<<','<<R.ActualCount<<','<<R.ActualRim<<std::endl;
    }
}
