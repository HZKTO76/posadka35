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
    bool Stock13=false;
    double Opening=0.;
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
                const double Gap=X-Floor+.0005*Shoulder*std::max(0.,27.25-X);
                double Push=std::max(0.,Gap);
                if (Stock13)
                {
                    // Та же дуга TYRE_CONTACT в виде кусочной параболы.
                    const double Chord=std::clamp(27.25-X,0.,7.);
                    const double H=Gap+.015*Chord*Chord;
                    const double Smooth=std::abs(H)<.78 ? (H+.78)*(H+.78)/3.12 : std::max(0.,H);
                    const double Blend=PosadkaDrive::Smooth(7.25,8.3,std::abs(Y))*
                        PosadkaDrive::Smooth(.75,4.,Amount)*(1.-PosadkaDrive::Smooth(0.,.25,Opening));
                    Push+=Blend*std::max(0.,Smooth-Push);
                }
                X-=Push;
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
    const bool Factory=Id!=0 && Fit.FactoryTyre(C,I>=2);
    for (double Tilt:{0.,.1,.2})
    for (double Air:{1.,.95,.5,0.})
    {
        Damage.Air[I]=Air;
        ProfileCheck Check{Scale,Width,Tilt,0.,0.,Split,Factory && C.Diameter(I>=2)==2};
        const double Rest=Fit.TyreSeat(C,I,Check);
        Check.Collapse=Damage.Collapse(I);
        Check.Amount=PosadkaTyres::MaterialDrop(Damage,I);
        const double Height=Fit.TyreSeat(C,I,Check);
        const auto Lower=Fit.TyreSeat(C,I,PosadkaTyres::Seat(Damage,Id,I,Split,Tilt,Factory));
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
// Штатная Самара до смены дисков. Замеряем высоту по ходу стойки, чтобы
// случайное отключение нового профиля не скрылось в сводке по 24 машинам.
void Samara(const PosadkaStyle::Catalog& C,const PosadkaStance::Fit& Map)
{
    constexpr int Id=PosadkaLineup::Torp;
    const PosadkaStance::FleetFit Fit{Id,&Map};
    double Change=0.,Gap=100.,Error=0.,Clamped=0.;
    int Cases=0;
    for (int I=0;I<4;++I)
    {
        assert(Fit.FactoryTyre(C,I>=2) && C.Diameter(I>=2)==2);
        PosadkaDrive::State Drive;
        Drive.Spec=PosadkaLineup::Cars[Id].Spec;
        auto& T=Drive.Tyres;
        T.SetRim(I/2,C.Diameter(I>=2));
        assert(T.Pierce(I));
        for (int Tilt=0;Tilt<=20;++Tilt)
        for (int Air=0;Air<=100;++Air)
        {
            const double A=.01*Tilt;
            T.Air[I]=.01*Air;
            ProfileCheck Check{PosadkaLineup::WheelScale(Id),PosadkaLineup::WheelWidthScale(Id),A,0.,0.,true,true};
            const double Rest=Fit.TyreSeat(C,I,Check);
            Check.Amount=PosadkaTyres::MaterialDrop(T,I);
            const auto Lower=[&](bool Factory){return Fit.TyreSeat(C,I,PosadkaTyres::Seat(T,Id,I,true,A,Factory));};
            const double Prior=Lower(false),Current=Lower(true);
            const double Centre=Rest+PosadkaTyres::StandTravel(Drive,Current,0.);
            const double Lip=(19.1*Check.Scale*std::cos(A)+7.68*Check.Width*std::sin(A));
            const double Depth=Fit.TyreSeat(C,I,Check);
            // При почти полном давлении плечо немного расширяется вбок.
            // Штатный ограничитель не поднимает стойку выше исходной высоты.
            if (Depth>Rest+1.e-9)
            {
                assert(Current==0. && Prior==0. && Check.Amount<=.75);
                Clamped=std::max(Clamped,Depth-Rest);
            }
            Error=std::max(Error,std::abs(Centre-std::min(Rest,Depth)));
            Gap=std::min(Gap,Centre-Lip);
            Change=std::max(Change,Current-Prior);
            assert(Current>=Prior-1.e-9);
            if (!Tilt || Check.Amount<=.75) assert(std::abs(Current-Prior)<1.e-9);
            ++Cases;
        }
        // Проверяем обе прорези и оба направления схода в зоне перехода.
        T.Air[I]=0.;
        for (int Source=0;Source<4;++Source)
        for (double Amount:{.125,.25,1.})
        {
            T.Carcass[I].Tear=Source==0 ? Amount:0.;
            T.Carcass[I].SecondTear=Source==1 ? Amount:0.;
            T.Bead[I].Shift=Source==2 ? Amount : Source==3 ? -Amount:0.;
            const PosadkaTyres::Seat Pose(T,Id,I,true,.2,true);
            ProfileCheck Check{PosadkaLineup::WheelScale(Id),PosadkaLineup::WheelWidthScale(Id),.2,0.,0.,true,true,Amount};
            const double Rest=Fit.TyreSeat(C,I,Check);
            Check.Amount=PosadkaTyres::MaterialDrop(T,I);
            assert(std::abs(Rest-Fit.TyreSeat(C,I,Pose)-Fit.TyreSeat(C,I,Check))<1.e-6);
        }
    }
    std::cerr<<"2114 R13 cases="<<Cases<<" max_change_mm="<<10.*Change<<" max_error_mm="<<10.*Error
             <<" max_clamped_mm="<<10.*Clamped<<" min_lip_gap_mm="<<10.*Gap<<'\n';
    assert(Cases==8484 && Change>.09 && Change<.1 && Error<1.e-6 && Gap>2.9 && Clamped<.013);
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
        if (Id==PosadkaLineup::Torp) Samara(C,Map);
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
