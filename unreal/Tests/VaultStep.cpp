// №93. Последние шаги и опора на мосту. Скользящая подошва измеряется
// по одним и тем же вершинам двух соседних кадров, в мире, в см/с.
#include "PosadkaSurfPose.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace
{
using namespace PosadkaSurf;
using namespace PosadkaSurf::Motion;
template<class T> void Load(T& Mesh,const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && Mesh.Load(Bytes.data(),Bytes.size()));
}

void Check(const PosadkaGait::Library& G,const PosadkaRig::Model& Rig,int Hz,bool U,bool Beat,bool Before)
{
    Take V;
    V.Now=PosadkaSummit::Phase::Wave;V.Pick=2;V.WaveEnding=5;V.Pass=true;
    const auto& Skin=Rig.Parts[PosadkaRig::Body].Rest;
    std::vector<Vec> Last(Skin.size());
    int Count=0,Paired=0,Correct=0;
    double Sum=0.,Peak=0.,First=0.,Pivot=0.,Ankle=0.,Hip=0.,Palm=0.,Knee=0.;
    float Width=100.f,Bend=0.f,Gap=100.f;
    Vec Prior[2]{},HipWas{},KneeWas[2]{},Hands[2]{};
    for (int I=Hz;I<=6*Hz;++I)
    {
        V.T=double(I)/Hz;V.Clock=31.72+V.T;V.Rhythm=Beat && V.T>=1.85;
        Route R(V,U);
        if (R.Air>-.08) break;
        const auto M=Where(V,U);
        float B[324]{};
        Pose(V,U,G,Rig,B);
        const auto Center=Place(M,Get(B,0).Point({0,.94f,0}));
        const bool Moving=V.T>=1.16;
        const auto Speed=[&](Vec A,Vec Was){return Hz*std::sqrt(double((A+Was*(-1)).Size2()));};
        if (Moving) Hip=std::max(Hip,Speed(Center,HipWas));
        HipWas=Center;
        Vec Feet[2],Wrist[2];
        for (int J:{0,1})
        {
            const int K=J ? 9:5;
            const float S=J ? -1.f:1.f;
            Feet[J]=Get(B,K+10).Point({.095f*S,.08f,0});
            Wrist[J]=Get(B,K+2).Point({.1803f*S,.838f,-.005f});
            const auto F=Place(M,Feet[J]),A=Place(M,Get(B,K+9).Point({.095f*S,.50f,0}));
            const auto P=Place(M,Wrist[J]);
            if (Moving)
            {
                Ankle=std::max(Ankle,Speed(F,Prior[J]));
                Knee=std::max(Knee,Speed(A,KneeWas[J]));
                if (R.Air>-.705) Palm=std::max(Palm,Speed(P,Hands[J]));
                if (R.Air< -1.55 && V.T>1.8)
                {
                    const auto D=Get(B,K+1).Rotate({0,-1,0}).Dot(Get(B,K+2).Rotate({0,-1,0}));
                    Bend=std::max(Bend,std::acos(std::clamp(D,-1.f,1.f))/PosadkaTerms::Players::Rad);
                }
            }
            Prior[J]=F;KneeWas[J]=A;Hands[J]=P;
        }
        if (R.Air>-.55) continue;
        if (Moving) Width=std::min(Width,100.f*(Feet[0].X-Feet[1].X));
        const float Spread=Feet[0].Z-Feet[1].Z;
        if (R.N>.65 && R.Air< -1.55 && std::abs(Spread)>.16f)
        {
            ++Paired;
            Correct+=Spread*(Wrist[0].Z-Wrist[1].Z)<0.f;
        }
        // Общая разделяющая плоскость для ботинок и нижней части обеих
        // голеней. Измерение по вершинам модели после деформации.
        const auto Across=(Feet[0]+Feet[1]*(-1)).Unit();
        float Lower[3]{1.f,1.f,1.f},Upper[3]{-1.f,-1.f,-1.f};
        for (size_t K=0;K<Skin.size();++K)
        {
            const auto& J=Skin[K];
            if (J.P.Y>.34f) continue;
            const auto Local=PosadkaRig::Bone(B,J).Point(J.P);
            int Plane=0;
            for (float D:{Local.X,Local.Dot(Across),Local.Dot((Vec{1,0,0}+Across).Unit())})
            {
                if (J.P.X>0.f) Lower[Plane]=std::min(Lower[Plane],D);
                else Upper[Plane]=std::max(Upper[Plane],D);
                ++Plane;
            }
            if (J.P.Y>.125f) continue;
            const auto P=Place(M,Local);
            const auto L=Last[K]; Last[K]=P;
            if (!Moving || P.Z>.8f || L.Z>.8f) continue;
            const double D=Hz*std::hypot(double(P.X-L.X),double(P.Y-L.Y));
            assert(std::isfinite(D));
            Sum+=D;++Count;
            Peak=std::max(Peak,D);
            if (V.T<1.73) First=std::max(First,D);
            else if (R.N<=2.) Pivot=std::max(Pivot,D);
        }
        float Space=-100.f;
        for (int J:{0,1,2}) Space=std::max(Space,100.f*(Lower[J]-Upper[J]));
        Gap=std::min(Gap,Space);
    }
    assert(Count>100*Hz && Paired>0);
    std::printf("%d,%d,%d,%d,%.4f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.3f,%d,%d,%.2f,%.2f\n",
        Hz,U,Beat,Count,Sum/Count,Peak,First,Pivot,Width,Hip,Knee,Ankle,Palm,Correct,Paired,Bend,Gap);
    std::fflush(stdout);
    if (Before) return;
    assert(Palm<.04 && Correct==Paired && Bend<20.f);
    assert(Sum/Count<.01 && Peak<1.2 && First<.01);
    assert(Width>10.f && Gap>3.4f && Hip<230. && Ankle<430. && Knee<455.);
    // Первый удар ведущей ноги в дорожке 28–30 не зависит от ритма.
    V.T=U ? 2.26:1.95;
    assert(std::abs(Route(V,U).N-1.)<1.e-6);
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || (argc==4 && std::string_view(argv[3])=="--baseline"));
    PosadkaGait::Library G;
    PosadkaRig::Model R[2];
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(R[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Load(R[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    BridgeRig(R[0]);BridgeRig(R[1]);
    std::puts("hz,utug,beat,pairs,mean_cm_s,peak_cm_s,join_cm_s,pivot_cm_s,min_width_cm,hip_cm_s,"
              "knee_cm_s,ankle_cm_s,grip_cm_s,counter,spread,bend_deg,lower_gap_cm");
    for (int Hz:{30,60,120}) for (bool U:{false,true}) for (bool Beat:{false,true}) Check(G,R[U],Hz,U,Beat,argc==4);
}
