// Сетка, траектории, реальные камеры и свет мастерской на каждом шаге в 1/120 с.
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    namespace L=PosadkaLegacy;
    const fs::path Out=argv[1];
    S::Night N;N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    auto Book=DeskReview::Book(1);
    Book.Choice[26]=Book.Choice[59]=1;
    assert(Book.Record(DeskReview::Choice(1),true) && Book.Record(2,false));
    V.Begin(Book);
    assert(V.Arrive());
    const auto Wait=[&](int Count){while (Count-->0) V.Advance(1./120.,0,false,false);};
    Wait(1440);
    assert(V.Decide(1,false,false));Wait(180);
    assert(V.Decide(0,true,false));Wait(720+1440);
    assert(V.AtLegacy() && V.Cue()==52 && V.WaveEnding==4);
    const int First=X::LegacyBase(V);
    std::puts("piece,vertices,triangles");
    for (int I=0;I<L::Count;++I)
    {
        const auto M=X::Part(I+First,V);
        assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
        for (auto J:M.Indices) assert(J<M.Vertices.size());
        for (const auto& A:M.Vertices)
        {
            for (float F:A.Position) assert(std::isfinite(F));
            assert(std::abs(std::hypot(A.Normal[0],A.Normal[1],A.Normal[2])-1.)<.002);
        }
        std::printf("%d,%zu,%zu\n",I,M.Vertices.size(),M.Indices.size()/3);
        Prop(M,Out/("part"+std::to_string(I)+".p35"));
    }
    std::ofstream F(Out/"take.txt");
    F.precision(12);
    for (int Tick=0;Tick<=720;++Tick)
    {
        if (Tick) Wait(1);
        N.Clock=V.Clock;N.T=V.T;
        assert(V.AtLegacy() && !S::ShowPartner(N) && !S::ShowWriter(N));
        const auto C=S::Camera(N);
        F<<C.Eye.X<<' '<<C.Eye.Y<<' '<<C.Eye.Z<<' '<<C.Target.X<<' '<<C.Target.Y<<' '<<C.Target.Z<<' '<<C.Fov<<' '<<C.Cut<<'\n';
        for (int I=First;I<X::Pieces(V);++I)
        {
            assert(S::Visible(N,I));
            const auto P=S::Position(N,I);
            F<<P.P.X<<' '<<P.P.Y<<' '<<P.P.Z<<' '<<P.Yaw<<' '<<P.Pitch<<' '<<P.Roll<<'\n';
        }
        for (int I=0;I<PosadkaSpare::CarParts;++I)
        {
            const auto M=PosadkaTwoYears::Car(I);
            F<<M.X<<' '<<M.Y<<' '<<M.Z+L::Offset(V.LegacyTime(),I)<<' '<<M.Yaw<<'\n';
        }
        for (int I=X::DawnLight;I<int(S::Lights(N).size());++I)
        {
            const auto A=S::Lights(N)[I];
            const auto M=S::LightPosition(N,I);
            F<<M.X<<' '<<M.Y<<' '<<M.Z<<' '<<A.R<<' '<<A.G<<' '<<A.B<<' '<<S::Output(N,I)<<'\n';
        }
    }
    assert(V.Now==X::Phase::LastFrame && F.good());
}
