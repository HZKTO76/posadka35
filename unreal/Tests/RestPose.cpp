// №93. Разное время ожидания ответа меняет фазу дыхания в начале падения.
// Контроль высоты опор у трёх актёрских траекторий, включая конец сцены.
#include "StarletCast.h"
#include "PosadkaSummitStage.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>

int main(int argc,char** argv)
{
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    assert(argc==3);
    Cast People(argv[1],argv[2]);
    BridgeRig(People.Writer);BridgeRig(People.Pilot);
    std::puts("ending,utug,poses,head_cm,shoulder_cm,thigh_cm,shoe_l_cm,shoe_r_cm");
    for (int Plan:{4,9}) for (bool U:{false,true})
    {
        if (Plan==9 && U) continue;
        const auto& Rig=U ? People.Pilot:People.Writer;
        float Max[5]{};
        Bones Reference{};
        constexpr int Count=96;
        for (int I=0;I<Count;++I)
        {
            X::Take V;
            V.Now=X::Phase::LastFrame;
            V.Split=Plan==9;
            V.WaveEnding=V.Split ? 0:4;
            V.Pick=V.Split ? 2:1;
            V.Rhythm=I%2;
            V.Clock=I*26.147+217.13;
            Bones B{};
            const float Closed=X::Pose(V,U,People.Gait,Rig,B.data());
            assert(Closed==1.f);
            if (I==0) Reference=B;
            for (std::size_t K=0;K<B.size();++K)
                assert(std::abs(B[K]-Reference[K])<1.e-5f);
            float Z[]{1.e5f,1.e5f,1.e5f,1.e5f,1.e5f};
            const int Side=U ? 0:4;
            for (int Part:{PosadkaRig::Body,PosadkaRig::Hair,PosadkaRig::Face})
            for (const auto& J:Rig.Parts[Part].Rest)
            {
                const auto P=PosadkaRig::Bone(B.data(),J).Point(J.P);
                assert(P.Y>=-.00015f && std::isfinite(P.Y));
                const int K=J.Joint[0];
                const int Target=Part!=PosadkaRig::Body || K==4 ? 0:K==5+Side ? 1:K==13+Side ? 2:
                    K==15 || K==16 ? 3:K==19 || K==20 ? 4:-1;
                if (Target>=0) Z[Target]=std::min(Z[Target],100.f*P.Y);
            }
            for (int K=0;K<5;++K)
            {
                assert(Z[K]<(K==2 ? 2.f:1.5f));
                Max[K]=std::max(Max[K],Z[K]);
            }
        }
        std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f\n",Plan,U,Count,Max[0],Max[1],Max[2],Max[3],Max[4]);
        std::fflush(stdout);
    }
}
