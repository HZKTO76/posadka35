// №67. Геометрия UE в сантиметрах. Без аргументов проверяем реквизит.
// Saved/MeetSet Content/PosadkaData <каталог с runtime/utug.rig> [Saved/spot_torp.p35]
// Кузов для проверки контакта экспортируется Tests/SpotBrake.cpp.
#include "../Source/Posadka35/PosadkaMeetSet.h"
#include "../Source/Posadka35/PosadkaMeetStage.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include "StarletCast.h"
#include "MeetReview.h"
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

// Нижняя точка по сетке выставочного кузова, а не по константе стенда.
// Лучи через четыре угла и середину плоской части контактной резинки.
void SillCheck(const char* Path)
{
    namespace X=PosadkaMeet;
    std::ifstream In(Path,std::ios::binary);
    std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    std::vector<PosadkaBake::FSection> Parts;
    assert(In && !PosadkaBake::Parse(Bytes,Parts));
    const auto Shoe=X::Set::Piece({},X::Finger);
    double Top=-100.,Error=0.;
    for (const auto& V:Shoe.Vertices)
        if (V.Position[0]>15.) Top=std::max(Top,double(V.Position[2]));
    for (const double X0:{61.5,62.2,62.9}) for (const double Y0:{71.4,72.8,73.9})
    {
        double First=1.e5;
        for (const auto& S:Parts) for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto Get=[&](unsigned J)
            {
                const auto [A,B,C]=S.Vertex(S.IndexAt(I+J)).Position;
                return Point{A,B,C};
            };
            const auto A=Get(0),B=Get(1),C=Get(2);
            if (std::min({A.X,B.X,C.X})>X0 || std::max({A.X,B.X,C.X})<X0) continue;
            const auto U=Minus(B,A),V=Minus(C,A),D=Minus({X0,Y0,0.},A);
            const auto Det=Cross(U,V).Z;
            if (std::abs(Det)<1.e-9) continue;
            const auto P=Cross(D,V).Z/Det,Q=Cross(U,D).Z/Det;
            if (P>=0 && Q>=0 && P+Q<=1.) First=std::min(First,A.Z+P*U.Z+Q*V.Z);
        }
        for (int Drop=0;Drop<=55;++Drop)
        {
            X::Take V;V.Drop=Drop;
            const auto P=X::Place(V,X::Finger);
            const auto Angle=X::Yaw(V,X::Finger)*Pi/180.;
            const auto Q=X::Sill(X0,Y0,0.);
            const auto DX=(Q.X-P.X)*std::cos(Angle)+(Q.Y-P.Y)*std::sin(Angle);
            const auto DY=-(Q.X-P.X)*std::sin(Angle)+(Q.Y-P.Y)*std::cos(Angle);
            assert(std::abs(DX-17.2)<1.7 && std::abs(DY+2.8)<.8);
            Error=std::max(Error,std::abs(P.Z+Top-X::Car(V,0).Z-First));
        }
    }
    std::fprintf(stderr,"sill_cm,%.7f\n",Error);
    assert(Error<.0001);
}

void RigChecks(const StarletReview::Cast& R)
{
    namespace X=PosadkaMeet;
    using PosadkaReunion::Gesture::Get;
    using PosadkaRig::Vec;
    std::puts("hz,plan,poses,talking,pressed,looking,tip_cm,panel_cm,button_cm,wrist_m_s,cup_overlap_cm,eyes_frame,details_frame");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3})
    {
        double Gap=0.,Clear=100.,Pad=100.,Rate=0.,Close=0.,Eyes=0.,Details=0.;
        int Talk=0,Held=0,Look=0;
        Vec Last[2]{};
        auto N=MeetReview::Start(Plan);
        const auto& V=N.Meet;
        for (int I=0;I<MeetReview::Length*Hz;++I)
        {
            StarletReview::Bones B{};
            const auto F=X::Face(V,true);
            const auto Pose=X::Pose(V,true,R.Gait,R.Pilot,B.data());
            for (float U:B) assert(std::isfinite(U));
            assert(F.Lids(Pose)>=0.f && F.Lids(Pose)<=1.f && F.Jaw>=0.f && F.Jaw<1.f);
            if (F.Jaw>.01f) {assert(X::Acting::Speaking(V));++Talk;}
            if (V.Now==X::Phase::Dial || V.Now==X::Phase::Review) assert(F.Smile==0.f);
            const auto H=Get(B.data(),4);
            const auto D=H.Rotate({0,0,1});
            if (V.Audible() && !X::Acting::Speaking(V) && X::Acting::Local(V)>.85f && X::Acting::Down(V,0)==0.f)
            {
                const int Sign=V.Say().Actor==X::Voice::Engineer ? -1:1;
                assert(D.X*Sign>.19f);
                ++Look;
            }
            for (int J:{0,1})
            {
                const float Side=J ? -.1803f:.1803f;
                const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                const auto Elbow=Get(B.data(),J ? 10:6).Point({Side,1.093f,-.005f});
                const auto Wrist=Get(B.data(),J ? 11:7).Point({Side,.838f,-.005f});
                assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                if (I) Rate=std::max(Rate,double(std::sqrt((Wrist+Last[J]*(-1)).Size2())*Hz));
                Last[J]=Wrist;
            }
            const auto A=X::Where(V,true);
            const auto Key=X::Place(V,X::Valve);
            const auto C=X::Camera(V);
            if (C.Cut==507 || C.Cut==515 || C.Cut==516 || C.Cut==519 || (C.Cut>=522 && C.Cut<=526))
                for (const auto Q:R.Pilot.Centers)
                {
                    const auto Head=H.Point(Q).UE(100);
                    Eyes=std::max(Eyes,Frame(C,{A.X-Head.X,A.Y-Head.Y,A.Z+Head.Z}));
                }
            if (C.Cut==509) Details=std::max(Details,Frame(C,{Key.X,Key.Y,Key.Z}));
            if (C.Cut==517)
                for (double Z:{102.,131.}) Details=std::max(Details,Frame(C,{X::Cup.X,X::Cup.Y,Z}));
            if (C.Cut==510)
            {
                const auto Finger=X::Place(V,X::Finger);
                Details=std::max(Details,Frame(C,{Finger.X,Finger.Y,Finger.Z}));
            }
            double Best=100.;
            const bool Act=X::Acting::Hold(V)>=1.f;
            for (const auto& U:R.Pilot.Parts[PosadkaRig::Body].Rest)
            {
                if (U.P.Y<.58f || U.P.Y>1.46f) continue;
                const auto P=PosadkaRig::Bone(B.data(),U).Point(U.P).UE(100);
                const double X0=A.X-P.X,Y0=A.Y-P.Y,H0=P.Z;
                const auto DX=X0-Key.X,DY=Y0-Key.Y;
                if (std::abs(DX)<12. && std::abs(DY)<20.5)
                {
                    Clear=std::min(Clear,H0-105.);
                    if (std::abs(DX)<2.4 && std::abs(DY)<4.45) Pad=std::min(Pad,H0-Key.Z);
                    if (Act && U.Joint[0]==21) Best=std::min(Best,std::hypot(DX,DY,H0-Key.Z));
                }
                if (std::abs(X0-X::Cup.X)<18.5 && std::abs(Y0-X::Cup.Y)<18.) Close=std::max(Close,131.-H0);
            }
            if (Act) {Gap=std::max(Gap,Best);++Held;}
            MeetReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.3f,%.4f,%.4f\n",
            Hz,Plan,MeetReview::Length*Hz,Talk,Held,Look,Gap,Clear,Pad,Rate,Close,Eyes,Details);
        assert(Talk>3*Hz && Held>6*Hz && Look>12*Hz);
        assert(Gap<.01 && Clear>2. && Pad>-.01 && Rate<4. && !Close);
        assert(Eyes<.86 && Details<.96);
    }
}
}
int main(int argc,char** argv)
{
    using namespace PosadkaMeet;
    Take V;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"yard","console","rule","cup","crack","finger","valve"};
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<Total;++I) Bytes+=Check(Set::Piece(V,I),Names[I]);
    assert(Bytes<6*1024*1024);
    if (argc==4) SillCheck(argv[3]);
    if (argc==3 || argc==4) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    else if (argc!=1) return 2;
}
