// №37. Одна и та же посадка весь план 137. Реальная сетка вставки включает
// шов и спицы. Для сравнения с 0508085 поставить старый PosadkaWarmInterior.h
// первым в путях поиска, добавить -DP35_WATCH_BASELINE.
#include "PosadkaWarmInterior.h"
#include "PosadkaWarmStage.h"
#include "WarmSuit.h"
#define P35_HALT_PAPER_LIBRARY
#include "HaltPaperHands.cpp"
namespace
{
using PosadkaRig::Vertex;
using Rim=PosadkaSteeringGrip::Grip;
namespace W=PosadkaWarm;
// Разделение пальцев по исходной сетке, как в SteeringGrip.cpp.
int Digit(const Vertex& V)
{
    const int K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
    const int Offset=V.P.X>0.f ? 0:6;
    if (K==23 || K==24) return Offset;
    if (K!=7 && K!=8 && K!=11 && K!=12 && K!=21 && K!=22) return -1;
    if (V.P.Y>.736f) return Offset+5;
    const float Z=100*V.P.Z,D=73-100*V.P.Y;
    return Offset+(Z>2.45f+.12f*D ? 1:Z>.25f-.16f*D ? 2:Z>-2.425f-.27f*D ? 3:4);
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==5);
    PosadkaGait::Library G;
    PosadkaRig::Model Pilot;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(Pilot));
    if (argc==5) WarmSuit(Pilot,argv[3],argv[4]);
    const auto& Body=Pilot.Parts[PosadkaRig::Body];
    auto M=W::Props::WatchInterior();
    Tree Set,Hands[2];
    for (auto& V:M.Vertices) Set.Points.push_back({V.Position[0],V.Position[1],V.Position[2]});
    for (size_t I=0;I<M.Indices.size();I+=3)
        Set.Faces.push_back({int(M.Indices[I]),int(M.Indices[I+1]),int(M.Indices[I+2])});
    Set.Refit();
    for (auto& Q:Hands) Q.Points.resize(Body.Rest.size());
    for (size_t I=0;I<Body.Index.size();I+=3)
    {
        std::array<int,3> F{int(Body.Index[I]),int(Body.Index[I+1]),int(Body.Index[I+2])};
        int Side=-1;
        for (int J:F) if (Digit(Body.Rest[J])>=0) Side=Digit(Body.Rest[J])/6;
        if (Side>=0) Hands[Side].Faces.push_back(F);
    }
    W::Take V;
    V.Cut(W::Phase::Watch);
    std::puts("hz,tick,side,thumb_mm,index_mm,middle_mm,ring_mm,little_mm,palm_mm,mesh_mm");
    for (int Hz:{30,60,120}) for (int Tick:{0,3*Hz/2,5*Hz/2,46*Hz/10-1})
    {
        V.T=double(Tick)/Hz;
        float B[27*12]{};
        W::Pose(V,true,G,Pilot,B);
        float Distance[12];
        std::fill_n(Distance,12,100.f);
#ifndef P35_WATCH_BASELINE
        const Rim Hold(B,0.f);
#endif
        PosadkaRig::Skin(Body,B,0,[&](size_t I,Vec P,Vec N,Vec Tangent)
        {
            const auto& R=Body.Rest[I];
            const int K=Digit(R);
#ifndef P35_WATCH_BASELINE
            Hold.Apply(R,P,&N,&Tangent);
#endif
            assert(P.Valid(300.f) && std::abs(N.Size2()-1.f)<.0001f &&
                   std::abs(Tangent.Size2()-1.f)<.0001f && std::abs(N.Dot(Tangent))<.0001f);
            Hands[0].Points[I]=Hands[1].Points[I]=P;
            if (K<0) return;
            // Знаковое расстояние до профиля кожи. Независимо от него
            // ниже проверяем треугольники ладони против всего салона.
            const Vec A=P-Rim::Centre;
            const float Radius=std::hypot(A.Y,A.Dot(Rim::Up));
            const float D=std::hypot(A.Dot(Rim::Axis),Radius-Rim::Radius);
#ifdef P35_WATCH_BASELINE
            constexpr float Width=1.61f;
#else
            const float Angle=std::atan2(A.Y,A.Dot(Rim::Up));
            const float Width=1.53f+.105f*Rim::Ramp(std::abs(std::cos(4.f*Angle)),.65f,1.f);
#endif
            Distance[K]=std::min(Distance[K],(D-Width)*10.f);
        });
        for (int Side:{0,1})
        {
            auto& Q=Hands[Side];
            Q.Refit();
            Gap C;
            Q.Compare(Set,C);
            std::printf("%d,%d,%s",Hz,Tick,Side ? "right":"left");
            for (int K=6*Side;K<6*(Side+1);++K)
            {
                std::printf(",%.4f",Distance[K]);
#ifndef P35_WATCH_BASELINE
                assert(Distance[K]>.1f && Distance[K]<2.f);
#endif
            }
            std::printf(",%.4f\n",10.f*std::sqrt(C.D));
#ifndef P35_WATCH_BASELINE
            assert(C.D>.01f*.01f && C.D<.06f*.06f);
#endif
        }
    }
}
