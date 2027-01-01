// №93. Прорыв. Горизонтальная скорость подошвы на опоре в см/с на реальных P35H.
#include "PosadkaRushPose.h"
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
using namespace PosadkaRush;
using namespace PosadkaRush::Movement;
template<class T> void Load(T& M,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Report
{
    int N=0,Core=0;
    double CoreSum=0.,LiftSpeed=0.;
    double Sum=0.,Peak=0.,MaxKnee=0.,MaxHip=0.,MaxSwing=0.,Start=0.,Landing=0.,Turn=0.,Push=0.;
    void Sample(const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,int Hz,bool U,bool Rhythm)
    {
        Take V;V.Now=PosadkaSummit::Phase::Wave;V.WaveEnding=4;V.Pick=1;V.Rhythm=Rhythm;V.Pass=true;
        const auto& Skin=Rig.Parts[PosadkaRig::Body].Rest;
        std::vector<Vec> Last(Skin.size());
        Vec Knees[2]{},Hip{},Boot[2]{};
        float B[324]{};
        for (int I=Hz;;++I)
        {
            V.T=double(I)/Hz;V.Clock=19.5+V.T;
            Run R(V,U);
            if (R.Hit>=0.) break;
            const auto M=Where(V,U);
            Pose(V,U,Gait,Rig,B);
            const auto Q=Place(M,Get(B,0).Point({0,.94f,0}));
            const double Beat=R.Step-std::floor(R.Step);
            double Speed=0.;
            // Первый блок до 1,16 с общий со сценой у башни. Завершаем замер до падения.
            const bool Measure=V.T>=1.16;
            const int Side=int(R.Step)%2;
            for (size_t K=0;K<Skin.size();++K)
            {
                const auto& J=Skin[K];
                if (J.P.Y>.125f) continue;
                const auto P=Place(M,PosadkaRig::Bone(B,J).Point(J.P));
                const auto L=Last[K]; Last[K]=P;
                // Два соседних положения одной вершины не выше 8 мм над бетоном.
                if (!Measure || L.Z>.8f || P.Z>.8f) continue;
                const double D=Hz*std::hypot(double(P.X-L.X),double(P.Y-L.Y));
                assert(std::isfinite(D));
                Speed=std::max(Speed,D);Sum+=D;++N;
                if (R.Step>=1. && (J.P.X<0.f)==Side && Beat>.12 && Beat<.72)
                {
                    CoreSum+=D;
                    ++Core;
                }
            }
            Peak=std::max(Peak,Speed);
            if (R.Step==0.) Turn=std::max(Turn,Speed);
            else if (R.Step<=1.) Start=std::max(Start,Speed);
            else if (Beat<.40) Landing=std::max(Landing,Speed);
            else Push=std::max(Push,Speed);
            if (Measure)
            {
                MaxHip=std::max(MaxHip,Hz*std::sqrt(double((Q+Hip*(-1)).Size2())));
                LiftSpeed=std::max(LiftSpeed,Hz*std::abs(double(Q.Z-Hip.Z)));
            }
            Hip=Q;
            for (int J:{0,1})
            {
                const float X=J ? -.095f:.095f;
                const auto A=Place(M,Get(B,14+4*J).Point({X,.5f,0}));
                const auto F=Place(M,Get(B,15+4*J).Point({X,.08f,0}));
                if (Measure)
                {
                    MaxKnee=std::max(MaxKnee,Hz*std::sqrt(double((A+Knees[J]*(-1)).Size2())));
                    MaxSwing=std::max(MaxSwing,Hz*std::sqrt(double((F+Boot[J]*(-1)).Size2())));
                }
                Knees[J]=A;Boot[J]=F;
            }
        }
    }
};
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
    std::puts("hz,utug,rhythm,pairs,stance_pairs,mean_cm_s,stance_mean_cm_s,peak_cm_s,turn_cm_s,start_cm_s,"
              "landing_cm_s,push_cm_s,knee_cm_s,hip_cm_s,swing_cm_s,hip_vertical_cm_s");
    for (int Hz:{30,60,120}) for (bool U:{false,true}) for (bool Rhythm:{false,true})
    {
        Report Q;
        Q.Sample(G,R[U],Hz,U,Rhythm);
        assert(Q.N>Hz*(U ? 240:100) && Q.Core>Hz*(U ? 75:40));
        std::printf("%d,%d,%d,%d,%d,%.5f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f\n",
            Hz,U,Rhythm,Q.N,Q.Core,Q.Sum/Q.N,Q.CoreSum/Q.Core,Q.Peak,Q.Turn,Q.Start,Q.Landing,Q.Push,
            Q.MaxKnee,Q.MaxHip,Q.MaxSwing,Q.LiftSpeed);
        std::fflush(stdout);
        if (argc==4) continue;
        assert(Q.Sum/Q.N<.02 && Q.Peak<1.25);
        assert(Q.CoreSum/Q.Core<.01 && Q.LiftSpeed<80.);
        assert(Q.MaxKnee<630. && Q.MaxHip<300. && Q.MaxSwing<660.);
    }
}
