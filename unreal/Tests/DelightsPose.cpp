// c++ -std=c++20 -O2 -UNDEBUG Tests/DelightsPose.cpp -o DelightsPose
// ./DelightsPose Content/PosadkaData UTUG [OUT] > delights-pose.csv
#include "DelightsReview.h"
#include "../Source/Posadka35/PosadkaStarletStage.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "WardExport.h"
#include <cstdio>
#include <iterator>
namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
namespace fs=std::filesystem;
namespace D=PosadkaDelights;
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
using Skeleton=std::array<Joint,25>;
std::vector<uint8_t> Read(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    assert(In);
    return {std::istreambuf_iterator<char>(In),{}};
}
int JointOf(const Vertex& V)
{
    return V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
}
struct Shot
{
    float Touch,X,Y;
    PosadkaFirst::Shot Camera;
    PosadkaFace::Cue Face{};
};
Shot Stage(const PosadkaStarlet::Night& N)
{
    const auto Grip=D::Hand(N.Show);
    const auto Envelope=D::Prop(N.Show,D::Envelope);
    assert(Envelope.P.X==Grip.X && Envelope.P.Y==Grip.Y && Envelope.P.Z==104.);
    const auto Mark=PosadkaStarlet::Partner(N);
    assert(Mark.X==0.f && Mark.Y==0.f && Mark.Z==0.f && Mark.Yaw==0.f);
    return {float(Grip.Touch),float(Grip.X),float(Grip.Y),D::Camera(N.Show),D::Face(N.Show)};
}
struct Frame
{
    Bones B{};
    float Blink=0;
};
struct Limits
{
    float Min=1.e6f,Max=-1.e6f;
    void Sample(float V)
    {
        assert(std::isfinite(V));
        Min=std::min(Min,V);
        Max=std::max(Max,V);
    }
};
struct Measures
{
    int Hits=0,Matched=0;
    float JointError=0,Miss=0,PadSpeed=0,TurnSpeed=0;
    Limits Clothing,Envelope,Shoes,Lids,Edge,Occlusion;
    std::vector<Vec> Skin;
    Vec Last{};
    Bones Previous{};

    void Check(const Model& Hero,const Skeleton& Bind,const Shot& V,const Frame& A,int I,int Hz)
    {
        const auto& B=A.B;
        Lids.Sample(V.Face.Lids(A.Blink));
        for (int K=0;K<27;++K)
        {
            const auto Current=Get(B.data(),K);
            const auto Basis=Axes::Read(Current);
            for (const auto D:{Basis.X,Basis.Y,Basis.Z})
                assert(std::abs(D.Size2()-1)<.000025f);
            assert(Cross(Basis.X,Basis.Y).Dot(Basis.Z)>.99998f);
            if (K==0 || K>=25) continue;
            const auto [Parent,Rest]=Bind[K];
            const auto Gap=Current.Point(Rest)+Get(B.data(),Parent).Point(Rest)*(-1);
            JointError=std::max(JointError,std::sqrt(Gap.Size2()));
            if (I && (K==9 || K==10 || K==11))
            {
                const auto Prior=Axes::Read(Get(Previous.data(),K));
                const float R=Basis.X.Dot(Prior.X)+Basis.Y.Dot(Prior.Y)+Basis.Z.Dot(Prior.Z);
                TurnSpeed=std::max(TurnSpeed,Hz*std::acos(std::clamp(.5f*(R-1),-1.f,1.f)));
            }
        }
        Previous=B;
        float Floor=1000,Low=1000;
        Vec Pad{};
        bool Found=false;
        const auto& Suit=Hero.Parts[Body];
        Skin.clear();
        for (const auto& P:Suit.Rest)
        {
            const auto Q=Bone(B.data(),P).Point(P.P).UE(100);
            assert(Q.Valid(210) && std::abs(Q.Y)<70.f && Q.X<108.f);
            Skin.push_back(Q);
            Floor=std::min(Floor,Q.Z);
            const auto J=JointOf(P);
            if (J==22 && std::abs(P.P.X+.13525f)<1.e-6f && std::abs(P.P.Y-.645f)<1.e-6f &&
                std::abs(P.P.Z-.051375f)<1.e-6f)
            {
                assert(P.Weight[0]==255);
                Found=true;
                Pad=Q;
            }
            // Передняя грань X=40, столешница Z=104, конверт Z=105.
            if (Q.X<40) continue;
            Low=std::min(Low,Q.Z);
            if (J!=11 && J!=12 && J!=22 && J!=24) Clothing.Sample(Q.Z-104.f);
            assert(Q.Z>104.99f);
        }
        // Дополнительно пересекаем рёбра треугольников с плоскостью X=40.
        // Одна вершина может лежать перед стойкой, другая уже над ней.
        if (Low<1000)
        {
            for (size_t K=0;K<Suit.Index.size();K+=3)
            {
                const auto A0=Skin[Suit.Index[K]],A1=Skin[Suit.Index[K+1]],A2=Skin[Suit.Index[K+2]];
                if (std::max({A0.X,A1.X,A2.X})<40) continue;
                const auto Cut=[&](Vec L,Vec R)
                {
                    if ((L.X<40)==(R.X<40)) return;
                    const float Z=L.Z+(R.Z-L.Z)*((40.f-L.X)/(R.X-L.X));
                    Edge.Sample(Z-104.f);
                    assert(Z>=104.f);
                };
                Cut(A0,A1);Cut(A1,A2);Cut(A2,A0);
            }
        }
        assert(Found);
        Shoes.Sample(Floor);
        if (I) PadSpeed=std::max(PadSpeed,Hz*.01f*std::sqrt((Pad+Last*(-1)).Size2()));
        Last=Pad;
        if (V.Touch==1)
        {
            Envelope.Sample(Low-105.f);
            Miss=std::max(Miss,std::sqrt((Pad+Vec{-V.X,-V.Y,-105}).Size2()));
            ++Hits;
            // Во время повтора камера уже показывает пульт и сцену.
            if (V.Camera.Cut!=56 && V.Camera.Cut!=57) return;
            const auto Point=V.Camera.Eye;
            const Vec Eye{float(Point.X),float(Point.Y),float(Point.Z)};
            const auto Ray=Eye+Pad*(-1);
            const auto Range=std::sqrt(Ray.Size2());
            const auto Sight=Ray.Unit();
            const auto PointAt=V.Camera.Target;
            const Vec Aim{float(PointAt.X),float(PointAt.Y),float(PointAt.Z)};
            const Vec F=(Aim+Eye*(-1)).Unit(),Right=Cross(F,{0,0,1}).Unit(),Up=Cross(Right,F);
            const float Half=F.Dot(Sight*(-1))*std::tan(float(V.Camera.Fov)*.00872664626f);
            assert(std::abs(Right.Dot(Sight))<.92f*Half && std::abs(Up.Dot(Sight))*2.39f<.92f*Half);
            // На крупном плане подушечка лежит под поверхностью кожи.
            // Находим самое дальнее от бумаги пересечение луча до камеры.
            float Overlap=0;
            for (size_t K=0;K<Suit.Index.size();K+=3)
            {
                const auto A0=Skin[Suit.Index[K]],A1=Skin[Suit.Index[K+1]],A2=Skin[Suit.Index[K+2]];
                const auto U=A1+A0*(-1),W=A2+A0*(-1),L=Pad+A0*(-1);
                const auto H=Cross(Sight,W),R=Cross(L,U);
                const float Den=H.Dot(U);
                if (std::abs(Den)<1.e-6f) continue;
                const float P=H.Dot(L)/Den,Q=R.Dot(Sight)/Den;
                if (P<0 || Q<0 || P+Q>1) continue;
                const float Along=R.Dot(W)/Den;
                if (Along<Range) Overlap=std::max(Overlap,Along);
            }
            Occlusion.Sample(Overlap);
        }
    }
};
}
int main(int argc,char** argv)
{
    if (argc<3 || argc>4) return 2;
    const auto Keys=Read(fs::path(argv[1])/"runtime/hero.gait");
    const auto Data=Read(fs::path(argv[2])/"runtime/utug.rig");
    PosadkaGait::Library Gait;
    Model Hero;
    assert(Gait.Load(Keys.data(),Keys.size()) && Hero.Load(Data.data(),Data.size()));
    assert(PosadkaUtug::IsWitness(Hero) && PosadkaOral::Fit(Hero,true));
    Skeleton Bind{};
    std::memcpy(Bind.data(),Keys.data()+32,sizeof(Bind));
    std::puts("hz,branch,frames,matched,held,joint_error_m,pad_error_cm,min_z_delta_cm,max_z_delta_cm,cuff_cm,edge_cm,sole_cm,pad_m_s,arm_rad_s,cover_cm");
    // Отдельно проверяем повторный запуск прямо из выбора у стойки.
    for (int Branch:{1,2,3,0})
    {
        const bool Replay=Branch==0;
        const int Seconds=Replay ? 2:DelightsReview::Ticks/120;
        std::vector<Frame> Base;
        for (int Hz:{30,60,120})
        {
            Measures M;
            auto N=Replay ? DelightsReview::At(1,18*120):DelightsReview::Start(Branch);
            for (int I=0;I<=Seconds*Hz;++I)
            {
                const auto V=Stage(N);
                if (Replay)
                {
                    assert(I ? N.Show.Now==D::Phase::Show && N.Show.Replay : N.Show.Now==D::Phase::Choose);
                    if (I==0) assert(V.Touch==1 && V.X==44 && V.Y==25);
                    if (I==Seconds*Hz) assert(V.Touch==0 && V.X==55 && V.Y==10);
                }
                Frame A;
                A.Blink=PosadkaStarlet::Pose(N,true,Gait,Hero,A.B.data());
                M.Check(Hero,Bind,V,A,I,Hz);
                if (I%(Hz/30)==0)
                {
                    if (Hz==30) Base.push_back(A);
                    const auto& Ref=Base.at(M.Matched++);
                    assert(A.B==Ref.B && A.Blink==Ref.Blink);
                }
                if (argc==4 && Hz==30 && Branch==1 && (I==17*Hz || I==18*Hz || I==20*Hz+3))
                {
                    fs::create_directories(argv[3]);
                    const auto Name=I==17*Hz ? "touch.bin":I==18*Hz ? "take.bin":"return.bin";
                    WardSkin(fs::path(argv[3])/Name,Hero,A.B,V.Face,V.Face.Lids(A.Blink),true,false);
                }
                if (Replay)
                {
                    N.Show.Advance(1./Hz,{I==0,0});
                    N.T=N.Show.T;
                    N.Clock=N.Show.Clock;
                }
                else DelightsReview::Next(N,I*(120/Hz),Hz,Branch);
            }
            assert(Replay || (N.Show.Review() && N.Show.Choice==Branch));
            std::printf("%d,%d,%d,%d,%d,%.8f,%.6f,%.6f,%.6f,%.3f,%.3f,%.5f,%.4f,%.4f,%.4f\n",Hz,Branch,Seconds*Hz+1,
                M.Matched,M.Hits,M.JointError,M.Miss,M.Envelope.Min,M.Envelope.Max,M.Clothing.Min,M.Edge.Min,M.Shoes.Min,M.PadSpeed,M.TurnSpeed,M.Occlusion.Max);
            assert(M.Hits>(Replay ? .80:3.)*Hz && M.Matched==30*Seconds+1);
            assert(M.JointError<.000005f && M.Miss<.001f);
            assert(M.Envelope.Min>-.01f && M.Envelope.Max<.01f && M.Clothing.Min>7.f && M.Edge.Min>0);
            assert(M.Shoes.Min>-.01f && M.Shoes.Max<.01f && M.Lids.Min>=0 && M.Lids.Max<=1);
            assert(M.TurnSpeed<10 && M.PadSpeed<2.6f && M.Occlusion.Max<1.5f);
        }
    }
}
