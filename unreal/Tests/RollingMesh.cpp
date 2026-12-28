// Из unreal/ — c++ -std=c++20 -O3 Tests/RollingMesh.cpp -o Saved/RollingMesh
// Saved/RollingMesh Saved/BrakeReview/wheels > Saved/RollingMesh.csv
// Вершины P35M после воспроизведения WPO на CPU. Зазор измеряется вдоль нормали в мм.
// Угловая сетка проверяет проекции металла, без проверки хода подвески.
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <set>
#include <stdexcept>

namespace
{

using Base=PosadkaTyres::RimPlane;
using Shape=Base::Profile;
namespace fs=std::filesystem;
using namespace PosadkaTyres;
constexpr double Pi=std::numbers::pi;
struct V {double x,y,z;int a;};
struct Mesh
{
    std::string Name;
    bool Wagon,Whole,Factory;
    int Side,N,Id;
    Shape S;
    double F;
    std::vector<V> Input;
    explicit Mesh(const fs::path& Path)
    {
        Name=Path.stem().string();
        Wagon=Name.starts_with("saray_wheel_");
        Whole=!Wagon && Name.find("_wheel_")!=Name.npos;
        Factory=Name.starts_with("stock_") && Name.find("_rim")!=Name.npos;
        S=Whole ? Shape::Whole : Shape::Custom;
        if (Name.starts_with("stock_niva_")) S=Shape::Niva;
        else if (Name.starts_with("stock_steel_") || Name.starts_with("stock_alloy_")) S=Shape::Factory;
        else if (Factory) S=Shape::Pressed;
        Side=Name.ends_with('r') ? 1 : -1;
        // Для одного файла берём один характерный масштаб ступицы.
        Id=S==Shape::Niva ? 17 : Name.starts_with("stock_samara_") ? 3 : Name.starts_with("stock_vaz2112_") ? 16 :
          Name.starts_with("stock_m150_") ? 20 : Name.starts_with("stock_tico_") ? 22 :
          Name.starts_with("stock_lanos_") ? 23 : Factory || Whole ? 1 : 0;
        N=S==Shape::Custom ? 64 : S==Shape::Niva ? 120 : S==Shape::Pressed ? (Id>=20 ? 112 : 120) : 48;
        std::ifstream In(Path,std::ios::binary);
        const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
        std::vector<PosadkaBake::FSection> Parts;
        if (auto Err=PosadkaBake::Parse(Data,Parts)) throw std::runtime_error(Err);
        if (Parts.size()!=(Wagon ? 4u : Whole ? 2u : 3u)) throw std::runtime_error(Name+": sections");
        F=0.;
        for (unsigned J=0;J<Parts.size();++J)
        {
            if ((Wagon && !J) || (Whole && J==1)) continue;
            const auto& P=Parts[J];
            std::vector<bool> Seen(P.NumVertices);
            for (unsigned K=0;K<P.NumIndices;++K)
            {
                const auto I=P.IndexAt(K);
                if (Seen[I]) continue;
                Seen[I]=true;
                const auto W=P.Vertex(I);
                const auto* X=W.Position;
                F=std::max(F,std::hypot(double(X[0]),double(X[2])));
                Input.push_back({X[0],X[1]*Side,X[2],P.Material==1 ? W.Color[3] : 255});
            }
        }
        F=std::round(F*100.)*.01;
    }
};
// Геометрический эквивалент RIM_CONTACT и WHEEL_CONTACT по CPD 8…19.
// Знак Y уже приведён к наружной стороне, полярный угол не отражаем.
double Blend(double T)
{
    T=std::clamp(T,0.,1.);
    return T*T*(3.-2.*T);
}
V WPO(V P,const Damage::RimData& Profiles,int Side,double F)
{
    double R=std::hypot(P.x,P.z),A=std::atan2(P.z,P.x),B=1.;
    if (P.a==255)
    {
        if (R<=F-4.5 || P.y<=5.4) return P;
        B=Blend((P.y-5.4)/1.8)*Blend((R-F+4.5)/4.);
    }
    else if (P.a==0 || P.a>30 || (P.a==30 && R<=8.)) return P;
    else if (P.a==2 || P.a==29)
    {
        double G=P.a==2 ? .52 : Pi/8.;
        A=Side>0 ? G-Pi : -G;B=.915;
    }
    else if (P.a>=3 && P.a<=26) {A=(P.a<=15 ? P.a-3 : P.a-27)*Pi/12.;B=.82;}
    else if (P.a!=30) {A=Side>0 ? 2. : Pi-2.;B=1.06;}
    double D=0.,Free=1.;
    for (unsigned K=0;K<Profiles.size() && Profiles[K]>0.f;K+=3)
    {
        const double Gap=std::abs(A-Profiles[K+1]),G=std::min(Gap,2.*Pi-Gap);
        const double Depth=std::clamp(double(Profiles[K]),0.,1.8);
        D=std::max(D,Depth*(1.-Blend(G/std::clamp(double(Profiles[K+2]),.42,.8))));
        double U=std::clamp(G/1.4,0.,1.),T=1.-U;
        Free*=1.-T*T*T*(1.+3.*U)*Depth/1.8;
    }
    double Radial=D*B;
    if (P.a==30)
    {
        const double Load=1.8*(1.-Free);
        Radial=Blend((R-8.)/8.3)*2.*Load/(1.+.48*Load);
    }
    else if (P.a==1 || P.a==27 || P.a==28)
    {
        Radial=std::min(Radial+std::min(D,.34)*(1.-Blend((D-.9)/.65)),P.a==27 ? 1.55 : 1.76);
        P.y-=P.a==27 ? .85*D : P.a==28 ? .68*D : .53*D+.50*Blend((D-1.55)/.2);
    }
    P.x-=Radial*std::cos(A);
    P.z-=Radial*std::sin(A);
    return P;
}
struct Stats
{
    int Poses=0,OldGaps=0,NewGaps=0,Failures=0;
    double Peak=0.,Max=0.,Min=0.;
    void Report(const char* Label) const
    {
        std::cerr<<Label<<": "<<Poses<<" poses, >1 mm "<<OldGaps<<" -> "<<NewGaps
                 <<", peak mm "<<Peak<<" -> "<<Max<<", min "<<Min<<", failures "<<Failures<<'\n';
    }
};

// Case 0 — ровная закраина, 1 и 2 — один удар 42 и 1000 Дж,
// 3 — четыре смятия, включая соседние по разные стороны стыка ±π.
Damage DamageAt(const Mesh& M,int Case,int I)
{
    Damage T;
    const auto Scale=PosadkaLineup::WheelScale(M.Id);
    T.RimScale=Scale;
    T.RimRadius[0]=M.Whole ? 0. : M.F;
    T.StockFlange[0]=M.Whole ? M.F : 0.;
    T.RimDesign[0]=M.Name.starts_with("mod_rims_") ? 1 : 0;
    T.Mask=1u<<I;
    T.Belt[I].Wear=1.;
    T.Air[I]=0.;
    auto& R=T.Rims[I];
    if (Case) R.Fold(Case==1 ? 42. : 1000.,0.,M.F,T.RimDesign[0],Scale);
    if (Case>=3)
    {
        R.Fold(234.,Pi-.11,M.F,T.RimDesign[0],Scale);
        R.Fold(119.,-Pi+.58,M.F,T.RimDesign[0],Scale);
        R.Fold(178.,1.06,M.F,T.RimDesign[0],Scale);
    }
    if (!T.Bare(I) || R.Count()!=(Case==3 ? 4 : int(Case!=0))) throw std::runtime_error(M.Name+": test damage");
    return T;
}
void Evaluate(const Mesh& M,int Case,Stats& Sum)
{
    constexpr int Angles=360;
    const int I=M.Side>0 ? 1 : 0;
    const auto T=DamageAt(M,Case,I);
    const auto& R=T.Rims[I];
    const auto Scale=T.RimScale,Width=PosadkaLineup::WheelWidthScale(M.Id);
    std::vector<V> Verts;
    const auto U=T.RimProfile(I);
    for (const auto P:M.Input) Verts.push_back(WPO(P,U,M.Side,M.F));
    // Axis — подписанная проекция наружной оси. Для API возвращаем знак локального +Y.
    for (double Axis:{-.25,-.2,-.12,-.08,-.04,-.025,-.01,0.,.04,.20})
    {
        const double C=Scale*std::sqrt(1.-Axis*Axis),L=Width*Axis;
        // Независимый от фазы нижний предел по внутреннему кольцу.
        const double In=(M.Factory ? M.F : M.F-.2)*C*std::cos(Pi/M.N)+(M.Factory ? 7.68 : M.Whole ? 7.7 : 9.)*L;
        std::vector<V> Rows;
        for (auto P:Verts)
            if (C*std::hypot(P.x,P.z)-L*P.y>=In-.0001) Rows.push_back(P);
        double Worst=-1.e10,WorstNew=-1.e10,MinNew=1.e10,PeakA=0.,PeakY=0.,NewA=0.,NewY=0.;
        int Failures=0,Gap=0,Remaining=0;
        const double Old=Base::Reach(T,M.Id,I,M.Side*Axis);
        if (std::abs(Old-Base::Span(M.S,M.F,C,L))>1.e-6) throw std::runtime_error(M.Name+": profile");
        // 360 ориентаций и половина шага между соседними образующими.
        for (int K=0;K<Angles+1;++K)
        {
            const double A=K==Angles ? Pi/M.N : 2.*Pi*K/Angles;
            const double X=C*std::cos(A),Z=C*std::sin(A);
            double Real=-1.e20,Y=0.;
            for (const auto& P:Rows)
            {
                const double Dot=P.x*X+P.z*Z-P.y*L;
                if (Dot>Real) {Real=Dot;Y=P.y;}
            }
            if (Real<In-.0001) throw std::runtime_error("rear ring");
            const double New=Base::Rolling(T,M.Id,I,M.Side*Axis,A);
            const double Diff=10.*(New-Real);
            const double Before=10.*(Old-Real);
            if (Before>Worst) {PeakA=A;PeakY=Y;Worst=Before;}
            if (Diff>WorstNew) {NewA=A;NewY=Y;WorstNew=Diff;}
            Gap+=Before>1.;
            Remaining+=Diff>1.;
            MinNew=std::min(MinNew,Diff);
            // Угловая сетка P35M дискретна. Огибающая не должна уходить в землю или
            // увеличивать исходный просвет. У контрольных колёс высота прежняя.
            Failures+=!std::isfinite(Diff) || Diff<-.001 || Diff>Before+.001 ||
                (!Case && New!=Old) || (!M.Wagon && Diff>2.);
        }
        Sum.Poses+=Angles+1;
        Sum.Failures+=Failures;
        Sum.OldGaps+=Gap;
        Sum.NewGaps+=Remaining;
        Sum.Min=std::min(Sum.Min,MinNew);
        Sum.Max=std::max(Sum.Max,WorstNew);
        Sum.Peak=std::max(Sum.Peak,Worst);
        std::cout<<M.Name<<','<<M.N<<','<<Case<<','<<R.Count()<<','<<Axis<<','<<Angles+1<<','<<Scale
                 <<','<<Width<<','<<Worst<<','<<PeakA<<','<<PeakY<<','<<Gap<<','<<MinNew<<','<<WorstNew
                 <<','<<NewA<<','<<NewY<<','<<Remaining<<','<<Failures<<'\n';
    }
}
}
int main(int argc,char** argv)
try
{
    if (argc!=2) return 2;
    std::cout<<std::setprecision(10)<<"name,n,case,dents,axis,poses,scale,width,oldmax_mm,phase_peak,y_peak,"
        "gap_gt1,newmin_mm,newmax_mm,new_phase,new_y,new_gt1,fail\n";
    Stats Active,Legacy;
    std::set<fs::path> Files;
    for (const auto& Entry:fs::directory_iterator(argv[1]))
    {
        auto Name=Entry.path().stem().string();
        if (Entry.path().extension()==".p35" && (Name.find("_wheel_")!=Name.npos || Name.starts_with("mod_rims_") ||
           (Name.starts_with("stock_") && Name.find("_rim")!=Name.npos))) Files.insert(Entry.path());
    }
    for (const auto& File:Files)
    {
        const Mesh M(File);
        // У статических saray_wheel_* отсутствует стенка на Y=5,4 см.
        // Игровой комплект с mod_rims_0 проверяется вместе с остальными.
        for (int Case=0;Case<4;++Case) Evaluate(M,Case,M.Wagon ? Legacy : Active);
    }
    Active.Report("266 barrel meshes");
    Legacy.Report("4 saray_wheel meshes (no barrel)");
    return Files.size()!=270 || Legacy.Poses!=4*4*10*361 || Active.Failures || Legacy.Failures ||
           Active.OldGaps<=Active.NewGaps || Active.Peak<=Active.Max;
}
catch (const std::exception& Error) { std::cerr<<Error.what()<<'\n'; return 1; }
