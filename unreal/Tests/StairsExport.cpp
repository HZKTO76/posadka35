// Контроль трёх версий финального плана у башни с реальными P35H.
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "PosadkaCaptain.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    namespace C=PosadkaStairs::Officer;
    using P=X::Phase;
    const fs::path Out=argv[3];
    const int Pick=std::atoi(argv[4]),FrameId=std::atoi(argv[5]);
    if (Pick<1 || Pick>3 || FrameId>(Pick==1 ? 1079:1080)) return 2;
    constexpr int Parts[]{X::Outside,X::Outside+1,X::Outside+2,X::HardDisk,X::Weapons,X::Weapons+1,X::Weapons+2};
    if (FrameId<0)
    {
        for (int I=0;I<int(std::size(Parts));++I)
            Prop(X::Part(Parts[I],true),Out/("piece"+std::to_string(I)+".p35"));
        Prop(PosadkaCaptain::Hat(),Out/"hat.p35");
        Prop(PosadkaCaptain::Jacket(),Out/"jacket.p35");
        return 0;
    }
    S::Night N;N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    auto B=DeskReview::Book(1);
    assert(B.Record(DeskReview::Path(1).Pick,true) && B.Record(1,false));
    V.Begin(B);
    assert(V.AtTower() && V.Arrive());
    const auto Step=[&](int Count)
    {
        for (int I=0;I<Count;++I) V.Advance(1./120.,0,false,false);
    };
    Step(12*120);
    assert(V.Now==P::Select && V.Decide(Pick,false,false));
    Step(180);
    assert(V.Decide(0,true,false));Step(720);
    assert(V.Now==P::Stairs && V.Cue()==23+Pick);Step(FrameId);
    assert(V.AtStairs());
    N.Clock=V.Clock;N.T=V.T;
    const auto Lens=S::Camera(N);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I:Parts)
    {
        const auto M=S::Position(N,I);
        std::printf("%f %f %f %f %f %f %d\n",M.P.X,M.P.Y,M.P.Z,M.Yaw,M.Pitch,M.Roll,int(S::Visible(N,I)));
    }
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);Actors.Place(N,true,Out);
    for (auto M:{S::Writer(N),S::Partner(N),C::Where(V)})
        std::printf("%f %f %f %f\n",M.X,M.Y,M.Z,M.Yaw);
    PosadkaRig::Model Cop;
    Load(Cop,fs::path(argv[1])/"runtime/hero.rig");
    assert(PosadkaCaptain::Fit(Cop));
    std::ofstream Colors(Out/"tint.bin",std::ios::binary);
    for (const auto& Layer:Cop.Parts) for (const auto& Vertex:Layer.Rest)
        Colors.write(reinterpret_cast<const char*>(&Vertex.Color[0]),4);
    Bones Mat{};
    const auto F=C::Face(V);
    const auto Eyes=F.Lids(C::Pose(V,Actors.Gait,Cop,Mat.data()));
    WardSkin(Out/"captain.bin",Cop,Mat,F,Eyes,false,false);
    for (int Bone:{4,2})
    {
        const auto A=PosadkaFirst::Get(Mat.data(),Bone);
        for (const auto& D:{A.Rotate({0,0,1}).UE(),A.Rotate({-1,0,0}).UE(),
                            A.Rotate({0,1,0}).UE(),A.Point({0,0,0}).UE(100)})
            std::printf("%f %f %f ",D.X,D.Y,D.Z);
        std::printf("\n");
    }
    for (int I=X::FinalLight;I<int(S::Lights(N).size());++I)
    {
        const auto L=S::Lights(N)[I];
        const auto M=S::LightPosition(N,I);
        std::printf("%f %f %f %f %f %f %f\n",M.X,M.Y,M.Z,L.R,L.G,L.B,S::Output(N,I));
    }
}
