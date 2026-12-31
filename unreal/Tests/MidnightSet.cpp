// №70. Видимость обоих друзей, контакты с телефонами, тетрадью и кнопкой.
#include "../Source/Posadka35/PosadkaMidnightSet.h"
#include "../Source/Posadka35/PosadkaMidnightStage.h"
#include "StarletCast.h"
#include "MidnightReview.h"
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
    namespace X=PosadkaMidnight;
    for (auto T:{11.2,19.25,35.4,35.95})
    {
        const auto V=MidnightReview::At(1,T).Midnight;
        if (!X::Visible(V,I)) continue;
        const auto P=X::Place(V,I);
        const auto Shot=X::Camera(V);
        const Point Eye{Shot.Eye.X-P.X,Shot.Eye.Y-P.Y,Shot.Eye.Z-P.Z};
        const auto A=X::Pad(V,T<21.);
        const Point Q{A.X-P.X,A.Y-P.Y,A.Z-P.Z+.2};
        assert(!Occluded(M,Eye,Q));
    }
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaMidnight;
    using PosadkaRig::Vec;
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,plan,utug,poses,talking,pressed,tip_cm,bench_cm,pad_cm,wrist_m_s,mike_cm,eyes_frame,details_frame");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4}) for (bool Friend:{false,true})
    {
        const auto& Rig=Friend ? R.Pilot:R.Writer;
        auto Hand=Rig.Parts[PosadkaRig::Body].Rest;
        std::erase_if(Hand,[](const auto& U){return U.P.Y<.56f || U.P.Y>1.062f || std::abs(U.P.X)<.09f;});
        auto N=MidnightReview::Start(Plan);
        int Spoken=0,Held=0;
        double Gap=0.,Clear=99.,Plane=99.,Rate=0.,Mike=99.,Eyes=0.,Details=0.;
        Vec Last[2]{};
        PosadkaFirst::Shot Previous{};
        for (int I=0;I<MidnightReview::Length*Hz;++I)
        {
            const auto& V=N.Midnight;
            const auto A=Friend ? StarletReview::S::Partner(N):StarletReview::S::Writer(N);
            const auto Key=X::Pad(V,Friend);
            const auto Cue=StarletReview::S::Face(N,Friend);
            const auto Shot=StarletReview::S::Camera(N);
            const int K=Shot.Cut;
            if (I && K==Previous.Cut)
                assert(std::hypot(Previous.Eye.X-Shot.Eye.X,Previous.Eye.Y-Shot.Eye.Y,Previous.Eye.Z-Shot.Eye.Z)*Hz<55.);
            Previous=Shot;
            auto Measure=[&](Point Q){Details=std::max(Details,Frame(Shot,Q));};
            if (K==571 || K==573) for (double Y:{25.,39.}) for (double U:{49.,55.}) Measure({U,Y,94.});
            if (K==574) for (double Y:{-8.,8.}) for (double U:{-11.,11.}) Measure({61.+U,X::Place(V,X::Ledger).Y+Y,93.});
            if (K==578 || K==581) for (double Y:{-38.,-30.}) for (double U:{45.,60.}) Measure({U,Y,99.});
            if (K==580) for (double Y:{-12.,-6.}) for (double U:{47.,57.}) Measure({U,Y,97.});
            StarletReview::Bones B{};
            const float Lids=Cue.Lids(StarletReview::S::Pose(N,Friend,R.Gait,Rig,B.data()));
            assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
            for (float F:B) assert(std::isfinite(F));
            if (Cue.Jaw>.01f)
            {
                assert(X::Speaking(V,Friend));
                ++Spoken;
            }
            if (Cue.Smile>0.f) assert(V.Now==X::Phase::Debate);
            const auto Head=Get(B.data(),4);
            if (K==568 || K==575 || K==576 || K==583 || (Friend ? K==569:K==570 || K==579 || K==582))
                for (auto Q:Rig.Centers)
                {
                    const auto P=Head.Point(Q).UE(100);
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
            const bool Touch=X::Reach(V,Friend)>=1.f;
            double Best=100.;
            for (const auto& U:Hand)
            {
                const auto P=PosadkaRig::Bone(B.data(),U).Point(U.P).UE(100);
                const double X0=A.X+P.X,Y0=A.Y+P.Y,H0=P.Z;
                if (!Friend && H0>120.) Mike=std::min(Mike,std::hypot(X0-29.,Y0+61.,H0-144.)-4.);
                if (X0<24.) continue;
                const double DX=X0-Key.X,DY=Y0-Key.Y,DZ=H0-Key.Z;
                if (Touch)
                {
                    Best=std::min(Best,std::hypot(DX,DY,DZ));
                    Plane=std::min(Plane,std::max({std::abs(DX)-2.7,std::abs(DY)-3.,DZ}));
                }
                Clear=std::min(Clear,std::max(36.-X0,H0-92.));
                const auto Above=[&](double X1,double X2,double Y1,double Y2,double Z)
                {
                    Plane=std::min(Plane,std::max({X1-X0,X0-X2,Y1-Y0,Y0-Y2,H0-Z}));
                };
                Above(47.78,56.22,23.8,40.2,93.97);
                Above(43.8,60.2,-13.22,-4.78,96.97);
                Above(42.1,61.9,-14.89,-3.11,95.54);
                Above(40.44,77.56,-47.57,-20.43,96.94);
                const double Y=X::Place(V,X::Ledger).Y;
                Above(46.5,75.5,Y-9.51,Y+9.51,93.04);
                for (double Sign:{-1.,1.}) Above(44.64,53.36,-34.+6.9*Sign-.36,-34.+6.9*Sign+.36,99.71);
            }
            if (Touch) {Gap=std::max(Gap,Best);++Held;}
            MidnightReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f\n",Hz,Plan,int(Friend),MidnightReview::Length*Hz,Spoken,Held,Gap,Clear,Plane,Rate,Mike,Eyes,Details);
        std::fflush(stdout);
        assert(N.Midnight.Ready() && Spoken>0 && Held>=Hz/2);
        assert(Gap<.01 && Plane>-.01 && Clear>.15 && Rate<2.3 && Mike>3.);
        assert(Eyes<.78 && Details<.93);
    }
}
}

int main(int argc,char** argv)
{
    namespace X=PosadkaMidnight;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"garage","bench","mike","console","requests","phone","ledger","button","lamp","record","cursor"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
    {
        const auto M=X::Set::Piece({},I);
        Bytes+=Check(M,Names[I]);
        SignalChecks(M,I);
    }
    assert(Bytes<4*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    else if (argc!=1) return 2;
}
