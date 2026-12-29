// Send P35M to the caller's pipe. No second copy of the city tile on disk.
#include "P35SquareEdges.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

using namespace PosadkaBake;

int main(int argc,char** argv)
{
    if(argc!=2) return 1;
    std::ifstream Source(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes((std::istreambuf_iterator<char>(Source)),{});
    std::vector<FSection> Sections;
    if(Parse(Bytes,Sections) || Sections.size()!=26) return 2;
    SquareEdges::Storage Tmp;
    if(SquareEdges::Prepare("city_12",Bytes,Sections,Tmp)) return 3;
    Bytes.back()^=1;
    if(SquareEdges::Prepare("city_15",Bytes,Sections,Tmp)) return 4;
    Bytes.back()^=1;
    --Sections[4].NumVertices;
    if(SquareEdges::Prepare("city_15",Bytes,Sections,Tmp)) return 5;
    ++Sections[4].NumVertices;
    if(!Tmp.Vertices.empty() || !Tmp.Indices.empty()) return 6;
    if(!SquareEdges::Prepare("city_15",Bytes,Sections,Tmp)) return 7;
    if(SquareEdges::Prepare("city_15",Bytes,Sections,Tmp)) return 8;
#ifdef _WIN32
    if(_setmode(_fileno(stdout),_O_BINARY)==-1) return 9;
#endif
    std::cout.write(reinterpret_cast<const char*>(Bytes.data()),12);
    for(const auto& S:Sections)
    {
        const uint32_t Info[]={S.Material,S.NumVertices,S.NumIndices};
        std::cout.write(reinterpret_cast<const char*>(Info),sizeof(Info));
        std::cout.write(reinterpret_cast<const char*>(S.Vertices),sizeof(FVertex)*S.NumVertices);
        std::cout.write(reinterpret_cast<const char*>(S.Indices),sizeof(uint32_t)*S.NumIndices);
    }
    return std::cout.flush() ? 0 : 10;
}
