// №76. Проверка сеток и точек контакта двух героев на исходных P35H.
#include "../Source/Posadka35/PosadkaSilenceSet.h"
#include "../Source/Posadka35/PosadkaSilenceStage.h"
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


namespace X=PosadkaSilence;
using PosadkaRig::Vec;

void RigChecks(const StarletReview::Cast& R)
{
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,hurt,motor,choice,family,frames,key_frames,slider_frames,pull_frames,key_gap_cm,fader_gap_cm,plug_gap_cm,portrait_limit,desk_limit,wrist_key,wrist_slider,wrist_plug");
    using X::Phase;
    for (int Hz:{30,60,120}) for (int Plan=0;Plan<5;++Plan)
    {
        X::Take V;
        V.Hurt=Plan%2==0;
        V.Towed=Plan==1 || Plan==2; V.Motor=V.Towed ? 2:1;
        V.Mechanic=Plan!=3;V.Family=Plan==2;V.LastCall=Plan!=0;
        V.Cut(Phase::Entry);
        int Count=0,Keys=0,Slides=0,Pulls=0;
        double KeyGap=0.,SliderGap=0.,CableGap=0.,Framing=0.,DeskFrame=0.,WK=0.,WS=0.,WP=0.;
        while (!V.Ready())
        {
            assert(++Count<Hz*35);
            const auto Shot=X::Camera(V);
            const int K=Shot.Cut;
            assert(K>=662 && K<678);
            if (K==663)
                for (double Z:{34.,170.}) assert(Frame(Shot,{112.,-225.,Z})<.96);
            if (K==666)
            {
                assert(Shot.Target.X>Shot.Eye.X && Shot.Eye.Y==Shot.Target.Y);
                for (int I:{X::Fader,X::KeyOne,X::KeyTwo})
                {
                    const auto P=X::Place(V,I);
                    DeskFrame=std::max(DeskFrame,Frame(Shot,{P.X,P.Y,P.Z}));
                }
            }
            if (K==671)
            {
                const auto Plug=X::Place(V,X::Plug);
                assert(X::Live(V)==(X::PullTime(V)<.35f));
                if (X::Live(V))
                    assert(Plug.X-3.12<=92.381 && Plug.Y==18.);
                else
                    assert(Plug.X-3.12>=92.379);
            }
            assert(V.Towed==X::Visible(V,X::Tow));
            assert(V.Mechanic==X::Visible(V,X::Phone));
            assert(!(X::Visible(V,X::LampOne) && X::Visible(V,X::LampTwo)));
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
                const auto Global=[&](Vec P)
                {
                    const auto Q=P.UE(100);
                    const double Sign=Friend ? -1.:1.;
                    return Point{A.X+Q.X*Sign,A.Y+Q.Y*Sign,A.Z+Q.Z};
                };
                if ((K==662 || K==664 || K==665 || K==668 || K==669 || K>=674) && X::Speaking(V,Friend))
                    for (auto Q:Rig.Centers)
                        Framing=std::max(Framing,Frame(Shot,Global(Get(B.data(),4).Point(Q))));
                const bool Key=!Friend && K==666 && V.Monitor && V.T>.076 && V.T<.289;
                const bool Slide=!Friend && K==666 && V.Monitor==V.Motor && V.T>.53;
                const bool Cord=Friend && K==671 && X::LocalTime(V)>.035f;
                const bool Left=Cord || V.Monitor==1;
                for (int J:{0,1})
                {
                    const float Side=J ? -.1803f:.1803f;
                    const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                    const auto Elbow=Get(B.data(),6+4*J).Point({Side,1.093f,-.005f});
                    const auto Wrist=Get(B.data(),7+4*J).Point({Side,.838f,-.005f});
                    const auto Hand=Get(B.data(),7+4*J).Point({Side,.723f,-.005f});
                    assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                    assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                    if ((J==0)==Left && (Key || Slide || Cord))
                    {
                        auto& Angle=Cord ? WP:Key ? WK:WS;
                        const float Cos=(Hand+Wrist*(-1.f)).Unit().Dot((Wrist+Elbow*(-1.f)).Unit());
                        Angle=std::max(Angle,std::acos(std::clamp(double(Cos),-1.,1.))*180./Pi);
                    }
                }
                if (!Key && !Slide && !Cord) continue;
                const auto P=X::Place(V,Cord ? X::Plug:Slide ? X::Fader:Left ? X::KeyOne:X::KeyTwo);
                double Nearest=1.e5,Top=1.e5,Bottom=1.e5;
                for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
                {
                    if (U.P.Y<.56f || U.P.Y>.82f || std::abs(U.P.X)<.09f || (U.P.X>0.f)!=Left) continue;
                    const auto Q=Global(PosadkaRig::Bone(B.data(),U).Point(U.P));
                    const double Dx=Q.X-P.X,Dy=Q.Y-P.Y,Dz=Q.Z-P.Z;
                    const double D=Cord ? std::max(std::abs(Dx-4.94)-2.65,std::hypot(Dy,Dz)-1.61):
                        std::max({std::abs(Dx)-(Slide ? 1.69:3.55),std::abs(Dy)-(Slide ? 2.41:4.4),Dz-(Slide ? 2.8:1.41)});
                    Nearest=std::min(Nearest,D);
                    // Левая кисть держит втулку с двух сторон.
                    if (Cord && Dy>.8 && U.P.Y<.69f) Top=std::min(Top,D);
                    if (Cord && Dy<-.8 && U.P.Y>.69f) Bottom=std::min(Bottom,D);
                }
                if (Key) {KeyGap=std::max(KeyGap,std::abs(Nearest));++Keys;}
                if (Slide) {SliderGap=std::max(SliderGap,std::abs(Nearest));++Slides;}
                if (Cord)
                {
                    CableGap=std::max({CableGap,std::abs(Nearest),std::abs(Top),std::abs(Bottom)});
                    ++Pulls;
                }
            }
            const int N=V.Now==Phase::Choice ? (Plan==4 ? 2 : std::min(3,Plan+1)):
                V.Now!=Phase::Listen ? 0:!V.Monitor ? 3-V.Motor:V.Monitor!=V.Motor && V.T>.52 ? V.Motor:0;
            V.Advance(1./Hz,N,V.Now==Phase::Listen && V.Monitor==V.Motor && V.T>.58);
        }
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f\n",
            Hz,int(V.Hurt),V.Motor,V.Pick,int(V.Family),Count,Keys,Slides,Pulls,KeyGap,SliderGap,CableGap,
            Framing,DeskFrame,WK,WS,WP);
        std::fflush(stdout);
        assert(KeyGap<.01 && SliderGap<.01 && CableGap<.01);
        assert(Framing<.68 && DeskFrame<.70);
        assert(WK<50. && WS<44. && WP<60.);
        assert(Keys>.3*Hz && Slides>.8*Hz && (V.Pick!=2 || Pulls>Hz*2));
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"garage","desk","keys","headset","phone","tow","key1","key2",
        "lamp1","lamp2","fader","plug"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I) Bytes+=Check(X::Set::Piece({},I),Names[I]);
    assert(Bytes<12*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    return 0;
}
