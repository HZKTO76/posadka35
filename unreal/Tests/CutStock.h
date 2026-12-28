// Чтение штатной боковины P35M для сравнения узлов и замера времени разреза.
#pragma once
#include "../Source/Posadka35/PosadkaTyreCut.h"
#include "../Source/PosadkaBake/Private/P35FactoryRim.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <stdexcept>

namespace CutTest
{
namespace Cut=PosadkaTyres::Cut;
namespace fs=std::filesystem;
using PosadkaDamage::Point;

struct Tyre
{
    Cut::Mesh Data;
    double Flange;

    explicit Tyre(const fs::path& Path)
    {
        using namespace PosadkaBake;
        std::ifstream File(Path,std::ios::binary);
        const std::vector<std::uint8_t> Raw(std::istreambuf_iterator<char>(File),{});
        std::vector<FSection> Parts;
        if (Parse(Raw,Parts) || Parts.size()!=1 || Parts[0].Material!=1)
            throw std::runtime_error("expected one stock tyre section");
        const auto& S=Parts.front();
        Data.Nodes.reserve(S.NumVertices);
        double Inner=100.;
        for (unsigned K=0;K<S.NumVertices;++K)
        {
            const auto A=S.Vertex(K);
            Inner=std::min(Inner,FactoryRim::Radius(A));
            Cut::Vertex V;
            V.P={A.Position[0],A.Position[1],A.Position[2]};
            V.N={A.Normal[0],A.Normal[1],A.Normal[2]};
            // Та же реконструкция отсутствующей в P35M касательной, что в CordCut.
            const Point T{-V.P.Z,0.,V.P.X};
            V.T=V.N.Cross(T.Cross(V.N));
            if (V.T.Length()<1.e-8) V.T=V.N.Cross({0.,1.,0.});
            if (V.T.Length()>0.) V.T=V.T*(1./V.T.Length());
            V.U=A.UV[0]; V.V=A.UV[1];
            std::copy_n(A.Color,4,V.Color.begin());
            Data.Nodes.push_back(V);
        }
        Data.Indices.resize(S.NumIndices);
        std::memcpy(Data.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));
        Flange=std::round((Inner+.2)*100.)*.01;
    }
};
}
