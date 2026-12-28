// Проверка распознавания канавки до деления внутренних рядов. Используется
// каталог old/flex, полученный через bash Tests/check_tyre_footprint.sh --baseline.
// c++ -std=c++20 -O2 Tests/TrailBand.cpp -o Saved/TrailBand
// Saved/TrailBand Saved/FootprintCheck.XXXXXX/old/flex
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int Argc,char** Argv)
{
    using namespace PosadkaBake;
    if (Argc!=2) return 2;
    for (int Side:{-1,1})
    {
        const auto File=std::filesystem::path(Argv[1])/
            (Side<0 ? "stock_niva_trail_tyre_l.p35" : "stock_niva_trail_tyre_r.p35");
        std::ifstream Input(File,std::ios::binary);
        const std::vector<std::uint8_t> Raw(std::istreambuf_iterator<char>(Input),{});
        std::vector<FSection> Parts;
        if (Parse(Raw,Parts) || Parts.size()!=1) return 1;
        const auto& S=Parts.front();
        FRefinedSection Original;
        for (unsigned J=0;J<S.NumVertices;++J) Original.Vertices.push_back(S.Vertex(J));
        for (unsigned J=0;J<S.NumIndices;++J) Original.Indices.push_back(S.IndexAt(J));
        auto Copy=Original;
        assert(TyreFlex::TrailBand(Copy,Side));
        assert(Copy.Indices.size()==S.NumIndices+384*3 && Copy.Vertices.size()==S.NumVertices+192);
        assert(!TyreFlex::TrailBand(Copy,Side) && !TyreFlex::TrailBand(Copy,0));
        Copy=Original;
        assert(!TyreFlex::TrailBand(Copy,-Side));

        std::size_t Base=0,Rejected=0;
        for (;Base<S.NumIndices;Base+=3)
        {
            const auto V=S.Vertex(S.IndexAt(Base));
            if (std::abs(Side*V.Position[1]-8.6625)<.001 && V.UV[0]==-13.f) break;
        }
        constexpr int Size=48*(5+2+2)*3;
        assert(Base+Size<=S.NumIndices);
        // Ошибка даже в последнем секторе должна оставить всю секцию без изменений.
        const auto Reject=[&]()
        {
            const auto Prior=Copy;
            assert(!TyreFlex::TrailBand(Copy,Side));
            assert(Copy.Indices==Prior.Indices && Copy.Vertices.size()==Prior.Vertices.size());
            assert(!std::memcmp(Copy.Vertices.data(),Prior.Vertices.data(),S.NumVertices*sizeof(FVertex)));
            Copy=Original;
            ++Rejected;
        };
        for (int K=0;K<Size;K+=11)
        {
            const auto J=Original.Indices[Base+K];
            Copy.Indices[Base+K]=S.NumVertices; Reject();
            Copy.Indices[Base+K]=0; Reject();
            Copy.Vertices[J].Position[0]+=.1f; Reject();
            Copy.Vertices[J].UV[0]=-.1f; Reject();
        }
        Copy.Indices.resize(Base+Size-3); Reject();
        Copy.Indices.pop_back(); Reject();
        std::swap(Copy.Indices[Base+2],Copy.Indices[Base+4]); Reject();
        std::cout<<"Trail side "<<Side<<" rejected "<<Rejected<<" damaged strips\n";
    }
}
