// Mixer close-up. The jaw and the underlying hair share head-local axes.
#include "../Source/Posadka35/PosadkaRescuePose.h"
#include "../Source/Posadka35/PosadkaKasperTongue.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc,char** argv)
{
    using namespace PosadkaStory::Rescue;
    namespace Rig=PosadkaRig;
    assert(argc==2);
    std::ifstream Input(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    Rig::Model Model;
    assert(Model.Load(Bytes.data(),Bytes.size()));
    assert(PosadkaKasper::FitTongue(Model));
    auto& Hair=Model.Parts[Rig::Hair];
    const auto Before=Hair.Index.size();
    const auto Beard=SplitBeard(Hair);
    assert(!Beard.Rest.empty() && !Hair.Rest.empty() && Hair.Index.size()+Beard.Index.size()==Before);
    for (const auto& V:Hair.Rest) assert((Expression{1,-1}.Lift(V,false)==0));
    // Positions change affinely with opening and cheek lift. Only Y
    // changes, so the projected area reaches its minimum at a corner.
    bool Pass=true;
    std::puts("layer,vertices,triangles,worst_projection,max_movement_mm,inverted");
    const auto Check=[&](const Rig::Section& Part,bool Skin,const char* Label)
    {
        float Worst=1,Max=0;
        int Flips=0;
        std::vector<Vec> Moved(Part.Rest.size());
        for (float Jaw:{0.f,1.f}) for (float Relief:{-.07f,.11f})
        {
            const Expression Face{Jaw,Relief};
            for (size_t I=0;I<Moved.size();++I)
            {
                const auto& V=Part.Rest[I];
                const float D=Face.Lift(V,Skin);
                Max=std::max(Max,std::abs(D)*10);
                Moved[I]=V.P*100.f+Vec{0,D,0};
            }
            const auto Area=[](Vec A,Vec B,Vec C){return Cross(B+A*(-1),C+A*(-1));};
            for (size_t K=0;K<Part.Index.size();K+=3)
            {
                const auto A=Part.Index[K],B=Part.Index[K+1],C=Part.Index[K+2];
                const auto N=Area(Part.Rest[A].P*100,Part.Rest[B].P*100,Part.Rest[C].P*100);
                if (N.Size2()==0) continue;
                const float Ratio=N.Dot(Area(Moved[A],Moved[B],Moved[C]))/N.Size2();
                Worst=std::min(Worst,Ratio);
                if (Ratio<=0) ++Flips;
            }
            if (Skin)
            {
                const float Seal=Moved[1621].Y-Moved[2254].Y;
                // The markers sit on opposite surfaces at different depths.
                Pass&=Jaw ? Seal>.29f:std::abs(Seal)<.01f;
            }
        }
        std::printf("%s,%zu,%zu,%.6f,%.3f,%d\n",Label,Part.Rest.size(),Part.Index.size()/3,Worst,Max,Flips);
        Pass&=Max>2 && Max<6 && Flips==0;
    };
    Check(Model.Parts[Rig::Face],true,"face");
    Check(Model.Parts[Rig::Teeth],false,"teeth");
    Check(Beard,false,"beard");
    return !Pass;
}
