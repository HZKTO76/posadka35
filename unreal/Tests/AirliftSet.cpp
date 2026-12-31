// №69. Рычаг перфоратора, подсказки, поля кадра и лицо Утюга на сетке P35H.
#include "../Source/Posadka35/PosadkaAirliftSet.h"
#include "../Source/Posadka35/PosadkaAirliftStage.h"
#include "StarletCast.h"
#include "AirliftReview.h"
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

void SignalChecks(const Mesh& M,int Layer)
{
    namespace X=PosadkaAirlift;
    if (Layer==X::Lamp) return;
    for (int Plan:{1,2,3})
    {
        const auto V=AirliftReview::At(Plan,9.+Plan).Airlift;
        assert(V.Window() && V.Code==Plan);
        if (!X::Visible(V,Layer)) continue;
        const auto Shot=X::Camera(V);
        assert(Shot.Cut==553);
        const auto P=X::Place(V,Layer),T=X::Place(V,X::Lamp);
        const Point Eye{Shot.Eye.X-P.X,Shot.Eye.Y-P.Y,Shot.Eye.Z-P.Z};
        for (double DX:{-.79,.79}) for (double DY:{-2.3,2.3})
        {
            const Point Q{T.X+DX,T.Y+DY,T.Z+.28};
            assert(Frame(Shot,Q)<.92 && !Occluded(M,Eye,{Q.X-P.X,Q.Y-P.Y,Q.Z-P.Z}));
        }
    }
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaAirlift;
    using PosadkaRig::Vec;
    using PosadkaReunion::Gesture::Get;
    const auto& Rig=R.Pilot;
    std::puts("hz,plan,poses,talking,pressed,tip_cm,panel_cm,button_cm,wrist_m_s,shade_cm,eyes_frame,details_frame,moving,copy_gap_cm");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        auto N=AirliftReview::Start(Plan);
        int Spoken=0,Held=0;
        double Gap=0.,Clear=99.,Slider=99.,Rate=0.,ShadeGap=99.,Eyes=0.,Details=0.;
        Vec Last[2]{};
        double PaperGap=0.;
        int Moving=0;
        PosadkaFirst::Shot Previous{};
        for (int I=0;I<AirliftReview::Length*Hz;++I)
        {
            const auto& V=N.Airlift;
            const auto A=StarletReview::S::Partner(N);
            const auto Key=X::Place(V,X::Handle);
            const auto Cue=StarletReview::S::Face(N,true);
            const auto Shot=StarletReview::S::Camera(N);
            const int K=Shot.Cut;
            if (I && K==Previous.Cut)
                assert(std::hypot(Previous.Eye.X-Shot.Eye.X,Previous.Eye.Y-Shot.Eye.Y,Previous.Eye.Z-Shot.Eye.Z)*Hz<55.);
            Previous=Shot;
            auto Measure=[&](Point Q){Details=std::max(Details,Frame(Shot,Q));};
            if (K==553)
                for (double Y:{-35.,-9.}) for (double X0:{70.,79.}) Measure({X0,Y,107.1});
            if (K==555)
                for (double Y:{-24.5,-19.5}) for (double D:{-1.8,1.8}) Measure({Key.X+D,Y,Key.Z});
            if (K==556 || K==560 || K==561)
            {
                const auto Card=X::Ticket(V);
                for (double Y:{-11.,11.}) for (double D:{-5.,5.}) Measure({Card.X+D,Card.Y+Y,100.2});
            }
            StarletReview::Bones B{};
            const float Lids=Cue.Lids(StarletReview::S::Pose(N,true,R.Gait,Rig,B.data()));
            assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
            for (float F:B) assert(std::isfinite(F));
            if (V.Now==X::Phase::Answer && V.Part()==1 && V.T>2.9)
                assert(Cue.Smile==0.f && Cue.Brow<0.f && Cue.Tension>.9f);
            if (Cue.Jaw>.01f)
            {
                assert(X::Talk(V) && V.Say().Actor==X::Voice::Utug);
                ++Spoken;
            }
            const auto Head=Get(B.data(),4);
            if (K==549 || K==552 || K==554 || K==559 || K>=562)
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
            const bool Give=V.Copy && V.Now==X::Phase::Answer && V.T>=.66 && V.T<=1.53;
            const auto Card=X::Ticket(V);
            double Best=100.,ToPaper=100.;
            const bool Touch=X::Hold(V)>=1.f;
            for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
            {
                if (U.P.Y<.56f) continue;
                const auto P=PosadkaRig::Bone(B.data(),U).Point(U.P).UE(100);
                const double X0=A.X+P.X,Y0=A.Y+P.Y,H0=P.Z;
                if (H0>100.) ShadeGap=std::min(ShadeGap,std::hypot(X0-70.,Y0+64.,H0-139.)-14.);
                if (X0<24.) continue;
                const double DX=X0-Key.X,DY=Y0-Key.Y,DZ=H0-Key.Z;
                if (Give) ToPaper=std::min(ToPaper,std::hypot(X0-Card.X+2.8,Y0-Card.Y+4.,H0-100.24));
                if (Touch) Best=std::min(Best,std::hypot(DX,DY,DZ));
                Slider=std::min(Slider,std::max({std::abs(DX)-1.8,std::abs(DY)-2.5,DZ}));
                Clear=std::min(Clear,std::max(35.-X0,H0-100.));
                if (Y0<-10. && Y0>-34.) Clear=std::min(Clear,std::max({48.-X0,X0-54.,H0-106.96}));
            }
            if (Give) {++Moving;PaperGap=std::max(PaperGap,ToPaper);}
            if (Touch) {Gap=std::max(Gap,Best);++Held;}
            AirliftReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%d,%.4f\n",Hz,Plan,AirliftReview::Length*Hz,Spoken,Held,Gap,Clear,Slider,Rate,ShadeGap,Eyes,Details,Moving,PaperGap);
        std::fflush(stdout);
        assert(N.Airlift.Ready() && Spoken>0 && Held>=Hz);
        assert(Gap<.01 && Clear>.19 && Slider>-.01 && Rate<1. && ShadeGap>3.);
        assert(Eyes<.95 && Details<.92);
        assert(Moving==(Plan<4 ? Hz*26/30:0) && PaperGap<.05);
    }
}
}

int main(int argc,char** argv)
{
    namespace X=PosadkaAirlift;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"hangar","desk","equipment","office","packet","stencil","handle","lamp","target","ink"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
    {
        const auto M=X::Set::Piece({},I);
        Bytes+=Check(M,Names[I]);
        SignalChecks(M,I);
    }
    assert(Bytes<12*1024*1024);
    // Контроль нижнего торца штока по вершинам, в момент удара на 550 мс.
    auto V=AirliftReview::At(1,10.65).Airlift;
    const auto Die=X::Set::Piece(V,X::Handle),Print=X::Set::Piece(V,X::Ink);
    double Min=200.,Max=0.;
    for (const auto& P:Die.Vertices) Min=std::min(Min,X::Place(V,X::Handle).Z+P.Position[2]);
    for (const auto& P:Print.Vertices) Max=std::max(Max,X::Place(V,X::Ink).Z+P.Position[2]);
    assert(X::Visible(V,X::Ink) && std::abs(Min-Max)<.002);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    else if (argc!=1) return 2;
}
