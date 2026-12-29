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
bool Reachable(Point P,StrikeAxes Face,double W,double H,double Angle,StrikeSupport Floor={})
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
    const double Y=P.Y+U*A.Y+V*B.Y,Dy=Du*A.Y+Dv*B.Y;
    return Slab(U,Du,-W,W) && Slab(V,Dv,-H,H) &&
        Slab(Y,Dy,-.025,Width+.105) && (!Floor.Known() ||
        Slab(Floor.Height+Y*Floor.Up.Y,Floor.Up.Dot({Ray.X,Dy,Ray.Z}),0.,10.));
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
    // У спущенной шины нижнее касание под нагрузкой ограничено
    // дорогой. На верхнем плече и в воздухе профиль остаётся круглым.
    constexpr StrikeSupport Level{{0.,0.,1.},.224428};
    for (int I=-1;I<=100;++I)
    {
        const double Lip=.0001*I;
        const Point Edge{0.,Width,Lip-Level.Height-.09};
        const auto Test=Intersect(Edge,Flat,.18,.09,1.,Width,Rim,Radius,Level);
        const double Expected=std::min(std::pow(std::clamp(Lip/.010,0.,1.),1.5),(Radius-Level.Height+Lip)/.075);
        Check(std::abs(Test.Overlap-Expected)<1.e-10,"lower ramp");
    }
    // Край в пределах кольца выступает на 1 мм, дальний конец на 10,2 мм.
    const double Z0=.001-Level.Height,X0=std::sqrt(Radius*Radius-Z0*Z0);
    const auto Skew=Intersect({X0,Width,Z0-.09},{{1.,0.,.023},{0.,0.,1.}},.4,.09,1.,Width,Rim,Radius,Level);
    Check(std::abs(Skew.Overlap-std::pow(.1,1.5))<1.e-10,"fictitious load from outside tyre");
    std::mt19937 Generator(35017);
    const auto Random=[&](){return 2.*double(Generator())/Generator.max()-1.;};
    int Contacts=0,Grounded=0,Removed=0;
    std::mt19937 Slopes(217);
    const auto Grade=[&](){ return double(Slopes())/Slopes.max()-.5; };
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
        const double X=Grade(),Y=Grade();
        const StrikeSupport Floor{{X,Y,std::sqrt(1.-X*X-Y*Y)},.21+.09*Grade()};
        const auto Trim=Intersect(P,Face,W,H,1.,Width,Rim,Radius,Floor);
        double Near=10.,Far=0.,Reach=10.,End=0.,Exposure=0.;
        for (int I=-7;I<=7;++I) for (int J=-7;J<=7;++J)
        {
            const auto Q=P+A*(W*I/7.)+B*(H*J/7.);
            if (Q.Y<-.025 || Q.Y>Width+.105) continue;
            const double R=std::hypot(Q.X,Q.Z);
            Near=std::min(Near,R);
            Far=std::max(Far,R);
            if (Floor.Clearance(Q)<0.) continue;
            Reach=std::min(Reach,R);
            End=std::max(End,R);
            if (R>=Rim && R<=Radius) Exposure=std::max(Exposure,Floor.Clearance(Q));
        }
        Check(Hit.Overlap+1.e-9>=std::min({1.,(Radius-Near)/.075,(Far-Rim)/.010}),"missed face");
        Check(Trim.Overlap<=Hit.Overlap+1.e-9,"support increased load");
        Check(Trim.Overlap+1.e-9>=std::min({1.,(Radius-Reach)/.075,(End-Rim)/.010,std::pow(Exposure/.010,1.5)}),
              "missed exposed face");
        if (Trim.Overlap>0.)
        {
            ++Grounded;
            Check(Reachable(P,Face,W,H,Trim.Angle,Floor),"tear below support");
        }
        if (!Hit.Overlap) continue;
        Removed+=!Trim.Overlap;
        ++Contacts;
        Check(Reachable(P,Face,W,H,Hit.Angle),"tear outside contact");
        const auto Larger=Intersect(P,Face,W+.05,H+.03,1.,Width,Rim,Radius);
        Check(Larger.Overlap+1.e-9>=Hit.Overlap,"less load for larger face");
        const auto Mirror=[](Point V){return Point{V.X,-V.Y,V.Z};};
        const auto Other=Intersect(Mirror(P),{Mirror(A),Mirror(B)},W,H,-1.,Width,Rim,Radius);
        const auto Flipped=Intersect(Mirror(P),{Mirror(A),Mirror(B)},W,H,-1.,Width,Rim,Radius,
                                     {Mirror(Floor.Up),Floor.Height});
        Check(Flipped.Overlap==Trim.Overlap && Flipped.Angle==Trim.Angle,"support asymmetry");
        Check(Other.Overlap==Hit.Overlap && Other.Angle==Hit.Angle,"left/right asymmetry");
    }
    Check(Grounded && Removed && Grounded+Removed==Contacts,"no support coverage");
    std::cerr<<Grounded<<" above support, "<<Removed<<" below support, 103 exposure checks\n";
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

// Одно и то же колесо после прокола. Нулевая высота — ровно
// касание опоры. В каждой точке начинаем с неразорванного корда.
void Exposed()
{
    Station Wheel(Torp,0,0.);
    auto& Car=Wheel.R;
    auto& T=Car.D.Tyres;
    T.Pierce(0);
    for (int I=0;I<480;++I) T.Leak(StepTime,0.);
    Check(!T.Air[0] && !T.Carcass[0].Tear,"initial puncture");
    const double W=.01*Car.Arch.Wheel[0].Width;
    const StrikeSupport Level{{0.,0.,1.},(.2848-.2808*T.Collapse(0))*T.RimScale};
    std::cout<<std::setprecision(10)<<"mm,unclipped,clipped,old_cut,new_cut,fatigue,unseated\n";
    double Previous=0.;
    for (double Mm:{-15.572,-1.,0.,.001,.01,.1,.5,1.,2.,3.,4.,5.,6.,7.,8.,9.,10.,12.,20.})
    {
        const Point P{0.,-W,.001*Mm-Level.Height-.09};
        const auto Load=[&](StrikeSupport Floor){
            return Intersect(P,Flat,.18,.09,-1.,W,.01*T.Flange(0)*T.RimScale,Car.D.Spec.WheelRadius,Floor).Overlap;
        };
        const auto Strike=[&](StrikeSupport Floor){
            auto D=Car.D;
            Wheelhouse::StrikeAt(D,0,{},P,{0.,1.,0.},W,16.,.18,0.,0.,.09,{},Floor);
            return D.Tyres;
        };
        const auto Old=Strike({}),New=Strike(Level);
        const auto& Cord=New.Carcass[0];
        const double L=Load(Level);
        Check(L>=Previous && L<=Load({})+1.e-9,"lower edge load");
        Previous=L;
        if (Mm<=0.) Check(!L && !Cord.Fatigue && !Cord.Tear && !New.Bead[0].FlexJ,"ground cut");
        if (Mm==.001) Check(std::abs(L-1.e-6)<1.e-12,"first micron");
        if (Mm<=1.) Check(!Cord.Tear && !New.Bead[0].Shift,"grazing strike");
        if (Mm>=10.) Check(Cord.Tear>0.,"exposed sidewall missed");
        std::cout<<Mm<<','<<Load({})<<','<<L<<','<<Old.Carcass[0].Tear<<','<<Cord.Tear<<','
                 <<Cord.Fatigue<<','<<New.Bead[0].Shift<<'\n';
    }
}

void Timing(bool WithFloor)
{
    using Clock=std::chrono::steady_clock;
    const Station Wheel(Torp,0,0.);
    const auto& Car=Wheel.R;
    const double W=.01*Car.Arch.Wheel[0].Width;
    std::cout<<(WithFloor ? "floor_m":"half_m")<<",median_ns_four_wheels,checksum\n";
    for (double H:{0.,.09})
    {
        const StrikeSupport Level=WithFloor && H>0. ? StrikeSupport{{0.,0.,1.},.224428} : StrikeSupport{};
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
                    Wheelhouse::StrikeAt(D,J,Car.H[J],P,{0.,1.,0.},W,12.,.18,.05*K,0.,WithFloor ? .09:H,{},Level);
                Sum+=D.Tyres.Mask+D.Tyres.Carcass[0].Angle;
            }
            Ns=std::chrono::duration<double,std::nano>(Clock::now()-Start).count()/N;
        }
        std::sort(Times.begin(),Times.end());
        std::cout<<(WithFloor ? Level.Height:H)<<','<<Times[5]<<','<<Sum<<'\n';
    }
}
}
int main(int Argc,char** Argv)
{
    if (Argc==2 && std::string_view(Argv[1])=="--timing") Timing(false);
    else if (Argc==2 && std::string_view(Argv[1])=="--cost") Timing(true);
    else if (Argc==2 && std::string_view(Argv[1])=="--exposure") Exposed();
    else { Geometry(); Matrix(); }
}
