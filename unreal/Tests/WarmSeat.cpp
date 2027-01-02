// №37. Полный план 137, реальные треугольники салона и актёра в посадке.
// Единицы сеток — см. Рулевой обод и пальцы отдельно проверяет WarmRim.
#include "PosadkaWarmInterior.h"
#include "PosadkaWarmStage.h"
#include "WarmSuit.h"
#define P35_HALT_PAPER_LIBRARY
#include "HaltPaperHands.cpp"

namespace W=PosadkaWarm;
namespace R=PosadkaRig;
int main(int argc,char** argv)
{
    const bool Measure=argc>3 && std::string_view(argv[argc-1])=="--measure";
    const int Count=argc-int(Measure);
    assert(Count==3 || Count==5);
    PosadkaGait::Library G;
    R::Model Pilot;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(Pilot));
    const int Outfit=Count==5 ? WarmSuit(Pilot,argv[3],argv[4]):0;
    const auto M=W::Props::WatchInterior();
    Tree Set[5],Actor[6];
    // Подушка с полом, спинка, дверь и подголовник. Остальную отделку кладём
    // в ближайшую группу, чтобы учесть и грани на стыке зон.
    for (auto& S:Set)
        for (const auto& P:M.Vertices) S.Points.push_back({P.Position[0],P.Position[1],P.Position[2]});
    for (size_t I=0;I<M.Indices.size();I+=3)
    {
        std::array<int,3> F{int(M.Indices[I]),int(M.Indices[I+1]),int(M.Indices[I+2])};
        const Vec P=(Set[0].Points[F[0]]+Set[0].Points[F[1]]+Set[0].Points[F[2]])*(1.f/3.f);
        const bool Wheel=P.X>20 && std::abs(P.Y)<22 && P.Z>40 && P.Z<87;
        const int K=Wheel ? 4:P.Y< -28 ? 2:P.Z>82 ? 3:P.Z<28 && P.X> -14 ? 0:1;
        Set[K].Faces.push_back(F);
    }
    for (auto& S:Set) if (!S.Faces.empty()) S.Refit();

    const auto Zone=[](const auto& P)
    {
        const int J=P.Joint[std::max_element(P.Weight,P.Weight+4)-P.Weight];
        if ((J>=5 && J<=8)||J==21||J==23) return 1;
        if ((J>=9 && J<=12)||J==22||J==24) return 2;
        if (J>=13 && J<=20) return 3;
        return 0;
    };
    for (int L:{R::Body,R::Face,R::Hair})
    {
        const auto& Part=Pilot.Parts[L];
        for (size_t I=0;I<Part.Index.size();I+=3)
        {
            const int A=L==0 ? Zone(Part.Rest[Part.Index[I]]):L==1 ? 4:5;
            Actor[A].Faces.push_back({int(Part.Index[I]),int(Part.Index[I+1]),int(Part.Index[I+2])});
        }
    }
    auto Mask=Pilot.Parts[R::Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Mask,true);
    std::puts("hz,tick,cushion_mm,back_mm,left_sleeve_mm,right_sleeve_mm,left_door_mm,legs_mm,head_mm,hair_mm,rim_mm");
    for (int Hz:{30,60,120})
    {
        W::Take V;
        V.Cut(W::Phase::Watch);
        for (int Tick=0;Tick<46*Hz/10;++Tick)
        {
            V.T=double(Tick)/Hz;
            float B[27*12]{};
            const auto Cue=W::Face(V,true);
            const auto Closed=Cue.Lids(W::Pose(V,true,G,Pilot,B));
            Cheeks.Apply(Mask,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round,Cue.Downturn);
            const auto Head=PosadkaReunion::Gesture::Get(B,4);
            const PosadkaSteeringGrip::Grip Hold(B,0.f);
            for (int L:{R::Body,R::Face,R::Hair})
            {
                const auto& Part=Pilot.Parts[L];
                auto& A=Actor[L==0 ? 0:L==1 ? 4:5];
                A.Points.resize(Part.Rest.size());
                R::Skin(L==R::Face ? Mask:Part,B,Closed,[&](size_t J,Vec P,Vec N,Vec T)
                {
                    if (L==R::Body) Hold.Apply(Part.Rest[J],P,&N,&T);
                    else
                    {
                        Vec Delta{};
                        PosadkaFace::Brow(Part.Rest[J],Delta,Cue.Brow,true);
                        P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
                    }
                    A.Points[J]=P;
                });
            }
            for (int I:{1,2,3}) Actor[I].Points=Actor[0].Points;
            for (auto& A:Actor) A.Refit();
            float Distance[6][5]{},WheelGap=40.f;
            for (int I=0;I<6;++I) for (int J=0;J<5;++J)
            {
                Gap C;
                C.D=J==4 ? .01f*WheelGap*WheelGap:16.f;
                if (!Set[J].Faces.empty()) Actor[I].Compare(Set[J],C);
                Distance[I][J]=10.f*std::sqrt(C.D);
                if (J==4) WheelGap=std::min(WheelGap,Distance[I][J]);
            }
            std::printf("%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",Hz,Tick,
                Distance[0][0],Distance[0][1],Distance[1][1],Distance[2][1],Distance[1][2],
                Distance[3][0],Distance[4][3],Distance[5][3],WheelGap);
            if (Measure) continue;
            for (auto& Row:Distance) for (int J=0;J<4;++J) assert(Row[J]>.5f);
            assert(WheelGap>.1f && WheelGap<.6f);
            assert(Distance[0][0]<3.f && Distance[0][1]<(Outfit ? 7.f:4.f));
        }
    }
}
