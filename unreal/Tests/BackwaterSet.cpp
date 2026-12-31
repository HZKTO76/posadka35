// №74. Штурвал, ремни, скорость кистей, приборы, кадр и реакция на удар на исходном P35H.
#include "../Source/Posadka35/PosadkaBackwaterSet.h"
#include "../Source/Posadka35/PosadkaBackwaterStage.h"
#include "StarletCast.h"
#include "BackwaterReview.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        if (!std::isfinite(X+Y+Z+A+B+C) || std::abs(A*A+B*B+C*C-1.)>=1.e-4) std::fprintf(stderr,"bad %s xyz(%g %g %g) n(%g %g %g)\n",Name,X,Y,Z,A,B,C);
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
        X0=std::min(X0,double(X));X1=std::max(X1,double(X));
        Y0=std::min(Y0,double(Y));Y1=std::max(Y1,double(Y));
        Z0=std::min(Z0,double(Z));Z1=std::max(Z1,double(Z));
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),N=Cross(Minus(At(M,I+1),A),Minus(At(M,I+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            D+=Dot(N,{X,Y,Z});
        }
        if (!(D<0. && Dot(N,N)>1.e-15)) std::fprintf(stderr,"bad %s xyz(%g %g %g) d(%g) area(%g)\n",Name,A.X,A.Y,A.Z,D,Dot(N,N));
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);

    std::fprintf(stderr,"%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}

// Границы кадра 2.39:1 в долях половины ширины и высоты.
double Frame(const PosadkaFirst::Shot& C,Point P)
{
    const Point Eye{C.Eye.X,C.Eye.Y,C.Eye.Z};
    const auto Forward=Unit(Minus({C.Target.X,C.Target.Y,C.Target.Z},Eye));
    const auto Right=Unit({-Forward.Y,Forward.X,0.});
    const auto Up=Cross(Forward,Right);
    const auto D=Minus(P,Eye);
    const double Depth=Dot(D,Forward);
    assert(Depth>10.);
    return std::max(std::abs(Dot(D,Right)),2.39*std::abs(Dot(D,Up)))/(Depth*std::tan(C.Fov*Pi/360.));
}


// Проверка прямой видимости между объективом и точкой на светодиоде.
// Локальные координаты одного слоя, пересечение отрезка с треугольником.
bool Occluded(const Mesh& M,Point Eye,Point Target)
{
    const auto D=Minus(Target,Eye);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),B=Minus(At(M,I+1),A),C=Minus(At(M,I+2),A);
        const auto P=Cross(D,C);
        const double Det=Dot(B,P);
        if (std::abs(Det)<1.e-12) continue;
        const auto E=Minus(Eye,A);
        const double U=Dot(E,P)/Det;
        if (U<0. || U>1.) continue;
        const auto Q=Cross(E,B);
        const double V=Dot(D,Q)/Det;
        if (V<0. || U+V>1.) continue;
        const double T=Dot(C,Q)/Det;
        if (T>0. && T<1.) return true;
    }
    return false;
}

void SignalChecks(const Mesh& M,int I)
{
    namespace X=PosadkaBackwater;
    for (auto T:{5.47,15.95,21.12})
    {
        const auto V=BackwaterReview::At(1,T).Backwater;
        if (!X::Visible(V,I)) continue;
        const auto P=X::Place(V,I);
        const auto Shot=X::Camera(V);
        auto Local=[&](X::Site Q)
        {
            const double Yaw=X::Turn(V,I)*Pi/180.,Pitch=X::Pitch(V,I)*Pi/180.;
            const double X=(Q.X-P.X)*std::cos(Yaw)+(Q.Y-P.Y)*std::sin(Yaw);
            const double Y=(Q.Y-P.Y)*std::cos(Yaw)-(Q.X-P.X)*std::sin(Yaw);
            return Point{X*std::cos(Pitch)+(Q.Z-P.Z)*std::sin(Pitch),Y,(Q.Z-P.Z)*std::cos(Pitch)-X*std::sin(Pitch)};
        };
        const auto A=T<6. ? X::Site{60.49,32.,90.}:T>20. ? X::Site{26.,-4.,76.41}:X::Site{60.,0.,92.};
        assert(!Occluded(M,Local(Shot.Eye),Local(A)));
    }
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaBackwater;
    using PosadkaRig::Vec;
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,plan,utug,poses,talking,pressed,grip_gap_cm,belt_gap_cm,wrist_m_s,eyes_low_cm,eyes_frame,details_frame,head_ray_cm");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        constexpr bool Friend=true;
        const auto& Rig=R.Pilot;
        auto Hand=Rig.Parts[PosadkaRig::Body].Rest;
        std::erase_if(Hand,[](const auto& U){return U.P.Y<.56f || U.P.Y>.75f || std::abs(U.P.X)<.09f;});
        auto N=BackwaterReview::Start(Plan);
        int Spoken=0,Held=0;
        double Neck=200.,Gap=0.,Belt=0.,Rate=0.,Low=200.,Eyes=0.,Details=0.;
        Vec Last[2]{};
        PosadkaFirst::Shot Previous{};
        for (int I=0;I<BackwaterReview::Length*Hz;++I)
        {
            const auto& V=N.Backwater;
            const auto A=StarletReview::S::Partner(N);
            const auto Cue=StarletReview::S::Face(N,Friend);
            const auto Shot=StarletReview::S::Camera(N);
            const int K=Shot.Cut;
            if (I && K==Previous.Cut)
                assert(std::hypot(Previous.Eye.X-Shot.Eye.X,Previous.Eye.Y-Shot.Eye.Y,Previous.Eye.Z-Shot.Eye.Z)*Hz<270.);
            Previous=Shot;
            auto Measure=[&](Point Q){Details=std::max(Details,Frame(Shot,Q));};
            if (K==634) Measure({61.,32.,90.});
            if (K==639) for (double D:{-6.,6.}) Measure({61.,0.,92.+D});
            if (K==641) Measure({26.,-4.,76.41});
            StarletReview::Bones B{};
            const float Lids=Cue.Lids(StarletReview::S::Pose(N,Friend,R.Gait,Rig,B.data()));
            assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
            for (float F:B) assert(std::isfinite(F));
            if (Cue.Jaw>.01f) {assert(X::Speaking(V));++Spoken;}
            if (V.Now==X::Phase::Splash && V.T>.85 && V.T<1.4) assert(Lids>.95f);
            assert(Cue.Smile==0.f);
            const auto Head=Get(B.data(),4);
            // Линия от объектива к центру предметной съёмки не проходит
            // через голову. Центр черепа смещён от глаз назад на 8 см.
            if (K==634 || (K>=635 && K<=641))
            {
                const auto P=Head.Point(Rig.Centers[0]).UE(100);
                const Point Origin{Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z};
                const auto Axis=Minus({Shot.Target.X,Shot.Target.Y,Shot.Target.Z},Origin);
                const auto Relative=Minus({P.X-8.,P.Y,P.Z+3.},Origin);
                const double U=std::clamp(Dot(Axis,Relative)/Dot(Axis,Axis),0.,1.);
                const Point Q{Relative.X-Axis.X*U,Relative.Y-Axis.Y*U,Relative.Z-Axis.Z*U};
                Neck=std::min(Neck,std::sqrt(Dot(Q,Q)));
            }
            if (K==633 || K>=644)
                for (auto Q:Rig.Centers)
                {
                    const auto P=Head.Point(Q).UE(100);
                    Low=std::min(Low,double(P.Z));
                    Eyes=std::max(Eyes,Frame(Shot,{P.X+A.X,P.Y+A.Y,P.Z+A.Z}));
                }
            for (int J:{0,1})
            {
                const float Side=J ? -.1803f:.1803f;
                const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                const auto Elbow=Get(B.data(),6+4*J).Point({Side,1.093f,-.005f});
                const auto Wrist=Get(B.data(),7+4*J).Point({Side,.838f,-.005f});
                assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                if (I) Rate=std::max(Rate,double(std::sqrt((Last[J]+Wrist*(-1)).Size2())*Hz));
                Last[J]=Wrist;
            }
            const bool Touch=X::OnBelt(V)>=1.f && V.Now==X::Phase::Brace;
            if (Touch) ++Held;
            if (V.Now==X::Phase::Level || Touch || V.Now==X::Phase::Turn)
            {
                for (bool Left:{true,false})
                {
                    const auto Target=Touch && !Left ? X::Catch(V):X::Grip(V,Left);
                    double Best=100.;
                    for (const auto& U:Hand)
                    {
                        if ((U.P.X>0.f)!=Left) continue;
                        const auto P=PosadkaRig::Bone(B.data(),U).Point(U.P).UE(100);
                        Best=std::min(Best,std::hypot(P.X-Target.X,P.Y-Target.Y,P.Z-Target.Z));
                    }
                    if (Touch && !Left) Belt=std::max(Belt,Best);
                    else Gap=std::max(Gap,Best);
                }
            }
            BackwaterReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%.4f\n",Hz,Plan,int(Friend),BackwaterReview::Length*Hz,Spoken,Held,Gap,Belt,Rate,Low,Eyes,Details,Neck);
        std::fflush(stdout);
        assert(N.Backwater.Ready() && Spoken>0 && Held>=Hz);
        assert(Gap<.05 && Belt<.05 && Rate<1.5 && Neck>15.);
        assert(Eyes<.75 && Details<.9 && Low>104. && Low<121.);
    }
}
}

int main(int argc,char** argv)
{
    namespace X=PosadkaBackwater;
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    std::size_t Bytes=0;
    constexpr const char* Names[]={"cabin","seat","panel","wheel","harness","clasp","horizon","lamp","river","banks","pier","spray","drops","wing","radio","sky","headlights","near_deck","far_deck"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
    {
        const auto M=X::Set::Piece({},I);
        Bytes+=Check(M,Names[I]);
        SignalChecks(M,I);
    }
    assert(Bytes<8*1024*1024);
    auto V=BackwaterReview::Start(1).Backwater;
    assert(V.Mechanic);
    const auto Extra=Check(X::Set::Piece(V,X::Banks),"banks_car");
    assert(Bytes+Extra<10*1024*1024);
    if (argc!=1 && argc!=3) return 2;
}
