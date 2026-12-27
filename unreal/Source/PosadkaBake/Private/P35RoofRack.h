// Опоры продольных рейлингов 2104. Запекаются в металлическую секцию
// основы кузова и следуют за тем же полем смещения, что и трубка.
#pragma once
#include "P35Refine.h"
#include <numbers>

namespace PosadkaBake::RoofRack
{
inline void Mount(FRefinedSection& M,double X,int Side,int End)
{
    constexpr unsigned N=24;
    // Переход от резиновой пяты к сужающемуся основанию и седлу трубы.
    struct Row { double Z,Half,Width,Slide,Tilt,Slope; };
    const double H=End ? 142.15 : 142.82;
    const Row Rows[]={
        {H-.87, 6.45,2.12, 0,0,.0},{H+.57,6.45,2.12,0,0,.12},
        {H+.73,6.28,2.03,0,0,.95},{H+.78,5.97,1.84,0,0,.18},
        {H+1.06,5.91,1.79,0,0,.21},{146.16,5.22,1.56,-.24,-.73,.22},
        {147.55,4.82,1.39,-.68,-.96,.35},{148.02,4.57,1.29,-.72,-.96,1.18}
    };
    using Index=std::uint32_t;
    const Index Start=Index(M.Vertices.size());
    for (unsigned K=0;K<std::size(Rows);++K)
    {
        const auto& R=Rows[K];
        for (unsigned I=0;I<N;++I)
        {
            const double A=I*2*std::numbers::pi/N,C=std::cos(A),S=std::sin(A);
            const double NX=R.Width/R.Half*C,NY=S,NZ=R.Slope;
            const double L=std::hypot(NX,NY,NZ);
            const std::uint8_t Shade=K<3 ? 4 : 9;
            M.Vertices.push_back({{float(X+End*R.Slide+R.Half*C),float(Side*56.675+R.Width*S),
                                   float(R.Z+End*R.Tilt*C-.19*Side*R.Width*S)},
                {float(NX/L),float(NY/L),float(NZ/L)},{K<3 ? -12.71f : -12.39f,K<3 ? -12.f : -12.16f},
                {Shade,Shade,std::uint8_t(Shade+1),255}});
            if (K)
            {
                const Index J=Start+K*N+I,Q=Start+K*N+(I+1)%N;
                M.Indices.insert(M.Indices.end(),{J-N,J,Q,Q,Q-N,J-N});
            }
        }
    }
    // Торец под трубкой. Нижнее кольцо утоплено в металл крыши.
    const Index Centre=Index(M.Vertices.size());
    M.Vertices.push_back({{float(X-End*.72),float(Side*56.675),148.02f},{0,0,1},
        {-12.39f,-12.16f},{9,9,10,255}});
    for (unsigned J=0;J<N;++J)
        M.Indices.insert(M.Indices.end(),{Centre,Centre-N+(J+1)%N,Centre-N+J});
}

inline bool Fit(std::vector<FSection>& Parts,FRefinedSection& Storage)
{
    for (auto& S:Parts)
    {
        if (S.Material!=1) continue;
        unsigned Rails=0;
        for (unsigned K=0;K<S.NumVertices;++K)
        {
            const auto V=S.Vertex(K);
            const auto [X,Y,Z]=V.Position;
            if (Z<145 || std::abs(std::abs(Y)-56.675)>1.12 ||
                std::abs(V.UV[0]+12.25)>.001 || std::abs(V.UV[1]+12.3)>.001) continue;
            if (X<-171 || X>13) Rails|=1u<<((X>0)*2+(Y>0));
        }
        if (Rails!=15) continue;
        Storage.Vertices.resize(S.NumVertices);
        Storage.Indices.resize(S.NumIndices);
        std::memcpy(Storage.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
        std::memcpy(Storage.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));
        for (int Side:{-1,1})
        {
            Mount(Storage,10.35,Side,1);
            Mount(Storage,-79,Side,0);
            Mount(Storage,-167.9,Side,-1);
        }
        S=Storage.View(1);
        return true;
    }
    return false;
}
}
