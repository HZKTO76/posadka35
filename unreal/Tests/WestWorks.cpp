#include "../Source/Posadka35/PosadkaWestWorks.h"
#include "../Source/Posadka35/PosadkaWestDrive.h"
#include <cassert>
#include <cstdio>

// Выносим размеры резины и плиты в одну систему. По обоим краям
// полоса остаётся проезжей для фургона с зеркалами даже на полном руле.
int main()
{
    namespace W=PosadkaWest;
    namespace R=W::Works;
    int Cases=0;
    for (int I=0;I<int(std::size(W::Bays));++I)
    {
        const int Sign=W::Course::Direction(I);
        const auto M=Sign ? R::Joint(Sign):R::Signal();
        assert(!M.Vertices.empty() && M.Indices.size()%3==0);
        for (auto J:M.Indices) assert(J<M.Vertices.size());
        double Near=999.,Edge=999.;
        for (const auto& P:M.Vertices)
        {
            const auto [X,Y,Z]=P.Position;
            const auto [A,B,C]=P.Normal;
            assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<.0001);
            if (Z>=5.) Near=std::min(Near,std::abs(double(Y)));
            if (Sign && X>=70. && X<=160. && Z>=1. && Z<4.)
            {
                assert(Y*Sign<0.);
                Edge=std::min(Edge,std::abs(double(Y)));
            }
        }
        assert(Near>111.+45.);
        if (Sign) assert(std::abs(Edge-W::PlateStart)<.001);
        for (int J=-450;J<=450;++J)
        {
            const double Offset=J*.001;
            assert(Near-std::abs(100.*Offset)>111.);
            if (Sign)
            {
                const double T=W::HalfTrack+W::HalfTread-100.*Offset*Sign;
                assert((T<=Edge+1.e-5)==(Offset*Sign>=W::SafeOffset));
            }
            ++Cases;
        }
        std::printf("%d,%zu,%.2f,%.2f\n",I,M.Indices.size()/3,Near-156.,Sign ? Edge:0.);
    }
    std::fprintf(stderr,"WestWorks: %d offsets, contact edge %.1f mm\n",Cases,W::SafeOffset*1000.);
}
