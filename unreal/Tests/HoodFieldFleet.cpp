// c++ -pipe -std=c++20 -O2 Tests/HoodFieldFleet.cpp -o HoodFieldFleet
// HoodFieldFleet BAKED [--baseline] > field.csv
// HoodFieldFleet BAKED --dense [--baseline] > dense.csv (2114, 2131, Tico)
// HoodFieldFleet BAKED --export DIR > DIR/fold.csv (VAZ-2115 example)
// Isolate the local crease on a flat displacement grid, before adding the
// deformation of the frame. Sample the same stock P35M in fp32 and fp16.
#include "HoodFoldFixture.h"
#include "DamageSampling.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace HoodFoldFixture;
using PosadkaDamage::Point;
using PosadkaDamage::Field;
struct Filtered
{
    Field Map;
    void Set(const HoodSlide& Sheet)
    {
        static const Field Zero=[](){
            Field Empty;
            Empty.Texels.resize(4*Field::Band);
            return Empty;
        }();
        if (!Map.Overlay(Zero,{135.,0.,80.},{90.,100.,60.},[&](Point P,Point)
        {
            const Vec D=Sheet.Shift({-.01*P.Y,.01*P.Z,.01*P.X});
            return Point{100.*D.Z,-100.*D.X,100.*D.Y};
        })) throw std::runtime_error("overlay");
    }
    Vec Shift(Vec P) const
    {
        auto D=DamageSampling::Metal(Map,{100.*P.Z,-100.*P.X,100.*P.Y});
        return Vec{-D.Y,D.Z,D.X}*.01;
    }
};
}

int main(int argc,char** argv)
{
    const bool Export=argc==4 && std::string_view(argv[2])=="--export";
    const bool Before=argc>=3 && std::string_view(argv[argc-1])=="--baseline";
    const bool Dense=argc-int(Before)==3 && std::string_view(argv[2])=="--dense";
    if (argc-int(Before)!=2 && !Export && !Dense) return 2;
    std::vector<double> Xs={.58,.55,.52,.50,.45,.40,.35,.30};
    std::vector<double> Zs={1.34,1.42,1.50,1.58,1.66,1.74,1.82};
    if (Dense)
    {
        Xs.clear();
        Zs.clear();
        for (int I=25;I<=65;++I) Xs.push_back(.01*I);
        for (int I=121;I<=194;++I) Zs.push_back(.01*I);
    }
    bool Failed=false;
    const auto Root=std::filesystem::path(argv[1]);
    if (!Export) std::cout<<"id,x_m,z_m,faces,single32,single16,pair32,pair16,small32,small16,min32,min16,single_small32,single_small16\n"<<std::setprecision(10);
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        // Three hoods without any warning in the original 8 x 7 sample.
        if (Dense && Id!=PosadkaLineup::Torp && Id!=9 && Id!=PosadkaLineup::Tico) continue;
        if (Export && Id!=PosadkaLineup::Fifteen) continue;
        const auto* Name=PosadkaDamage::Bodies::File(PosadkaLineup::Cars[Id].Source);
        std::ifstream File(Root/std::to_string(Id)/(std::string(Name)+"_1.p35"),std::ios::binary);
        const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(File),{}};
        std::vector<PosadkaBake::FSection> Sections;
        if (const auto* Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
        for (int Side:{1,-1}) for (double X0:Xs) for (double Z:Zs)
        {
            const double X=Side*X0;
            if (Export && (X!=.35 || Z!=1.58)) continue;
            HoodSlide Sheet;
            Stats Results[4]{};
            Filtered Wpo;
            for (int I:{0,1})
            {
                Strike(Sheet,{X,.85,Z+(I==0 ? -.081:.081)});
                if (Sheet.Version()!=unsigned(I+1)) throw std::runtime_error("missing crease");
                Wpo.Set(Sheet);
                for (int Half:{0,1})
                {
                    if (Half) DamageSampling::ToHalf(Wpo.Map);
                    for (const auto& S:Sections) Results[2*I+Half].Measure(Wpo,S,nullptr);
                }
            }
            if (Export)
            {
                const auto Dest=std::filesystem::path(argv[3])/"partner_1.p35";
                if (std::filesystem::exists(Dest) &&
                    std::filesystem::equivalent(Dest,Root/std::to_string(Id)/(std::string(Name)+"_1.p35"))) return 2;
                auto Out=Data;
                Stats R;
                for (const auto& S:Sections) R.Measure(Wpo,S,Out.data()+(S.Vertices-Data.data()));
                if (const auto* Error=PosadkaBake::Parse(Out,Sections)) throw std::runtime_error(Error);
                std::ofstream Stream(Dest,std::ios::binary);
                Stream.exceptions(std::ios::failbit|std::ios::badbit);
                Stream.write(reinterpret_cast<const char*>(Out.data()),Out.size());
                Stream.close();
                std::cout<<"faces,moved_vertices,peak_mm,rotated_over_90deg,below_1pct,min_area_ratio\n"
                         <<std::setprecision(10)<<R.Valid<<','<<R.Moved<<','<<R.Peak<<','<<R.Flipped
                         <<','<<R.Small<<','<<R.Ratio<<'\n';
                return 0;
            }
            for (const auto& R:Results) Failed|=R.Flipped || R.Small || !R.Valid;
            const auto& A=Results[2];
            const auto& B=Results[3];
            std::cout<<Id<<','<<X<<','<<Z<<','<<A.Valid<<','<<Results[0].Flipped<<','<<Results[1].Flipped
                     <<','<<A.Flipped<<','<<B.Flipped<<','<<A.Small<<','<<B.Small<<','<<A.Ratio<<','<<B.Ratio
                     <<','<<Results[0].Small<<','<<Results[1].Small<<'\n';
        }
    }
    if (!std::cout.flush()) return 1;
    return (Failed && !Before) || Export ? 1:0;
}
