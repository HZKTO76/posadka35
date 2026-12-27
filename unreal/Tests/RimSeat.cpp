// c++ -std=c++20 -O2 unreal/Tests/RimSeat.cpp -o RimSeat
// Проверяем контакт металла и резины в сечениях между вершинами полигонов.
#include "../Source/PosadkaBake/Private/P35WheelTrim.h"
#include "../Source/PosadkaBake/Private/P35MatizRim.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
struct Model
{
    std::vector<std::uint8_t> Data;
    std::vector<FSection> Sections;
    FRefinedSection Dressed;
    explicit Model(const fs::path& File)
    {
        std::ifstream In(File,std::ios::binary);
        assert(In);
        Data.assign(std::istreambuf_iterator<char>(In),{});
        assert(!Parse(Data,Sections));
        const auto Before=Sections.front();
        assert(WheelTrim::Prepare(File.stem().string(),Sections,Dressed));
        const auto& After=Sections.front();
        assert(After.Material==Before.Material && After.NumIndices>Before.NumIndices);
        if (File.stem().string().starts_with("mod_tyre_")) assert(!std::memcmp(After.Vertices,Before.Vertices,Before.NumVertices*sizeof(FVertex)));
        assert(!std::memcmp(After.Indices,Before.Indices,Before.NumIndices*sizeof(std::uint32_t)));
        for (unsigned I=Before.NumIndices;I<After.NumIndices;I+=3)
        {
            const auto A=After.Vertex(After.IndexAt(I)),B=After.Vertex(After.IndexAt(I+1)),C=After.Vertex(After.IndexAt(I+2));
            for (const auto& V:{A,B,C})
            {
                const auto& N=V.Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<1.e-5);
                double Orientation=0;
                for (int J=0;J<3;++J)
                {
                    const int U=(J+1)%3,W=(J+2)%3;
                    Orientation+=N[J]*((B.Position[U]-A.Position[U])*(C.Position[W]-A.Position[W])-
                                       (C.Position[U]-A.Position[U])*(B.Position[W]-A.Position[W]));
                }
                assert(Orientation<0.);
            }
        }
    }
};

struct Point { double R,Y; };
struct Edge { Point A,B; };
using Profile=std::vector<Edge>;
Profile Cut(const FSection& S,double Angle)
{
    const double C=std::cos(Angle),D=std::sin(Angle);
    Profile Out;
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        Point P[3];
        double Dist[3];
        for (int J=0;J<3;++J)
        {
            const auto V=S.Vertex(S.IndexAt(I+J));
            P[J]={C*V.Position[0]+D*V.Position[2],V.Position[1]};
            Dist[J]=C*V.Position[2]-D*V.Position[0];
        }
        Point Q[2];
        int Count=0;
        for (int J=0;J<3;++J)
        {
            const int K=(J+1)%3;
            if ((Dist[J]<0)==(Dist[K]<0)) continue;
            const double T=Dist[J]/(Dist[J]-Dist[K]);
            Q[Count++]={std::lerp(P[J].R,P[K].R,T),std::lerp(P[J].Y,P[K].Y,T)};
        }
        if (Count==2 && Q[0].R>0 && Q[1].R>0) Out.push_back({Q[0],Q[1]});
    }
    return Out;
}

bool Contact(const Profile& A,const Profile& B,int Side)
{
    const auto Cross=[](Edge E,Point P)
    {
        return (E.B.R-E.A.R)*(P.Y-E.A.Y)-(E.B.Y-E.A.Y)*(P.R-E.A.R);
    };
    for (auto U:A) for (auto V:B)
    {
        if (Side && V.A.Y*Side<0) continue;
        if (Cross(U,V.A)*Cross(U,V.B)<0 && Cross(V,U.A)*Cross(V,U.B)<0) return true;
    }
    return false;
}
}
int main(int Argc,char** Argv)
{
    const fs::path Root=fs::path(Argc>1 ? Argv[1] : "unreal/Content/PosadkaData")/"meshes";
    unsigned Checked=0;
    for (auto ModelId:{"klassik","granit","matiz"}) for (std::string Side:{"l","r"})
    {
        const bool Compact=std::string_view(ModelId)=="matiz";
        const bool Steel=Compact || std::string_view(ModelId)=="klassik";
        Model Base(Root/((Compact ? "klassik" : ModelId)+std::string("_wheel_f")+Side+".p35"));
        for (int D=0;D<4;++D)
        {
            std::vector<FRefinedSection> Storage;
            std::vector<FSection> Rim,Tyre;
            assert(FactoryRim::Split(Base.Sections.front(),D,Steel,Storage,Rim,Tyre));
            std::vector<FRefinedSection> Pressed;
            if (Compact) assert(MatizRim::Build(Side=="r",D,Pressed,Rim));
            // Отдельных колец из резины на сменном ободе быть не должно.
            for (const auto& P:(Compact ? Pressed : Storage)[2].Vertices) assert(std::abs(P.Position[1])<=8.51);
            const auto Check=[&](const FSection& Rubber,int Index)
            {
                for (double T:{.001,.048,.065,.094,.131,.311,.522,1.115,2.73,4.192})
                {
                    const auto Barrel=Cut(Rim[1],T),Seat=Cut(Rubber,T);
                    if (!Contact(Barrel,Seat,1) || !Contact(Barrel,Seat,-1) || !Contact(Barrel,Cut(Rim[0],T),0))
                    {
                        std::cerr<<ModelId<<" / "<<Side<<" / "<<D<<" / "<<Index<<" / "<<T<<"  "
                            <<Contact(Barrel,Seat,1)<<Contact(Barrel,Seat,-1)<<Contact(Barrel,Cut(Rim[0],T),0)<<std::endl;
                        std::abort();
                    }
                }
                ++Checked;
            };
            if (!Tyre.empty()) Check(Tyre.front(),-1);
            for (int K=0;K<11;++K)
            {
                const auto Name="mod_tyre_"+std::to_string(K)+(D ? "_s"+std::to_string(D) : "")+"_"+Side;
                Model Catalogue(Root/(Name+".p35"));
                Check(Catalogue.Sections.front(),K);
            }
        }
    }
    assert(Checked==270);
    std::cout<<"RimSeat: "<<Checked<<" tyre/rim pairs\n";
    return 0;
}
