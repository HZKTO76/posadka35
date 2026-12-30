// c++ -std=c++20 -O2 Tests/HoodFoldExport.cpp -o Fold
// ./Fold baked/torp_1.p35 OUT/torp_1.p35 [--baseline] > fold.csv
// ./Fold baked/torp_1.p35 --sweep issues.csv > sweep.csv
// ./Fold baked/torp_1.p35 --dense issues.csv > dense.csv
// ./Fold baked/torp_1.p35 --mirror issues.csv > mirror.csv
// ./Fold baked --fleet issues.csv [--baseline] > fleet.csv
// ./Fold baked/15/partner_1.p35 OUT/partner_1.p35 --pair 0.55 1.42 [--baseline] > fold.csv
// Stress-test the continuous hood displacement on the stock P35M in its rest
// pose. The two synthetic contacts are prescribed, not sampled by MoveSwept.
#include "HoodFoldFixture.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
using namespace HoodFoldFixture;
namespace fs=std::filesystem;

std::vector<std::uint8_t> Read(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    if (!In) throw std::runtime_error("missing stock mesh "+Path.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

double Metres(const std::string& Text)
{
    size_t End=0;
    const double Value=std::stod(Text,&End);
    if (End!=Text.size() || !std::isfinite(Value)) throw std::runtime_error("invalid contact coordinate");
    return Value;
}

void Headers(std::ostream& Issues,bool Fleet)
{
    if (Fleet)
    {
        std::cout<<"model,";
        Issues<<"model,";
    }
    std::cout<<"x_m,z_m,faces,first_over90,second_over90,pair_over90,pair_below1pct,min_area_ratio\n"
             <<std::setprecision(10);
    Issues<<"x_m,z_m,section,material,triangle,rest_area_mm2,min_height_mm,longest_mm,"
          <<"first_deg,second_deg,pair_deg,pair_area_ratio\n"<<std::setprecision(10);
}

// Repeat the pair at multiple offsets. Also apply each contact in isolation
// to distinguish local topology problems from overlapping displacements.
bool Sweep(const std::vector<FSection>& Sections,std::ostream& Issues,bool Dense,bool Mirror,int Model=-1)
{
    bool Good=true;
    std::vector<double> Xs,Zs;
    if (Dense)
    {
        for (int I=-65;I<=-25;++I) Xs.push_back((Mirror ? -.01:.01)*I);
        for (int I=120;I<=193;++I) Zs.push_back(.01*I);
    }
    else
    {
        Xs={-.58,-.55,-.52,-.50,-.45,-.40,-.35,-.30};
        if (Mirror) for (auto& X:Xs) X=-X;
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
                if (Model>=0) Issues<<Model<<',';
                Issues<<X<<','<<Z<<','<<J<<','<<S.Material<<','<<K<<','<<T.Area<<','<<T.Height<<','
                      <<T.Longest<<','<<F[K].Angle<<','<<G[K].Angle<<','<<T.Angle<<','<<T.Fraction<<'\n';
            }
        }
        if (!Both.Valid || !Both.Moved) throw std::runtime_error("empty pair test");
        if (One.Flipped || Two.Flipped || Both.Flipped || Both.Small) Good=false;
        if (Model>=0) std::cout<<Model<<',';
        std::cout<<X<<','<<Z<<','<<Both.Valid<<','<<One.Flipped<<','<<Two.Flipped<<','
                 <<Both.Flipped<<','<<Both.Small<<','<<Both.Ratio<<'\n';
    }
    return Good;
}

// The same prescribed field is tested with both signs of X on every stock
// hood. This isolates shape sensitivity from differences in the driving rig.
bool Fleet(const fs::path& Root,const fs::path& Dest)
{
    std::vector<fs::path> Files;
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const std::string Name=PosadkaDamage::Bodies::File(PosadkaLineup::Cars[I].Source);
        const auto Path=Root/std::to_string(I)/(Name+"_1.p35");
        if (fs::exists(Dest) && fs::equivalent(Path,Dest))
            throw std::runtime_error("need a separate CSV output");
        Files.push_back(Path);
    }
    std::ofstream Issues(Dest);
    Issues.exceptions(std::ios::failbit|std::ios::badbit);
    Headers(Issues,true);
    bool Good=true;
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const auto Data=Read(Files[I]);
        std::vector<FSection> Sections;
        if (const auto* Error=Parse(Data,Sections)) throw std::runtime_error(Error);
        for (bool Mirror:{false,true})
            if (!Sweep(Sections,Issues,false,Mirror,I)) Good=false;
    }
    Issues.close();
    return Good;
}
}

int main(int argc,char** argv)
try
{
    const bool Mirror=argc==4 && std::string_view(argv[2])=="--mirror";
    const bool Dense=Mirror || (argc==4 && std::string_view(argv[2])=="--dense");
    const bool Scan=Dense || (argc==4 && std::string_view(argv[2])=="--sweep");
    const bool Baseline=argc>=4 && std::string_view(argv[argc-1])=="--baseline";
    const int Args=argc-int(Baseline);
    if (Args==4 && std::string_view(argv[2])=="--fleet")
        return Fleet(argv[1],argv[3]) || Baseline ? 0:1;
    const bool Custom=Args==6 && std::string_view(argv[3])=="--pair";
    if (Args!=3 && !Custom && !Scan) return 2;
    const auto* Dest=argv[Scan ? 3:2];
    if (fs::exists(Dest) && fs::equivalent(argv[1],Dest))
        throw std::runtime_error("need a separate P35M output");
    const auto Data=Read(argv[1]);
    std::vector<FSection> Sections;
    if (const auto* Error=Parse(Data,Sections)) throw std::runtime_error(Error);
    if (Scan)
    {
        std::ofstream Issues(Dest);
        Issues.exceptions(std::ios::failbit|std::ios::badbit);
        Headers(Issues,false);
        Sweep(Sections,Issues,Dense,Mirror);
        Issues.close();
        return 0;
    }
    HoodSlide Sheet;
    const double X=Custom ? Metres(argv[4]):-.65;
    const double Z=Custom ? Metres(argv[5]):1.82;
    const Vec First{X,.85,Z-.081};
    Strike(Sheet,First);
    if (std::abs(Sheet.Shift(First).X-(X<0. ? .205:-.205))>1.e-9) throw std::runtime_error("first contact");
    Strike(Sheet,{X,.85,Z+.081});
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
