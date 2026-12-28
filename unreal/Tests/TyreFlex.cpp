// Проверяет и выгружает действительную секцию шины до WPO.
// Из unreal: Saved/TyreFlex Saved/Fair/wheels Saved/Arch/flex
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace PosadkaBake;
namespace fs=std::filesystem;
double Area(const FSection& S)
{
    double Sum=0.;
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto A=S.Vertex(S.IndexAt(I)),B=S.Vertex(S.IndexAt(I+1)),C=S.Vertex(S.IndexAt(I+2));
        double N[3];
        for (int K=0;K<3;++K)
        {
            const int J=(K+1)%3,L=(K+2)%3;
            N[K]=(B.Position[J]-A.Position[J])*(C.Position[L]-A.Position[L])-
                 (B.Position[L]-A.Position[L])*(C.Position[J]-A.Position[J]);
        }
        const double Size=.5*std::hypot(N[0],N[1],N[2]);
        if (!(Size>0.)) throw std::runtime_error("degenerate");
        Sum+=Size;
    }
    return Sum;
}
int main(int Argc,char** Argv)
{
    if (Argc!=3) return 2;
    fs::create_directories(Argv[2]);
    int Count=0;
    std::puts("file,initial_tris,final_tris,initial_vertices,final_vertices,area_diff_cm2");
    for (const auto& F:fs::directory_iterator(Argv[1]))
    {
        const auto Name=F.path().filename().string();
        if (!Name.starts_with("stock_") || Name.find("_tyre_")==std::string::npos || !Name.ends_with(".p35")) continue;
        std::ifstream Input(F.path(),std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Input),{});
        std::vector<FSection> Sections;
        if (Parse(Bytes,Sections) || Sections.size()!=1) throw std::runtime_error(Name);
        const auto& S=Sections.front();
        FRefinedSection Out;
        if (!TyreFlex::Build(S,Name.ends_with("_r.p35") ? 1 : -1,Out)) throw std::runtime_error(Name);
        const auto T=Out.View(S.Material);
        const double Delta=Area(T)-Area(S);
        std::printf("%s,%u,%u,%u,%u,%.8g\n",Name.c_str(),S.NumIndices/3,T.NumIndices/3,S.NumVertices,T.NumVertices,Delta);
        if (std::abs(Delta)>.001 || T.NumIndices<=S.NumIndices) return 1;
        std::ofstream Stream(fs::path(Argv[2])/Name,std::ios::binary);
        Stream.exceptions(std::ios::failbit|std::ios::badbit);
        Stream.write(reinterpret_cast<const char*>(Bytes.data()),16);
        Stream.write(reinterpret_cast<const char*>(&T.NumVertices),4);
        Stream.write(reinterpret_cast<const char*>(&T.NumIndices),4);
        Stream.write(reinterpret_cast<const char*>(T.Vertices),T.NumVertices*36);
        Stream.write(reinterpret_cast<const char*>(T.Indices),T.NumIndices*4);
        ++Count;
    }
    return Count ? 0 : 2;
}
