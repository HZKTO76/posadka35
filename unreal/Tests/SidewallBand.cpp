// From unreal/ — g++ -std=c++20 -O2 Tests/SidewallBand.cpp -o Saved/band
// Saved/band > Saved/edges.csv     or     Saved/band --timing
#include "LocalStrikeRig.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <limits>
#include <random>
#include <string_view>

namespace
{
using namespace LocalStrikeRig;
using SidewallBand::Intersect;
constexpr double Rim=.191,Radius=.2808,Width=.08925;
constexpr StrikeAxes Flat{{1.,0.,0.},{0.,0.,1.}};

// Independent verification. Restrict a ray along the reported tear to
// the three pairs of planes and the rubber radii. No polygon clipping.
bool Reachable(Point P,StrikeAxes Face,double W,double H,double Angle)
{
    const auto A=Face.Across,B=Face.Rise;
    const Point Ray{std::cos(Angle),0.,std::sin(Angle)};
    const auto Cross=[](Point V,Point U){return V.X*U.Z-V.Z*U.X;};
    const double D=Cross(A,B);
    const double U=-Cross(P,B)/D,V=-Cross(A,P)/D,Du=Cross(Ray,B)/D,Dv=Cross(A,Ray)/D;
    double Low=Rim,High=Radius;
    const auto Slab=[&](double Base,double Rate,double Min,double Max)
    {
        if (std::abs(Rate)<1.e-12) return Base>=Min-1.e-10 && Base<=Max+1.e-10;
        double L=(Min-Base)/Rate,R=(Max-Base)/Rate;
        if (R<L) std::swap(L,R);
        Low=std::max(Low,L);
        High=std::min(High,R);
        return Low<=High+1.e-10;
    };
    return Slab(U,Du,-W,W) && Slab(V,Dv,-H,H) &&
        Slab(P.Y+U*A.Y+V*B.Y,Du*A.Y+Dv*B.Y,-.025,Width+.105);
}

void Geometry()
{
    constexpr double Nan=std::numeric_limits<double>::quiet_NaN();
    for (double Bad:{Nan,-.1,0.,std::numeric_limits<double>::infinity()})
        Check(!Intersect({0.,Width,Radius},Flat,.18,Bad,1.,Width,Rim,Radius).Overlap,"invalid extent");
    Check(!Intersect({0.,Width,Radius},{},.18,.09,1.,Width,Rim,Radius).Overlap,"singular axes");
    // The strip can span both radii even when all its corners miss the tyre.
    Check(Intersect({0.,Width,0.},Flat,.35,.30,1.,Width,Rim,Radius).Overlap==1.,"enclosing face");
    Check(!Intersect({0.,Width,0.},Flat,.05,.04,1.,Width,Rim,Radius).Overlap,"steel only");
    Check(!Intersect({.3,Width,.3},Flat,.09,.09,1.,Width,Rim,Radius).Overlap,"outside corner");
    for (int I=0;I<=200;++I)
    {
        const double Into=.001*I;
        const auto Crown=Intersect({0.,Width,Radius+.09-Into},Flat,.18,.09,1.,Width,Rim,Radius);
        Check(std::abs(Crown.Overlap-std::min(1.,Into/.075))<1.e-10,"outer ramp");
        const auto Lip=Intersect({0.,Width,0.},Flat,(Rim+Into)*.6,(Rim+Into)*.8,1.,Width,Rim,Radius);
        Check(std::abs(Lip.Overlap-std::min(1.,Into/.010))<1.e-10,"rim ramp");
    }
    std::mt19937 Generator(35017);
    const auto Random=[&](){return 2.*double(Generator())/Generator.max()-1.;};
    int Contacts=0;
    for (int K=0;K<25000;++K)
    {
        const Point P{.65*Random(),.1+.29*Random(),.54*Random()};
        const double T=3.*Random(),W=.01+.33*(1.+Random()),H=.006+.16*(1.+Random());
        const Point A{std::cos(T),.65*Random(),std::sin(T)};
        const double Bank=.45*Random();
        const double Shear=.3*Random();
        const Point B=Point{-A.Z,Bank,A.X}+A*Shear;
        const StrikeAxes Face{A,B};
        const auto Hit=Intersect(P,Face,W,H,1.,Width,Rim,Radius);
        Check(Hit.Overlap>=0. && Hit.Overlap<=1.,"invalid load");
        // A dense inner sample is a lower bound, including for a skewed face
        // partially outside the permitted axial range.
        double Near=10.,Far=0.;
        for (int I=-7;I<=7;++I) for (int J=-7;J<=7;++J)
        {
            const auto Q=P+A*(W*I/7.)+B*(H*J/7.);
            if (Q.Y<-.025 || Q.Y>Width+.105) continue;
            const double R=std::hypot(Q.X,Q.Z);
            Near=std::min(Near,R);
            Far=std::max(Far,R);
        }
        Check(Hit.Overlap+1.e-9>=std::min({1.,(Radius-Near)/.075,(Far-Rim)/.010}),"missed face");
        if (!Hit.Overlap) continue;
        ++Contacts;
        Check(Reachable(P,Face,W,H,Hit.Angle),"tear outside contact");
        const auto Larger=Intersect(P,Face,W+.05,H+.03,1.,Width,Rim,Radius);
        Check(Larger.Overlap+1.e-9>=Hit.Overlap,"less load for larger face");
        const auto Mirror=[](Point V){return Point{V.X,-V.Y,V.Z};};
        const auto Other=Intersect(Mirror(P),{Mirror(A),Mirror(B)},W,H,-1.,Width,Rim,Radius);
        Check(Other.Overlap==Hit.Overlap && Other.Angle==Hit.Angle,"left/right asymmetry");
    }
    std::cerr<<"25000 skew faces, "<<Contacts<<" positive contacts, 402 ramp checks\n";
}

void Matrix()
{
    std::cout<<std::setprecision(10)<<"id,wheel,wet,speed_mps,gap_mm,overlap_mm,load,centre_tear,band_tear,mask,angle_rad\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int I=0;I<4;++I) for (int Wet:{0,1})
    {
        Station Wheel(Id,I,0.);
        auto& R=Wheel.R;
        R.D.SetRoadWetness(Wet,true);
        const double W=.01*R.Arch.Wheel[I].Width;
        for (double Speed:{3.,7.,12.,16.})
        {
            double Previous=1.;
            for (int Mm:{-40,20,60,85,89,90,100})
            {
                const auto At=Point{0.,Wheel.Sign*W,R.D.Spec.WheelRadius+.001*Mm};
                const auto Strike=[&](double H)
                {
                    auto D=R.D;
                    Wheelhouse::StrikeAt(D,I,R.H[I],R.H[I]+At,{0.,-Wheel.Sign,0.},W,Speed,.18,0.,0.,H);
                    return D.Tyres;
                };
                const auto Old=Strike(0.),New=Strike(.09);
                const auto& Cut=New.Carcass[I];
                const double Load=Intersect(At,Flat,.18,.09,Wheel.Sign,W,.01*New.Flange(I)*New.RimScale,
                                            R.D.Spec.WheelRadius).Overlap;
                Check(Cut.Tear<=Previous && !Cut.SecondTear && New.Air[I]==1.,"tear or pressure");
                Previous=Cut.Tear;
                if (Mm>0) Check(!Old.Mask,"control did not miss");
                if (Mm>=90) Check(!New.Mask && !Cut.Fatigue && !New.Bead[I].FlexJ,"miss caused wear");
                if (Mm==20 && Speed==12.) Check(New.Mask==(1u<<I) && Cut.Tear>0.,"missed beam");
                if (Speed==3. && Id==Torp) Check(!New.Mask,"slow contact");
                if (Cut.Tear) Check(std::abs(Cut.Angle-.5*Pi)<1.e-9,"wrong material angle");
                std::cout<<Id<<','<<I<<','<<Wet<<','<<Speed<<','<<Mm<<','<<std::max(0,90-Mm)<<','
                         <<Load<<','<<Old.Carcass[I].Tear<<','<<Cut.Tear<<','<<New.Mask<<','<<Cut.Angle<<'\n';
            }
        }
    }
}

void Timing()
{
    using Clock=std::chrono::steady_clock;
    const Station Wheel(Torp,0,0.);
    const auto& Car=Wheel.R;
    const double W=.01*Car.Arch.Wheel[0].Width;
    std::cout<<"half_m,median_ns_four_wheels,checksum\n";
    for (double H:{0.,.09})
    {
        std::array<double,11> Times{};
        double Sum=0.;
        for (auto& Ns:Times)
        {
            const auto Start=Clock::now();
            constexpr int N=20000;
            for (int K=0;K<N;++K)
            {
                auto D=Car.D;
                const Point P=Car.H[0]+Point{.001*(K%81-40),-W,.86*D.Spec.WheelRadius};
                for (int J=0;J<4;++J)
                    Wheelhouse::StrikeAt(D,J,Car.H[J],P,{0.,1.,0.},W,12.,.18,.05*K,0.,H);
                Sum+=D.Tyres.Mask+D.Tyres.Carcass[0].Angle;
            }
            Ns=std::chrono::duration<double,std::nano>(Clock::now()-Start).count()/N;
        }
        std::sort(Times.begin(),Times.end());
        std::cout<<H<<','<<Times[5]<<','<<Sum<<'\n';
    }
}
}
int main(int Argc,char** Argv)
{
    if (Argc==2 && std::string_view(Argv[1])=="--timing") Timing();
    else { Geometry(); Matrix(); }
}
