// №68. Контакт фейдера, маркер дорожки, поля кадра и лицо Царёва на сетке P35H.
#include "../Source/Posadka35/PosadkaLeftSet.h"
#include "../Source/Posadka35/PosadkaLeftStage.h"
#include "StarletCast.h"
#include "LeftReview.h"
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

// Проверяем, что виден сам светодиод, а не только общий отсвет на столе.
void MonitorChecks(const Mesh& M,int Layer)
{
    namespace X=PosadkaLeft;
    for (double Time:{14.40,14.70,15.50,16.70,17.50})
    {
        const auto V=LeftReview::At(5,Time).Left;
        const bool Lit=Time==14.70 || Time==15.50 || Time==16.70;
        const auto Shot=X::Camera(V);
        assert(V.Both && V.Preview && !V.Sent && V.Gate==(Time<16.2));
        assert(Shot.Cut==529 && !X::Visible(V,X::ReturnLamp) && X::Visible(V,X::TrackLamp)==Lit);
        if (!Lit || Layer==X::TrackLamp || !X::Visible(V,Layer)) continue;
        const auto P=X::Place(V,Layer),T=X::Place(V,X::TrackLamp);
        const Point Eye{Shot.Eye.X-P.X,Shot.Eye.Y-P.Y,Shot.Eye.Z-P.Z};
        for (double DX:{-.5,.5}) for (double DY:{-.5,.5})
        {
            const Point Q{T.X+DX,T.Y+DY,T.Z+.14};
            assert(Frame(Shot,Q)<.92 && !Occluded(M,Eye,{Q.X-P.X,Q.Y-P.Y,Q.Z-P.Z}));
        }
    }
}

void SignalChecks(const Mesh& M,int Layer)
{
    namespace X=PosadkaLeft;
    if (Layer==X::ReturnLamp) return;
    // В телефонном варианте (2) объектив остаётся на кнопке связи и лице.
    for (int Plan:{1,3,4}) for (double Time:{20.28,21.08,23.70,24.27,25.08})
    {
        const auto V=LeftReview::At(Plan,Time).Left;
        const bool Expect=Time>=23. || Plan==3 || (Plan==4 && Time<21.);
        assert(X::Visible(V,X::ReturnLamp)==Expect);
        if (!Expect || !X::Visible(V,Layer)) continue;
        const auto Shot=X::Camera(V);
        assert(Shot.Cut==(Time<22. ? 540:Time<24. ? 542:544));
        const auto P=X::Place(V,Layer),T=X::Place(V,X::ReturnLamp);
        const Point Eye{Shot.Eye.X-P.X,Shot.Eye.Y-P.Y,Shot.Eye.Z-P.Z};
        for (int K=0;K<8;++K) for (double DX:{-.482,.482}) for (double DY:{-.328,.328})
        {
            const Point Q{T.X+DX,T.Y-1.88+.96*K+DY,T.Z+.09};
            assert(Frame(Shot,Q)<.92 && !Occluded(M,Eye,{Q.X-P.X,Q.Y-P.Y,Q.Z-P.Z}));
        }
    }
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaLeft;
    using PosadkaRig::Vec;
    using PosadkaReunion::Gesture::Get;
    const auto& Rig=R.Writer;
    std::puts("hz,plan,poses,talking,pressed,tip_cm,panel_cm,button_cm,wrist_m_s,mike_cm,eyes_frame,details_frame");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        auto N=LeftReview::Start(Plan);
        int Spoken=0,Held=0;
        double Gap=0.,Clear=99.,Slider=99.,Rate=0.,Mike=99.,Eyes=0.,Details=0.;
        Vec Last{};
        PosadkaFirst::Shot Previous{};
        for (int I=0;I<LeftReview::Length*Hz;++I)
        {
            const auto& V=N.Left;
            const auto A=StarletReview::S::Writer(N);
            const auto Key=X::Place(V,X::LeftKey);
            const auto Cue=StarletReview::S::Face(N,false);
            const auto Shot=StarletReview::S::Camera(N);
            const int K=Shot.Cut;
            if (I && K==Previous.Cut)
                assert(std::hypot(Previous.Eye.X-Shot.Eye.X,Previous.Eye.Y-Shot.Eye.Y,Previous.Eye.Z-Shot.Eye.Z)*Hz<21.);
            Previous=Shot;
            auto Measure=[&](Point Q){Details=std::max(Details,Frame(Shot,Q));};
            if (K==529 || K==531)
            {
                for (double Y:{-62.,-40.}) for (double X0:{48.,62.}) Measure({X0,Y,102.56});
            }
            if (K==531 || K==532 || K==538)
                for (double Y:{-20.5,-15.5}) for (double D:{-1.8,1.8}) Measure({Key.X+D,Y,103.8});
            if (K==535 || K==543)
                for (double Y:{-5.,5.}) for (double D:{-2.1,2.1}) Measure({77.+D,Y,101.76});
            if (K==540 || K==542 || K==544)
                for (double Y:{-52.,-40.}) for (double D:{-3.3,3.3}) Measure({93.+D,Y,101.76});
            if (K==545)
                for (double Y:{43.,67.}) for (double D:{-6.,6.}) Measure({51.+D,Y,100.66});
            StarletReview::Bones B{};
            const float Lids=Cue.Lids(StarletReview::S::Pose(N,false,R.Gait,Rig,B.data()));
            assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
            for (float F:B) assert(std::isfinite(F));
            if (Cue.Jaw>.01f)
            {
                assert(X::Talk(V) && V.Say().Actor==X::Voice::Tsarev);
                ++Spoken;
            }
            const auto Head=Get(B.data(),4);
            if (K==528 || K==530 || K==533 || K==534 || K==536 || K==537 || K==539 ||
                K==541 || K>=546)
                for (auto Q:Rig.Centers)
                {
                    const auto P=Head.Point(Q).UE(100);
                    Eyes=std::max(Eyes,Frame(Shot,{P.X+A.X,P.Y+A.Y,P.Z+A.Z}));
                }
            const auto Shoulder=Get(B.data(),2).Point({-.1803f,1.383f,-.005f});
            const auto Elbow=Get(B.data(),10).Point({-.1803f,1.093f,-.005f});
            const auto Wrist=Get(B.data(),11).Point({-.1803f,.838f,-.005f});
            assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
            assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
            if (I) Rate=std::max(Rate,double(std::sqrt((Last+Wrist*(-1)).Size2())*Hz));
            Last=Wrist;
            double Best=100.;
            const bool Touch=X::Controls::Throw(V)>0.f;
            for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
            {
                if (U.P.Y<.56f) continue;
                const auto P=PosadkaRig::Bone(B.data(),U).Point(U.P).UE(100);
                const double X0=A.X+P.X,Y0=A.Y+P.Y,H0=P.Z;
                if (H0>130. && Y0<-40.) Mike=std::min(Mike,std::hypot(X0-std::clamp(X0,27.,39.),Y0+61.,H0-152.)-3.8);
                if (X0<24.) continue;
                const double DX=X0-Key.X,DY=Y0-Key.Y,DZ=H0-103.8;
                if (Touch) Best=std::min(Best,std::hypot(DX,DY,DZ));
                Slider=std::min(Slider,std::max({std::abs(DX)-1.8,std::abs(DY)-2.5,DZ}));
                Clear=std::min(Clear,std::max(34.-X0,H0-101.4));
                if (Y0<-37. && Y0>-65.) Clear=std::min(Clear,std::max(42.-X0,H0-102.76));
            }
            if (Touch) {Gap=std::max(Gap,Best);++Held;}
            LeftReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f\n",Hz,Plan,LeftReview::Length*Hz,Spoken,Held,Gap,Clear,Slider,Rate,Mike,Eyes,Details);
        std::fflush(stdout);
        assert(N.Left.Ready() && Spoken>0 && Held>Hz*3);
        assert(Gap<.01 && Clear>2. && Slider>-.01 && Rate<1. && Mike>3.);
        assert(Eyes<.95 && Details<.92);
    }
}
}

int main(int argc,char** argv)
{
    namespace X=PosadkaLeft;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"booth","table","receiver","mike","notes","right","left","track","cursor","signal"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
    {
        const auto M=X::Set::Piece({},I);
        Bytes+=Check(M,Names[I]);
        SignalChecks(M,I);
        MonitorChecks(M,I);
    }
    assert(Bytes<12*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    else if (argc!=1) return 2;
}
