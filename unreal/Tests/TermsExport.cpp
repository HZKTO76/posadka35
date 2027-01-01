// №92. Выбор 1 или 2 после разговора. Секунды от начала прохода вдоль отбойника.
#include "StarletCast.h"
#include "DeskReview.h"
#include "PosadkaClashParts.h"
#include "PosadkaTermsStage.h"
#include "PosadkaTermsProps.h"
#include "PosadkaCaptain.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    namespace C=PosadkaClash;
    using namespace StarletReview;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>2 || !std::isfinite(T) || T>90.) return 2;
    const auto PlanData=DeskReview::Path(1);
    auto Book=DeskReview::Book(1);
    assert(Book.Record(PlanData.Pick,true));Book.Answered=PlanData.Matched;
    S::Night N;N.Number=92;N.Now=S::Step::Bed;
    auto& V=N.Clash;
    V.Begin(Book,false);
    if (T<0.)
    {
        for (int I=0;I<C::Patrol;++I)
            Prop(C::Part(I),Out/("van"+std::to_string(I)+".p35"));
        std::ofstream Assets(Out/"vehicles.txt");
        Assets<<C::Road::X<<" "<<std::fixed<<C::Road::Y<<" "<<C::Road::Yaw<<"\n";
        for (const char* Name:C::Assets) Assets<<Name<<"\n";
        Prop(PosadkaTerms::Props::Pistol(),Out/"pistol.p35");
        Prop(PosadkaTerms::Props::Rail(),Out/"rail.p35");
        Prop(PosadkaCaptain::Hat(),Out/"hat.p35");
        Prop(PosadkaCaptain::Jacket(),Out/"jacket.p35");
        return 0;
    }
    while (V.Game.Now!=C::Phase::Done || V.T<1.8)
    {
        assert(V.Clock<24.);
        const bool Switch=V.Transfer() && V.T>=2.88;
        V.Advance(1./120.,V.Game.Window() && V.Game.T>V.Game.Start()+.11);
        if (Switch) V.Switch(true);
    }
    namespace L=PosadkaTerms;
    auto& Q=N.Terms;
    Q.Begin(V,Book);
    for (int I=0;I<std::lround(T*120.);++I)
        Q.Advance(1./120.,Q.T>=1.1 ? (Q.Asked ? Plan:3):0,Q.T>=.7);
    const auto Lens=L::Camera(Q);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I=0;I<C::Count;++I)
    {
        const auto P=C::Position(V,I);
        std::printf("%f %f %f %f %f %f %d\n",P.X,P.Y,P.Z,P.Yaw,P.Pitch,P.Roll,int(C::Visible(V,I)));
    }
    std::printf("%f\n",V.DoorAngle());
    Cast Actors(argv[1],argv[2]);
    PosadkaRig::Model Cop;
    Load(Cop,fs::path(argv[1])/"runtime/hero.rig");
    assert(PosadkaCaptain::Fit(Cop));
    std::ofstream Colors(Out/"tint.bin",std::ios::binary);
    for (const auto& Layer:Cop.Parts) for (const auto& Vertex:Layer.Rest)
        Colors.write(reinterpret_cast<const char*>(&Vertex.Color[0]),4);
    for (int I=0;I<3;++I)
    {
        const auto P=L::Where(Q,I);
        std::printf("%f %f %f %f\n",P.X,P.Y,P.Z,P.Yaw);
        auto& Rig=I==2 ? Cop:I ? Actors.Pilot:Actors.Writer;
        Bones B{};
        const auto F=L::Face(Q,I);
        const auto Closed=F.Lids(L::Pose(Q,I,Actors.Gait,Rig,B.data()));
        if (I==2) for (int Bone:{4,2})
        {
            const auto A=PosadkaFirst::Get(B.data(),Bone);
            for (const auto& D:{A.Rotate({0,0,1}).UE(),A.Rotate({-1,0,0}).UE(),
                                A.Rotate({0,1,0}).UE(),A.Point({0,0,0}).UE(100)})
                std::printf("%f %f %f ",D.X,D.Y,D.Z);
            std::printf("\n");
        }
        WardSkin(Out/(I==2 ? "captain.bin":I ? "utug.bin":"hero.bin"),Rig,B,F,Closed,I==1,false);
    }
    const auto H=L::Grip(Q);
    std::printf("%f %f %f %f %f 0 %d\n",H.X,H.Y,H.Z,H.Yaw,L::Tilt(Q),int(Q.Clock>=4.74));
    for (const auto& Light:L::Lights(Q))
        std::printf("%f %f %f %f %f %f %f\n",Light.P.X,Light.P.Y,Light.P.Z,Light.R,Light.G,Light.B,Light.Power);
    std::printf("%d %f %d %d\n",int(Q.Now),Q.T,int(Q.Current()),Q.Speaker());
}
