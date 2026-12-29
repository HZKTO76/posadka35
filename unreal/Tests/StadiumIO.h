#pragma once
#include "P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace StadiumTests
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using File=std::vector<uint8_t>;
using Mesh=std::vector<FSection>;

inline void Check(bool Pass)
{
    if (!Pass) throw std::runtime_error("Stadium regression");
}

inline File Load(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    File Bytes(std::istreambuf_iterator<char>(In),{});
    Mesh Parts;
    Check(!Parse(Bytes,Parts));
    return Bytes;
}

inline void Save(const fs::path& Path,const Mesh& Parts)
{
    fs::create_directories(Path.parent_path());
    std::ofstream Out(Path,std::ios::binary);
    const auto Write=[&](const void* P,size_t N){Out.write(static_cast<const char*>(P),std::streamsize(N));};
    const uint32_t Header[]={1,uint32_t(Parts.size())};
    Write("P35M",4);
    Write(Header,sizeof(Header));
    for (const auto& S:Parts)
    {
        const uint32_t Part[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Part,sizeof(Part));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(uint32_t));
    }
    Out.close();
    Check(Out.good());
    Load(Path);
}

}
