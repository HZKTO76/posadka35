// №71. Оба рига за стойкой. Контакты с пультом, телефоном и стуком по столу.
#include "../Source/Posadka35/PosadkaRelaySet.h"
#include "../Source/Posadka35/PosadkaRelayStage.h"
#include "StarletCast.h"
#include "RelayReview.h"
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
    namespace X=PosadkaRelay;
    for (auto T:{11.,11.4,25.1})
    {
        const auto V=RelayReview::At(1,T).Relay;
        if (!X::Visible(V,I)) continue;
        const auto P=X::Place(V,I);
        const auto Shot=X::Camera(V);
        const Point Eye{Shot.Eye.X-P.X,Shot.Eye.Y-P.Y,Shot.Eye.Z-P.Z};
        const auto A=X::Pad(V,T<19.);
        const Point Q{A.X-P.X,A.Y-P.Y,A.Z-P.Z+.2};
        assert(!Occluded(M,Eye,Q));
    }
}

void Interruptions(int Hz)
{
    namespace X=PosadkaRelay;
    for (int Band:{1,3})
    {
        auto N=RelayReview::At(1,9.9);
        auto& Dial=N.Relay;
        Dial.Advance(1./Hz,Band,false);
        // Монтаж на любом кадре при раннем E, в том числе в повороте
        // селектора или между двумя касаниями. Руки не прыгают в покой.
        for (int I=0;I<3*Hz-1;++I)
        {
            auto Next=Dial;
            Next.Advance(1./Hz,0,true);
            assert(Next.Now==X::Phase::Miss || Next.Now==X::Phase::Find);
            assert(std::abs(X::Rotation(Next,X::Wheel)-X::Rotation(Dial,X::Wheel))*Hz<250.);
            for (bool Friend:{false,true})
            {
                assert(std::abs(X::Reach(Next,Friend)-X::Reach(Dial,Friend))*Hz<6.4f);
                const auto A=X::Pad(Dial,Friend),B=X::Pad(Next,Friend);
                assert(std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z)*Hz<49.);
            }
            if (Band==1)
            {
                const bool Knock=std::abs(I-Hz)<.001 || std::abs(I-1.4*Hz)<.001;
                if (Knock) assert(X::Reach(Dial,true)==1.f && X::Pad(Dial,true).Z<=100.001);
            }
            else assert(X::Reach(Dial,true)==0.f);
            Dial.Advance(1./Hz,0,false);
        }
    }
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaRelay;
    using PosadkaRig::Vec;
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,plan,utug,poses,talking,pressed,tip_cm,bench_cm,pad_cm,wrist_m_s,shade_cm,eyes_frame,details_frame");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4}) for (bool Friend:{false,true})
    {
        const auto& Rig=Friend ? R.Pilot:R.Writer;
        auto Hand=Rig.Parts[PosadkaRig::Body].Rest;
        std::erase_if(Hand,[](const auto& U){return U.P.Y<.56f || U.P.Y>1.062f || std::abs(U.P.X)<.09f;});
        auto N=RelayReview::Start(Plan);
        int Spoken=0,Held=0;
        double Gap=0.,Clear=99.,Plane=99.,Rate=0.,Shade=99.,Eyes=0.,Details=0.;
        Vec Last[2]{};
        PosadkaFirst::Shot Previous{};
        for (int I=0;I<RelayReview::Length*Hz;++I)
        {
            const auto& V=N.Relay;
            const auto A=Friend ? StarletReview::S::Partner(N):StarletReview::S::Writer(N);
            const auto Key=X::Pad(V,Friend);
            const auto Cue=StarletReview::S::Face(N,Friend);
            const auto Shot=StarletReview::S::Camera(N);
            const int K=Shot.Cut;
            if (I && K==Previous.Cut)
                assert(std::hypot(Previous.Eye.X-Shot.Eye.X,Previous.Eye.Y-Shot.Eye.Y,Previous.Eye.Z-Shot.Eye.Z)*Hz<55.);
            Previous=Shot;
            auto Measure=[&](Point Q){Details=std::max(Details,Frame(Shot,Q));};
            if (K==588 || K==589 || K==591)
                for (double Y:{-41.,-21.}) for (double U:{63.,73.}) Measure({U,Y,105.18});
            if (K==590) Measure({49.,42.,100.});
            if (K==596) Measure({49.,-17.,107.});
            if (K==597) Measure({49.,21.,108.});
            StarletReview::Bones B{};
            const float Lids=Cue.Lids(StarletReview::S::Pose(N,Friend,R.Gait,Rig,B.data()));
            assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
            for (float F:B) assert(std::isfinite(F));
            if (Cue.Jaw>.01f && !X::Speaking(V,Friend))
                assert(Friend && V.Now==X::Phase::Find && V.Part()==4 && Cue.Jaw<.11f && Cue.Tension>.94f);
            if (Cue.Jaw>.01f && X::Speaking(V,Friend))
            {
                ++Spoken;
            }
            assert(Cue.Smile==0.f);
            const auto Head=Get(B.data(),4);
            if (K==584 || K==587 || K==593 || K==598 || K==599 || (Friend ? K==585 || K==592:K==586))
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
                if (!Friend && H0>120.) Shade=std::min(Shade,std::hypot(X0-70.,Y0+64.,H0-139.)-14.);
                if (X0<24.) continue;
                const double DX=X0-Key.X,DY=Y0-Key.Y,DZ=H0-Key.Z;
                if (Touch)
                {
                    Best=std::min(Best,std::hypot(DX,DY,DZ));
                    Plane=std::min(Plane,std::max({std::abs(DX)-2.7,std::abs(DY)-3.,DZ}));
                }
                Clear=std::min(Clear,std::max(35.-X0,H0-100.));
                const auto Above=[&](double X1,double X2,double Y1,double Y2,double Z)
                {
                    Plane=std::min(Plane,std::max({X1-X0,X0-X2,Y1-Y0,Y0-Y2,H0-Z}));
                };
                Above(43.8,60.2,16.78,25.22,107.97);
                Above(42.1,61.9,15.11,26.89,106.54);
                Above(39.5,82.5,-50.,-11.,105.);
                Above(45.5,52.5,-34.48,-27.52,109.24);
                Above(46.,52.,-20.,-14.,X::Place(V,X::Button).Z+1.51);
                Above(59.,75.,-13.9,-12.9,108.56);
                Above(59.,75.,-48.1,-47.1,108.56);
            }
            if (Touch) {Gap=std::max(Gap,Best);++Held;}
            RelayReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f\n",Hz,Plan,int(Friend),RelayReview::Length*Hz,Spoken,Held,Gap,Clear,Plane,Rate,Shade,Eyes,Details);
        std::fflush(stdout);
        assert(N.Relay.Ready() && Spoken>0 && Held>=Hz/3);
        assert(Gap<.01 && Plane>-.01 && Clear>-.01 && Rate<3. && Shade>15.);
        assert(Eyes<.72 && Details<.88);
    }
}
}

int main(int argc,char** argv)
{
    namespace X=PosadkaRelay;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"hangar","desk","office","console","phone","wheel","button","channel","meter","lamp","record"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
    {
        const auto M=X::Set::Piece({},I);
        Bytes+=Check(M,Names[I]);
        SignalChecks(M,I);
    }
    assert(Bytes<6*1024*1024);
    for (int Hz:{30,60,120}) Interruptions(Hz);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    else if (argc!=1) return 2;
}
