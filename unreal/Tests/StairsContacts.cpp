// №93. Ввод из контрольной точки ответа. Оба P35H, без UE.
// Контакты считаем по одним и тем же вершинам, а не по корню скелета.
#include "PosadkaStairsPose.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>

namespace
{
using namespace PosadkaStairs;
using namespace PosadkaStairs::Movement;
template<class Asset> void Read(Asset& M,const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<unsigned char> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}

struct Report
{
    int Contacts=0,Braced=0;
    double Slide=0.,Peak=0.,Start=0.,Ground=1.e6,Cuff=1.e6,Far=0.,Blink=0.,Relax=1.;
    void Run(const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,int Hz,bool U)
    {
        Take V;
        V.Now=PosadkaSummit::Phase::Stairs;V.Pick=3;V.DealMade=true;
        const auto& Skin=Rig.Parts[PosadkaRig::Body].Rest;
        float B[324]{};
        Vec Eye{};
        std::vector<Vec> Last(Skin.size());
        for (int Frame=0;Frame<9*Hz;++Frame)
        {
            V.T=double(Frame)/Hz;V.Clock=19.5+V.T;
            const auto M=Where(V,U);
            const auto Expression=Face(V,U);
            const double Lids=Expression.Lids(PosadkaStairs::Pose(V,U,Gait,Rig,B));
            const auto Look=Get(B,25).Rotate({0,0,1});
            if (Frame==1) Start=std::sqrt((Look+Eye*(-1)).Size2());
            Eye=Look;
            if (V.T>=8. && Frame%3==0)
                for (int L:{PosadkaRig::Hair,PosadkaRig::Face}) for (const auto& J:Rig.Parts[L].Rest)
                    Ground=std::min(Ground,100.*PosadkaRig::Bone(B,J).Point(J.P).Y);
            if (U && V.T>=5.39 && V.T<=5.46) Blink=std::max(Blink,Lids);
            if (U && V.T>=5.57 && V.T<=5.75) Relax=std::min(Relax,std::abs(Lids-Expression.Squint));
            const bool Hold=U && V.T>=5.17 && V.T<=6.2;
            const bool Walk=V.T<=(U ? 3.67:3.66);
            if (!Walk && !Hold) continue;
            const auto R=Get(B,10);
            const auto From=R.Point({-.1803f,1.093f,-.005f}),Axis=R.Rotate({0,-1,0});
            double Near=1.e6;
            for (size_t I=0;I<Skin.size();++I)
            {
                const auto& J=Skin[I];
                const int K=J.Joint[0];
                if (Walk && J.P.Y<.125f)
                {
                    const auto P=Place(M,PosadkaRig::Bone(B,J).Point(J.P));
                    const auto Q=Last[I];Last[I]=P;
                    if (V.T<=(U ? 1.66:.94)+1./Hz || P.Z>.8f || Q.Z>.8f) continue;
                    // Только под опорной ногой, исключая подошву в переносе.
                    const double Step=Route(V,U).Step;
                    if ((int(Step)%2==0)!=(J.P.X<0.f)) continue;
                    const double Speed=Hz*std::hypot(double(P.X-Q.X),double(P.Y-Q.Y));
                    ++Contacts;Slide+=Speed;Peak=std::max(Peak,Speed);
                }
                if (Hold && (K==7 || K==8 || K==21 || K==23))
                {
                    const auto D=PosadkaRig::Bone(B,J).Point(J.P)+From*(-1);
                    const auto Along=D.Dot(Axis);
                    if (Along<0.f || Along>.255f) continue;
                    Near=std::min(Near,100.*std::sqrt((D+Axis*(-Along)).Size2()));
                }
            }
            if (Hold) {++Braced;Cuff=std::min(Cuff,Near);Far=std::max(Far,Near);}
        }
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3 || (argc==4 && std::string_view(argv[3])=="--baseline"));
    PosadkaGait::Library G;
    PosadkaRig::Model Rig[2];
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Rig[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(Rig[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    std::puts("hz,utug,stance_pairs,mean_cm_s,peak_cm_s,first_gaze_chord,head_gap_cm,brace_frames,fingers_axis_min_cm,fingers_axis_max_cm,blink,excess_over_squint");
    for (int Hz:{30,60,120}) for (int U:{0,1})
    {
        Report Q;
        Q.Run(G,Rig[U],Hz,U);
        assert(Q.Contacts>0);
        std::printf("%d,%d,%d,%.5f,%.5f,%.6f,%.4f,%d,%.4f,%.4f,%.4f,%.4f\n",Hz,U,Q.Contacts,Q.Slide/Q.Contacts,
            Q.Peak,Q.Start,Q.Ground,Q.Braced,U ? Q.Cuff:0.,Q.Far,Q.Blink,Q.Relax);
        std::fflush(stdout);
        if (argc==4) continue;
        assert(Q.Ground>=-.16 && Q.Ground<=1. && Q.Start<.001);
        assert(Q.Slide/Q.Contacts<(U ? 1.24:1.70) && Q.Peak<11.);
        if (U) assert(Q.Braced>=Hz && Q.Cuff>5.6 && Q.Far<6.2 && Q.Blink>.98 && Q.Relax<.1);
    }
}
