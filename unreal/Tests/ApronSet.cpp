// №73. Контакт с мастер-кнопкой, реакции Царёва, видимость знака и лампы на реальном риге P35H.
#include "../Source/Posadka35/PosadkaApronSet.h"
#include "../Source/Posadka35/PosadkaApronStage.h"
#include "StarletCast.h"
#include "ApronReview.h"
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
    namespace X=PosadkaApron;
    for (auto T:{8.95,9.45,15.34,17.79,19.08,34.81})
    {
        const auto V=ApronReview::At(1,T).Apron;
        if (!X::Visible(V,I)) continue;
        const auto P=X::Place(V,I);
        const auto Shot=X::Camera(V);
        const Point Eye{Shot.Eye.X-P.X,Shot.Eye.Y-P.Y,Shot.Eye.Z-P.Z};
        if (I==X::Pointer) continue; // стрела лежит в собственной поворотной плоскости
        const auto CheckPoint=[&](X::Site A){assert(!Occluded(M,Eye,{A.X-P.X,A.Y-P.Y,A.Z-P.Z}));};
        if (T<9.) CheckPoint({51.,18.,103.85});
        else if (T<10.)
        {
            auto A=X::Pad(V);
            A.Z+=.2;
            CheckPoint(A);
        }
        else
        {
            for (double Y:{-136.,-30.})
            {
                CheckPoint({187.,Y,149.});
                CheckPoint({189.,Y,171.});
            }
            CheckPoint({180.,-118.,149.});
            CheckPoint({180.,-48.,149.});
        }
    }
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaApron;
    using PosadkaRig::Vec;
    using PosadkaReunion::Gesture::Get;
    // Огибающая по исходным вершинам лица, ячейки 5 мм. Сравнение в
    // системе головы, от подбородка до лба при подъёме рук.
    const auto Cell=[](float X){return std::clamp(int(200.f*X+32.f),0,63);};
    float Face[64][64]{};
    for (const auto& U:R.Writer.Parts[PosadkaRig::Face].Rest)
    {
        auto& Slot=Face[Cell(U.P.X)][Cell(U.P.Y-1.645f)];
        Slot=std::max(Slot,U.P.Z);
    }
    // Максимальный вылет накладки относительно сагиттальной плоскости в см.
    const auto Monitor=PosadkaApron::Earpiece();
    float Outer=0.f;
    for (const auto& U:Monitor.Vertices) Outer=std::max(Outer,-U.Position[1]);
    assert(Outer>9.5f && Outer<10.f);
    // Ближайшая пара вершин силиконовой насадки и раковины. Сравниваем
    // после скиннинга с жёсткой привязкой монитора к матрице головы.
    const PosadkaRig::Vertex* Ear=nullptr;
    Vec Plug{};
    float Seat2=1.f;
    for (const auto& V:R.Writer.Parts[PosadkaRig::Face].Rest)
    {
        if ((V.P+Vec{-.079f,-1.6391f,-.0493f}).Size2()>.009f*.009f) continue;
        for (const auto& U:Monitor.Vertices)
        {
            if (U.Position[1]<-8.20f) continue;
            const Vec P=Vec{-U.Position[1],U.Position[2],U.Position[0]}*.01f;
            const float D2=(P+V.P*(-1.f)).Size2();
            if (D2<Seat2){Seat2=D2;Plug=P;Ear=&V;}
        }
    }
    assert(Ear && Seat2<.001f*.001f);
    std::puts("hz,plan,tsarev,poses,talking,pressed,tip_cm,bench_cm,pad_cm,wrist_m_s,eyes_low_cm,eyes_frame,details_frame,head_ray_cm,face_cm,monitor_clear_cm,monitor_seat_mm");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4})
    {
        constexpr bool Friend=false;
        const auto& Rig=R.Writer;
        auto Hand=Rig.Parts[PosadkaRig::Body].Rest;
        std::erase_if(Hand,[](const auto& U){return U.P.Y<.56f || U.P.Y>1.062f || std::abs(U.P.X)<.09f;});
        auto N=ApronReview::Start(Plan);
        int Spoken=0,Held=0;
        double Skin=99.,Neck=200.,Gap=0.,Clear=99.,Plane=99.,Rate=0.,Low=200.,Eyes=0.,Details=0.;
        float MonitorGap=100.f,Seat=0.f;
        Vec Last[2]{};
        PosadkaFirst::Shot Previous{};
        for (int I=0;I<ApronReview::Length*Hz;++I)
        {
            const auto& V=N.Apron;
            const auto A=Friend ? StarletReview::S::Partner(N):StarletReview::S::Writer(N);
            const auto Key=X::Pad(V);
            const auto Cue=StarletReview::S::Face(N,Friend);
            const auto Shot=StarletReview::S::Camera(N);
            const int K=Shot.Cut;
            if (I && K==Previous.Cut)
                assert(std::hypot(Previous.Eye.X-Shot.Eye.X,Previous.Eye.Y-Shot.Eye.Y,Previous.Eye.Z-Shot.Eye.Z)*Hz<55.);
            Previous=Shot;
            auto Measure=[&](Point Q){Details=std::max(Details,Frame(Shot,Q));};
            if (K==618) for (double Y:{-54.,-38.}) Measure({47.,Y,105.});
            if (K==619 || K==620)
            {
                Measure({Key.X,Key.Y,Key.Z});
                Measure({51.,18.,103.8});
            }
            if (K>=622 && K<=625)
            {
                for (double Y:{-136.,-30.}) Measure({188.,Y,171.});
                Measure({188.,-83.,194.});
                Measure({185.,-83.,108.});
            }
            StarletReview::Bones B{};
            const float Lids=Cue.Lids(StarletReview::S::Pose(N,Friend,R.Gait,Rig,B.data()));
            assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
            for (float F:B) assert(std::isfinite(F));
            if (Cue.Jaw>.01f) {assert(X::Speaking(V));++Spoken;}
            if (V.Now==X::Phase::Call && V.T>2.84 && V.T<3.22) assert(Lids>.95f);
            assert(Cue.Smile==0.f);
            const auto Head=Get(B.data(),4);
            const auto Pin=PosadkaRig::Bone(B.data(),*Ear).Point(Ear->P);
            Seat=std::max(Seat,1000.f*std::sqrt((Head.Point(Plug)+Pin*(-1.f)).Size2()));
            // Линия от объектива к центру предметной съёмки не проходит
            // через голову. Центр черепа смещён от глаз назад на 8 см.
            if ((K>=618 && K<=620) || (K>=623 && K<=625))
            {
                const auto P=Head.Point(Rig.Centers[0]).UE(100);
                const Point Origin{Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z};
                const auto Axis=Minus({Shot.Target.X,Shot.Target.Y,Shot.Target.Z},Origin);
                const auto Relative=Minus({P.X-8.,P.Y,P.Z+3.},Origin);
                const double U=std::clamp(Dot(Axis,Relative)/Dot(Axis,Axis),0.,1.);
                const Point Q{Relative.X-Axis.X*U,Relative.Y-Axis.Y*U,Relative.Z-Axis.Z*U};
                Neck=std::min(Neck,std::sqrt(Dot(Q,Q)));
            }
            else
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
            const bool Touch=X::Reach(V)>=1.f;
            double Best=100.;
            const auto H=Head.Point({});
            const auto HX=Head.Rotate({1,0,0}),HY=Head.Rotate({0,1,0}),HZ=Head.Rotate({0,0,1});
            for (const auto& U:Hand)
            {
                const auto W=PosadkaRig::Bone(B.data(),U).Point(U.P);
                const auto P=W.UE(100);
                if (W.Y>1.13f && U.P.Y<.86f)
                {
                    const Vec D=W+H*(-1);
                    const float X=D.Dot(HX),Y=D.Dot(HY);
                    if (U.P.X>0.f && std::abs(Y-1.639f)<.011f && std::abs(D.Dot(HZ)-.054f)<.017f)
                        MonitorGap=std::min(MonitorGap,100.f*X-Outer);
                    if (std::abs(X)<.065f && Y>1.553f && Y<1.734f)
                        Skin=std::min(Skin,100.*(D.Dot(HZ)-Face[Cell(X)][Cell(Y-1.645f)]));
                }
                const double X0=A.X+P.X,Y0=A.Y+P.Y,H0=P.Z;
                if (X0<24.) continue;
                const double DX=X0-Key.X,DY=Y0-Key.Y,DZ=H0-Key.Z;
                if (Touch) Best=std::min(Best,std::hypot(DX,DY,DZ));
                Clear=std::min(Clear,std::max(34.-X0,H0-100.));
                Plane=std::min(Plane,std::max({35.5-X0,X0-72.5,std::abs(Y0)-29.5,H0-103.5}));
                Plane=std::min(Plane,std::max({std::abs(DX)-3.375,std::abs(DY)-5.31,DZ}));
            }
            if (Touch) {Gap=std::max(Gap,Best);++Held;}
            ApronReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",Hz,Plan,int(!Friend),ApronReview::Length*Hz,Spoken,Held,Gap,Clear,Plane,Rate,Low,Eyes,Details,Neck,Skin,MonitorGap,Seat);
        std::fflush(stdout);
        assert(N.Apron.Ready() && Spoken>0 && Held>=Hz/3);
        assert(Gap<.03 && Plane>-.03 && Clear>.25 && Rate<4.7);
        assert(Seat<1.f);
        assert(MonitorGap>0.f && MonitorGap<5.f);
        assert(Skin>.25 && Skin<2.);
        assert(Low>129. && Low<150. && Eyes<.91 && Details<.91 && Neck>15.);

    }
}
}

int main(int argc,char** argv)
{
    namespace X=PosadkaApron;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"field","desk","controls","headset","gate","button","lamp","arrow","level","guide"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
    {
        const auto M=X::Set::Piece({},I);
        Bytes+=Check(M,Names[I]);
        SignalChecks(M,I);
    }
    Bytes+=Check(X::Earpiece(),"monitor");
    assert(Bytes<8*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    else if (argc!=1) return 2;
}
