// Повторные загибы, передача 12 чисел в материал, касательные контакты.
// Из unreal/ — c++ -std=c++20 -O2 Tests/FoldProfile.cpp -o Saved/FoldProfile
#include "BeadRig.h"
#include <cstdio>

namespace
{
using namespace BeadTest;
using PosadkaTyres::RimDamage;
constexpr double Pi=std::numbers::pi;

void Profile(int Id,int Wheel)
{
    Rig R(Id,1,0,Impact::Stock);
    auto& T=R.D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    auto& Rim=T.Rims[Wheel];
    auto& Design=T.RimDesign[Wheel/2];
    const double Flange=T.Flange(Wheel);
    const auto Empty=PosadkaTyres::Damage::RimData{};
    Check(Flange>0. && T.RimProfile(Wheel)==Empty,"factory seat");
    const auto Fold=[&](double Work,double Site)
    {
        const auto Before=Rim;
        const auto Used=Rim.Fold(Work,Site,Flange,Design,T.RimScale);
        Check(Used>=0. && Used<=Work+1.e-9,"unfunded fold");
        for (int J=0;J<720;++J)
        {
            const double A=(J-360)*Pi/360.;
            const double D=Rim.At(A);
            Check(D>=Before.At(A) && D<=.018*T.RimScale+1.e-12,"profile reversed or summed");
            Check(std::abs(D-Rim.At(A+2.*Pi))<1.e-12,"angular seam");
        }
        return Used;
    };
    Fold(33.,Pi-.03);
    const auto First=Rim.Depth;
    Fold(7.,-Pi+.02);
    Check(Rim.Count()==1 && Rim.Depth>First && Rim.Angle==Pi-.03,"split at seam");
    for (int K=1;K<4;++K)
    {
        const auto Old=T.RimProfile(Wheel);
        Fold(45.+10.*K,Pi-.03+1.23*K);
        const auto Next=T.RimProfile(Wheel);
        Check(Rim.Count()==K+1 && std::equal(Old.begin(),Old.begin()+3*K,Next.begin()),"old fold lost");
        const auto& D=Rim.Sector(K);
        Check(Next[3*K]==float(T.DentCM(Wheel,K)) && Next[3*K+1]==float(D.Angle) &&
              Next[3*K+2]==float(D.Arc) && Next[3*K]<=1.8f,"wrong material data");
    }
    const auto Full=T.RimProfile(Wheel);
    Check(!Fold(200.,Pi-1.2) && T.RimProfile(Wheel)==Full,"fifth contact overwrote old metal");
    Check(Fold(500.,Rim.Sector(2).Angle)>0. && !Fold(500.,Rim.Sector(2).Angle),"saturation");
    const auto Last=T.RimProfile(Wheel);
    ++Design;
    Check(T.RimProfile(Wheel)==Empty,"transferred to another style");
    --Design;
    Check(T.RimProfile(Wheel)==Last,"failed to restore after preview");
    ++Design;
    Check(Rim.Fold(100.,-.8,Flange,Design,T.RimScale)>0. && Rim.Count()==1,"new rim reused folds");
    const auto Single=T.RimProfile(Wheel);
    Check(std::all_of(Single.begin()+3,Single.end(),[](float V){return !V;}),"stale material slots");
    T.Restore();
    Check(!Rim.Count() && T.RimProfile(Wheel)==Empty && T.Flange(Wheel)==Flange,"repair");
}

void Crest(int Sign)
{
    // Вершина контакта между двумя вмятинами. На 10 мкм выше кромки.
    constexpr double Flange=19.1,Radius=Flange*.01,Hub=.220428,Spin=Pi*.5;
    RimDamage Rim;
    Rim.Fold(220.,Sign*-.25,Flange,0,1.);
    Rim.Fold(220.,Sign*.64,Flange,0,1.);
    const auto Height=[&](double Angle){return (Radius-Rim.At(Angle*Sign))*std::cos(Angle);};
    double Top=0.,Phase=0.;
    for (int I=0;I<=50000;++I)
    {
        const double A=I*1.e-5;
        if (Height(A)>Top) { Top=Height(A); Phase=A; }
    }
    for (double Gap:{.00001,-.00001})
    {
        const double Level=Top+Gap;
        const auto H=Rim.Edge(Hub-Level,Sign*75./3.6,Spin,Hub,Flange,0,1.,1.,0.,{},300.,800.);
        if (Gap>0.) Check(!H.Impulse,"phantom grazing contact");
        else
        {
            Check(H.Impulse>0. && !H.Work && H.Site*Sign>Phase,"missed near tangent");
            Check(std::abs(Height(Sign*H.Site)-Level)<1.e-8,"poor contact accuracy");
        }
        std::printf("%d,%.6f,%.9f,%.9f,%.9f\n",Sign,Gap*1.e6,(Hub-Level)*1.e3,H.Site,H.Impulse);
    }
}
}

int main()
{
    for (int I=0;I<PosadkaLineup::Count;++I)
        for (int K=0;K<4;++K) Profile(I,K);
    std::puts("direction,clearance_um,rise_mm,angle_rad,impulse_ns");
    Crest(1);
    Crest(-1);
}
