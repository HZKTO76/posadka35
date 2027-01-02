// №77. Проверка сеток и точек контакта двух героев на исходных P35H.
#include "../Source/Posadka35/PosadkaLotSet.h"
#include "../Source/Posadka35/PosadkaLotStage.h"
#include "StarletCast.h"
#include <cassert>
#include <cstdio>
#include <vector>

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


namespace X=PosadkaLot;
using PosadkaRig::Vec;

// Сфера радиусом 8,5 см охватывает весь диктофон с рамкой и экраном.
// В моменты появления и снятия она за боковой плоскостью объектива.
bool Outside(const PosadkaFirst::Shot& C,X::Site P)
{
    const Point Eye{C.Eye.X,C.Eye.Y,C.Eye.Z};
    const auto Forward=Unit(Minus({C.Target.X,C.Target.Y,C.Target.Z},Eye));
    const auto Right=Unit({-Forward.Y,Forward.X,0.});
    const auto D=Minus({P.X,P.Y,P.Z},Eye);
    const double T=std::tan(C.Fov*Pi/360.);
    return std::abs(Dot(D,Right))-T*Dot(D,Forward)>8.5*std::hypot(1.,T);
}
void RigChecks(const StarletReview::Cast& R)
{
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,muted,pick,frames,taps,recording,contact_cm,back_cm,portrait_limit,screen_limit,thumb_lift_cm");
    for(int Hz:{30,60,120}) for(int Plan=0;Plan<4;++Plan)
    {
        X::Take V;V.Public=Plan==2;V.Family=Plan==3;
        V.Cut(X::Phase::Entry);
        int Frames=0,Taps=0,Tape=0;
        double Front=0.,Back=0.,Framing=0.,Bounds=0.,Hover=0.;
        while (!V.Ready())
        {
            assert(++Frames<Hz*36);
            const auto Shot=X::Camera(V);
            assert(Shot.Cut>=679 && Shot.Cut<=697);
            int Screens=0;
            for (int I=X::Buzzing;I<=X::Ended;++I)
                if (X::Visible(V,I)) ++Screens;
            assert(Screens<=1 && X::Visible(V,X::Buzzing)==V.Window());
            assert(X::Visible(V,X::Recorder)==(V.Pick==2 && V.Muted && V.Now==X::Phase::After && V.T+1.e-6>=1.7 && V.T+1.e-6<6.7));
            if (V.Now==X::Phase::After && V.Pick==2 && V.Muted)
            {
                if (std::abs(V.T-1.7)<.06 || std::abs(V.T-6.7)<.06)
                    assert(Outside(Shot,X::Place(V,X::Recorder)));
                if (Shot.Cut==694 || Shot.Cut==695) assert(X::Visible(V,X::Recorder));
            }
            for (int I=0;I<9;++I)
            {
                const double L=X::Dimmer(V,I);
                assert(L>=0. && L<1.01);
            }
            for (bool Friend:{false,true})
            {
                const auto& Rig=Friend ? R.Pilot:R.Writer;
                const auto A=X::Where(V,Friend);
                const auto Cue=X::Face(V,Friend);
                StarletReview::Bones B{};
                const float Lids=Cue.Lids(X::Pose(V,Friend,R.Gait,Rig,B.data()));
                assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
                for (float F:B) assert(std::isfinite(F));
                if (Cue.Jaw>.01f) assert(X::Speaking(V,Friend));
                assert(Cue.Smile==0.f);
                if (X::Speaking(V,Friend) && Shot.Cut!=694)
                    for (auto P:Rig.Centers)
                    {
                        const auto Eye=Get(B.data(),4).Point(P).UE(100);
                        Framing=std::max(Framing,Frame(Shot,{A.X+Eye.X,A.Y+Eye.Y,Eye.Z}));
                    }
                if (Friend && !X::Report(V)) continue;
                const auto H=X::Receiver(V,Friend);
                const bool OnScreen=Friend ? Shot.Cut==694:(Shot.Cut==682 || Shot.Cut==689 || Shot.Cut==691 || Shot.Cut==696);
                if (OnScreen)
                {
                    // Вся рамка телефона входит в формат 2,39:1.
                    for (float Y:{-7.5f,7.5f}) for (float Z:{-3.65f,3.65f})
                    {
                        const auto Corner=H.Point(-.425f,Y,Z).UE(100);
                        Bounds=std::max(Bounds,Frame(Shot,{A.X+Corner.X,A.Y+Corner.Y,Corner.Z}));
                    }
                    // Лицо не закрывает камеру в фокусе 16,6 см. Отсекаем
                    // лучи из объектива в прямоугольник от кромки до кромки.
                    for (const auto& P:Rig.Parts[PosadkaRig::Face].Rest)
                    {
                        const auto Q=(Get(B.data(),4).Point(P.P)+H.Centre*(-1.f))*100.f;
                        const auto Depth=H.Forward.Dot(Q);
                        if (Depth<=-16.6f || Depth>0.f) continue;
                        const auto K=(Depth+16.6f)/16.6f;
                        assert(std::abs(H.Right.Dot(Q)-.25f*(1.f-K))>7.5f*K || std::abs(H.Up.Dot(Q))>3.65f*K);
                    }
                }
                const float Side=Friend ? .1803f:-.1803f;
                const int J=Friend ? 5:9;
                const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                const auto Elbow=Get(B.data(),J+1).Point({Side,1.093f,-.005f});
                const auto Wrist=Get(B.data(),J+2).Point({Side,.838f,-.005f});
                assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                double FrontGap=1.e4,BackGap=1.e4;
                double U=0.,W=0.;
                for (const auto& P:Rig.Parts[PosadkaRig::Body].Rest)
                {
                    if (P.P.Y<.56f || P.P.Y>.82f || std::abs(P.P.X)<.09f || (P.P.X>0.f)!=Friend) continue;
                    const auto R0=(PosadkaRig::Bone(B.data(),P).Point(P.P)+H.Centre*(-1.f))*100.f;
                    const double X0=H.Forward.Dot(R0),Y0=H.Right.Dot(R0),Z0=H.Up.Dot(R0);
                    if (std::abs(Y0)>7.14 || std::abs(Z0)>3.16) continue;
                    if (X0>0.) BackGap=std::min(BackGap,X0-.285);
                    else if (FrontGap>-X0-.41)
                    {
                        FrontGap=-X0-.41;U=Y0;W=Z0;
                    }
                }
                assert(FrontGap>-.01 && BackGap>-.01);
                Back=std::max(Back,std::abs(BackGap));
                if (Friend)
                {
                    assert(U< -3.5 && U> -4.5);
                    ++Tape;
                    Front=std::max(Front,std::abs(FrontGap));
                }
                else if (X::Touch(V)==1.f)
                {
                    // Кнопка выступает над стеклом на 0,04 см.
                    assert(std::hypot(U-4.18,W-1.11)<.21);
                    assert(X::Visible(V,X::QuietScreen) || X::Visible(V,X::Dial));
                    Front=std::max(Front,std::abs(FrontGap-.04));
                    ++Taps;
                }
                else if (X::Touch(V)==0.f)
                {
                    assert(U>5. && W>2.4);
                    Hover=std::max(Hover,FrontGap);
                }
            }
            V.Advance(1./Hz,V.Now==X::Phase::Choice ? 1+Plan/2:0,Plan%2 && V.Window() && V.T>=1.21);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f\n",Hz,int(V.Muted),V.Pick,Frames,Taps,Tape,Front,Back,Framing,Bounds,Hover);
        assert(Taps>0 && V.Muted==bool(Plan%2) && Tape==(Plan==3 ? 5*Hz:0));
        assert(Front<.01 && Back<.002 && Framing<.62 && Bounds<.9 && Hover<.81);
        std::fflush(stdout);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"hall","rooms","runner","phone","buzz","quiet","dial","ended","recorder"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I) Bytes+=Check(X::Set::Piece({},I),Names[I]);
    assert(Bytes<12*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    return 0;
}
