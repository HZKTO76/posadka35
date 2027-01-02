// №37. Серия кадров из реальных фаз. Поток P35M/WALK, только два героя.
// Для этого прогона выбран ролик с записью шумов, номер 3 в монтаже.
#include "StarletCast.h"
#include "WarmReview.h"
#include "WarmSuit.h"
#include "PosadkaWarmSet.h"
#include "PosadkaWarmProps.h"
#include <iostream>

namespace
{
namespace W=PosadkaWarm;
namespace S=PosadkaStarlet;
using P=W::Phase;
void Piece(int I)
{
    auto M=I ? std::move(W::Props::Objects().at(I-1)):W::Set::Stage();
    const uint32_t H[]={0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36 && sizeof(M.Indices[0])==4);
    std::cout.write(reinterpret_cast<const char*>(H),sizeof(H));
    std::cout.write(reinterpret_cast<const char*>(M.Vertices.data()),H[4]*36);
    std::cout.write(reinterpret_cast<const char*>(M.Indices.data()),H[5]*4);
}
void Sample(const S::Night& N,const StarletReview::Cast& Actors,int Tick)
{
    const auto XYZ=[](const auto& A){std::cout<<A.X<<' '<<A.Y<<' '<<A.Z<<' ';};
    const auto Lens=S::Camera(N);
    std::cout<<Tick<<' '<<Lens.Cut<<' ';
    XYZ(Lens.Eye);XYZ(Lens.Target);
    std::cout<<Lens.Fov<<' ';
    for (int I=0;I<W::Total;++I)
    {
        const auto A=S::Position(N,I);
        XYZ(A.P);std::cout<<A.Yaw<<' '<<A.Pitch<<' '<<S::Visible(N,I)<<' ';
    }
    int J=0;
    for (const auto& L:S::Lights(N))
    {
        XYZ(S::LightPosition(N,J));std::cout<<L.R<<' '<<L.G<<' '<<L.B<<' '<<S::Output(N,J++)<<' ';
    }
    for (auto Mark:{S::Writer(N),S::Partner(N)}) {XYZ(Mark);std::cout<<Mark.Yaw<<' ';}
    std::cout<<'\n';
    for (bool Friend:{false,true})
    {
        const auto& Rig=Friend ? Actors.Pilot:Actors.Writer;
        StarletReview::Bones B{};
        const auto Cue=W::Face(N.Warm,Friend);
        const float Closed=W::Pose(N.Warm,Friend,Actors.Gait,Rig,B.data());
        if (Friend && N.Warm.Now==P::Watch)
        {
            const PosadkaSteeringGrip::Grip Hold(B.data(),0.f);
            WardStream(std::cout,Rig,B,Cue,Cue.Lids(Closed),true,false,
                [&](const auto& V,auto& At,auto& Normal){Hold.Apply(V,At,&Normal);});
        }
        else WardStream(std::cout,Rig,B,Cue,Cue.Lids(Closed),Friend,false);
    }
}
}
int main(int argc,char** argv)
{
    if (argc<4) return 2;
    auto N=WarmReview::Start(1);
    const std::string_view Mode(argv[3]);
    if (Mode=="--count") {std::cout<<W::Total;return 0;}
    if (Mode=="--lamps") {std::cout<<S::Lights(N).size();return 0;}
    if (Mode=="--piece" && argc==5) {Piece(std::stoi(argv[4]));return !std::cout;}
    const bool Keys=Mode=="--keys";
    const bool Clip=Mode=="--watch";
    if ((!Clip && !Keys && Mode!="--shots") || (argc!=5 && argc!=7) || std::string_view(argv[argc-1])!="--mesh") return 2;
    StarletReview::Cast Actors(argv[1],argv[2]);
    if (argc==7) WarmSuit(Actors.Pilot,argv[4],argv[5]);
    auto& V=N.Warm;
    // Номера кадров от начала каждой фазы, при 120 Гц.
    constexpr int Still[]={0,0,0,0,0,0,0,0,0,0,191,290,194,153,50,94,0,195,339};
    int Count=0;
    std::cout.precision(10);
    for (int I=0;I<120*41 && V.Now!=P::Wait;++I)
    {
        const int K=int(std::lround(V.T*120.));
        if (Keys && V.Now==P::Call && K>=200 && K%8==0)
        {
            Sample(N,Actors,K);
            ++Count;
        }
        else if (!Keys && V.Filming() && (Clip ? (V.Now==P::Watch && K%8==0):
            K==Still[int(V.Now)] || (V.Now==P::Call && K==232) || (V.Now==P::Unbox && K==386)))
        {
            Sample(N,Actors,Clip ? K:Count);
            ++Count;
        }
        V.Advance(1./120.,V.Now==P::Edit && K>=120 ? 3:0,V.Now==P::Choose);
        N.T=V.T;N.Clock=V.Clock;
    }
    assert(V.Now==P::Wait && Count==(Keys ? 23:Clip ? 69:11));
    return !std::cout;
}
