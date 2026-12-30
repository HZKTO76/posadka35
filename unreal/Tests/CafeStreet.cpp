#include "../Source/Posadka35/PosadkaCafeStreet.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace PosadkaCafe::StreetDetail;
    const auto M=PosadkaCafe::Street();
    int GlassArea=0;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>=-800 && X<=1100 && Y>=-160 && Y<=650);
        assert(Y>=380 || Z<=-1);
        const auto [A,B,C]=V.Normal;
        assert(std::abs(std::hypot(A,B,C)-1.)<1.e-5);
        for (auto U:V.UV) assert(U>=-13.f && U<=-12.f);
        if (Y==571 && B<-.99f && V.Color[0]==255) ++GlassArea;
    }
    assert(GlassArea==4);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int K)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I+K)).Position;
            return Point{X,Y,Z};
        };
        const auto N=Cross(Minus(At(1),At(0)),Minus(At(2),At(0)));
        for (int K=0;K<3;++K)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+K]).Normal;
            assert(X*N.X+Y*N.Y+Z*N.Z<-.001);
        }
    }
    assert(M.Indices.size()<=90000);
    std::printf("%zu vertices, %zu triangles\n",M.Vertices.size(),M.Indices.size()/3);
}
