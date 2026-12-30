// c++ -std=c++20 -O2 Tests/HoodFoldExport.cpp -o Fold
// ./Fold baked/torp_1.p35 OUT/torp_1.p35 [--baseline] > fold.csv
// ./Fold baked/torp_1.p35 --sweep issues.csv > sweep.csv
// ./Fold baked/torp_1.p35 --dense issues.csv > dense.csv
// ./Fold baked/torp_1.p35 --mirror issues.csv > mirror.csv
// Stress-test the continuous hood displacement on the stock P35M in its rest
// pose. The two synthetic contacts are prescribed, not sampled by MoveSwept.
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaPanels;
using namespace PosadkaBake;

struct Fence final : Scene
{
    bool Trace(Vec,Vec,Plane&) const override { return false; }
    bool TraceHood(Vec A,Vec B,unsigned Key,Plane& P) const override
    {
        if (Key!=17 || !(A.X*B.X<0.)) return false;
        P={{0,A.Y,A.Z},{A.X>0. ? 1.:-1.,0,0}};
        return true;
    }
};

void Strike(HoodSlide& Sheet,Vec Rest)
{
    const Vec At=Rest+Sheet.Shift(Rest);
    const double Side=Rest.X<0. ? 1.:-1.;
    Pose R;
    R.Origin={-.23*Side-At.X,0,0};
    Sheet.Start({{{0,Rest.Y,Rest.Z},{Side,0,0}},17},40.);
    Sheet.Follow(Fence{},1./120.,R,[&](auto Visit){ Visit(Rest,At);return true; });
}

Vec Local(const float* V) { return {-V[1],V[2],V[0]}; }
void Store(float* V,Vec P)
{
    V[0]=float(P.Z);
    V[1]=float(-P.X);
    V[2]=float(P.Y);
}

Vec Normal(const HoodSlide& Sheet,Vec P,Vec N)
{
    // Cofactor of the local deformation gradient. Preserve the original
    // smooth normal and the sharp splits of the pressed return flange.
    const auto Tangent=[&](Vec Axis)
    {
        constexpr double H=.0001;
        return Axis+(Sheet.Shift(P+Axis*H)-Sheet.Shift(P-Axis*H))*(.5/H);
    };
    const auto A=Tangent({1,0,0}),B=Tangent({0,1,0}),C=Tangent({0,0,1});
    const Vec M=Cross(B,C)*N.X+Cross(C,A)*N.Y+Cross(A,B)*N.Z;
    return M.Squared()>1.e-18 ? M*(1./std::sqrt(M.Squared())):N;
}

struct Face
{
    double Area,Height,Longest,Angle,Fraction;
};

struct Stats
{
    int Moved=0,Valid=0,Flipped=0,Small=0;
    double Ratio=1.,Peak=0.;
    void Measure(const HoodSlide& Sheet,const FSection& In,std::uint8_t* Out,
                 std::vector<Face>* Details=nullptr)
    {
        std::vector<Vec> Rest(In.NumVertices),After(In.NumVertices);
        for (unsigned I=0;I<In.NumVertices;++I)
        {
            FVertex V=In.Vertex(I);
            Rest[I]=Local(V.Position)*.01;
            const Vec P=Rest[I],D=Sheet.Shift(P);
            Store(V.Position,(P+D)*100.);
            if (Out)
            {
                Store(V.Normal,Normal(Sheet,P,Local(V.Normal)));
                std::memcpy(Out+sizeof(V)*I,&V,sizeof(V));
            }
            After[I]=Local(V.Position)*.01; // quantify the exported float positions
            const double MM=1000.*std::sqrt((After[I]-P).Squared());
            Moved+=MM>.1;
            Peak=std::max(Peak,MM);
        }
        for (unsigned I=0;I<In.NumIndices;I+=3)
        {
            const auto A=In.IndexAt(I),B=In.IndexAt(I+1),C=In.IndexAt(I+2);
            const Vec V=Cross(Rest[B]-Rest[A],Rest[C]-Rest[A]);
            if (V.Squared()<=1.e-18) continue;
            const Vec W=Cross(After[B]-After[A],After[C]-After[A]);
            const double Fraction=std::sqrt(W.Squared()/V.Squared());
            ++Valid;
            Flipped+=V.Dot(W)<0.;
            Small+=Fraction<.01;
            Ratio=std::min(Ratio,Fraction);
            if (Details)
            {
                const double Base=std::sqrt(std::max({(Rest[B]-Rest[A]).Squared(),
                    (Rest[C]-Rest[B]).Squared(),(Rest[A]-Rest[C]).Squared()}));
                const double Size=std::sqrt(V.Squared());
                const double Angle=Fraction>0. ?
                    std::acos(std::clamp(V.Dot(W)/(V.Squared()*Fraction),-1.,1.))*57.295779513:180.;
                (*Details)[I/3]={Size*5.e5,Size*1000./Base,Base*1000.,Angle,Fraction};
            }
        }
    }
};

// Repeat the pair at multiple offsets. Also apply each contact in isolation
// to distinguish local topology problems from overlapping displacements.
void Sweep(const std::vector<FSection>& Sections,std::ostream& Issues,bool Dense,bool Mirror)
{
    std::cout<<"x_m,z_m,faces,first_over90,second_over90,pair_over90,pair_below1pct,min_area_ratio\n"
             <<std::setprecision(10);
    Issues<<"x_m,z_m,section,material,triangle,rest_area_mm2,min_height_mm,longest_mm,"
          <<"first_deg,second_deg,pair_deg,pair_area_ratio\n"<<std::setprecision(10);
    std::vector<double> Xs,Zs;
    if (Dense)
    {
        for (int I=-65;I<=-25;++I) Xs.push_back((Mirror ? -.01:.01)*I);
        for (int I=120;I<=193;++I) Zs.push_back(.01*I);
    }
    else
    {
        Xs={-.58,-.55,-.52,-.50,-.45,-.40,-.35,-.30};
        Zs={1.34,1.42,1.50,1.58,1.66,1.74,1.82};
    }
    for (double X:Xs) for (double Z:Zs)
    {
        const Vec A{X,.85,Z-.081},B{X,.85,Z+.081};
        HoodSlide First,Second;
        Strike(First,A);
        Strike(Second,B);
        auto Pair=First;
        Strike(Pair,B);
        if (Pair.Version()!=2) throw std::runtime_error("missing contact in sweep");
        Stats One,Two,Both;
        for (size_t J=0;J<Sections.size();++J)
        {
            const auto& S=Sections[J];
            std::vector<Face> F(S.NumIndices/3),G(F.size()),H(F.size());
            One.Measure(First,S,nullptr,&F);
            Two.Measure(Second,S,nullptr,&G);
            Both.Measure(Pair,S,nullptr,&H);
            for (size_t K=0;K<H.size();++K)
            {
                const auto& T=H[K];
                if (!T.Area || (F[K].Angle<=90. && G[K].Angle<=90. && T.Angle<=90. && T.Fraction>=.01)) continue;
                Issues<<X<<','<<Z<<','<<J<<','<<S.Material<<','<<K<<','<<T.Area<<','<<T.Height<<','
                      <<T.Longest<<','<<F[K].Angle<<','<<G[K].Angle<<','<<T.Angle<<','<<T.Fraction<<'\n';
            }
        }
        std::cout<<X<<','<<Z<<','<<Both.Valid<<','<<One.Flipped<<','<<Two.Flipped<<','
                 <<Both.Flipped<<','<<Both.Small<<','<<Both.Ratio<<'\n';
    }
}
}

int main(int argc,char** argv)
try
{
    const bool Mirror=argc==4 && std::string_view(argv[2])=="--mirror";
    const bool Dense=Mirror || (argc==4 && std::string_view(argv[2])=="--dense");
    const bool Scan=Dense || (argc==4 && std::string_view(argv[2])=="--sweep");
    const bool Baseline=argc==4 && std::string_view(argv[3])=="--baseline";
    if (argc!=3 && !Baseline && !Scan) return 2;
    const auto* Dest=argv[Scan ? 3:2];
    namespace fs=std::filesystem;
    if (fs::exists(Dest) && fs::equivalent(argv[1],Dest))
        throw std::runtime_error("need a separate P35M output");
    std::ifstream In(argv[1],std::ios::binary);
    if (!In) throw std::runtime_error("missing stock torp_1.p35");
    const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    std::vector<FSection> Sections;
    if (const auto* Error=Parse(Data,Sections)) throw std::runtime_error(Error);
    if (Scan)
    {
        std::ofstream Issues(Dest);
        Issues.exceptions(std::ios::failbit|std::ios::badbit);
        Sweep(Sections,Issues,Dense,Mirror);
        Issues.close();
        return 0;
    }
    HoodSlide Sheet;
    const Vec First{-.65,.85,1.739};
    Strike(Sheet,First);
    if (std::abs(Sheet.Shift(First).X-.205)>1.e-9) throw std::runtime_error("first contact");
    Strike(Sheet,{-.65,.85,1.901});
    if (Sheet.Version()!=2) throw std::runtime_error("second contact");
    auto Changed=Data;
    Stats Result;
    for (const auto& S:Sections) Result.Measure(Sheet,S,Changed.data()+(S.Vertices-Data.data()));
    if (const auto* Error=Parse(Changed,Sections)) throw std::runtime_error(Error);
    std::ofstream Out(argv[2],std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    Out.write(reinterpret_cast<const char*>(Changed.data()),Changed.size());
    Out.close();
    std::cout<<"faces,moved_vertices,peak_mm,rotated_over_90deg,below_1pct,min_area_ratio\n"
             <<std::setprecision(10)<<Result.Valid<<','<<Result.Moved<<','<<Result.Peak<<','
             <<Result.Flipped<<','<<Result.Small<<','<<Result.Ratio<<'\n';
    if (!Result.Valid || !Result.Moved || (!Baseline && (Result.Small || Result.Flipped))) return 1;
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
