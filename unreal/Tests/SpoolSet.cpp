// №78. Проверка сеток и точек контакта двух героев на исходных P35H.
#include "../Source/Posadka35/PosadkaSpoolSet.h"
#include "../Source/Posadka35/PosadkaSpoolStage.h"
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
double Frame(const PosadkaFirst::Shot& C,Point P,bool AboveHint=false)
{
    const Point Eye{C.Eye.X,C.Eye.Y,C.Eye.Z};
    const auto Forward=Unit(Minus({C.Target.X,C.Target.Y,C.Target.Z},Eye));
    const auto Right=Unit({-Forward.Y,Forward.X,0.});
    const auto Up=Cross(Forward,Right);
    const auto D=Minus(P,Eye);
    const double Depth=Dot(D,Forward);
    assert(Depth>10.);
    const double Half=Depth*std::tan(C.Fov*Pi/360.);
    if (AboveHint)
    {
        // PosadkaSpoolHud. Предупреждение поднимает панель до H−193.
        // На 720 логических строках оставляем ещё 8 под площадкой кнопки.
        for (double Aspect:{4./3.,16./10.,16./9.,21./9.,2.39})
            assert(360.-360.*Aspect*Dot(D,Up)/Half<720.-193.-8.);
    }
    return std::max(std::abs(Dot(D,Right)),2.39*std::abs(Dot(D,Up)))/Half;
}


namespace X=PosadkaSpool;
using PosadkaRig::Vec;

void RigChecks(const StarletReview::Cast& R)
{
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,plan,frames,contact_frames,key_gap_cm,hover_cm,wrist_deg,portrait_limit,deck_limit,left_deg,right_deg,adjacent_cm,ear_cm");
    for(int Hz:{30,60,120}) for(int Plan=1;Plan<=6;++Plan)
    {
        X::Take V;V.Recorded=Plan%2==1;V.Engineer=Plan>=5;
        V.Cut(X::Phase::Entry);
        int Frames=0,Taps=0;
        double Gap=0.,Framing=0.,Bounds=0.,Angle=0.,Hover=0.,Time=0.,NearKey=1.e4,Ear=0.;
        while (!V.Ready())
        {
            assert(++Frames<Hz*36);
            const auto Shot=X::Camera(V);
            assert(Shot.Cut>=699 && Shot.Cut<=712);
            assert(!(X::Visible(V,X::SourceCard) && X::Visible(V,X::VoiceLine)));
            for (int I=0;I<9;++I)
            {
                const double L=X::Dimmer(V,I);
                assert(L>=0. && L<1.01);
            }
            const double T=X::RunTime(V);
            assert(T+1.e-6>=Time && T-Time<=1./Hz+.0001);
            Time=T;
            const double Left=X::Turn(V,X::Supply)*X::LeftRadius,Right=X::Turn(V,X::TakeUp)*X::RightRadius;
            assert(std::abs(Left-Right)<1.e-6 && std::abs(Left*Pi/180.+4.76*T)<1.e-6);
            const auto Q=X::Place(V,X::CueKey);
            if (V.Now==X::Phase::Listen)
            {
                for (double XOffset:{-2.21,2.21}) for (double YOffset:{-3.1,3.1})
                    assert(Frame(Shot,{Q.X+XOffset,Q.Y+YOffset,Q.Z+1.824},true)<1.);
                for (const auto I:{X::Supply,X::TakeUp,X::CueKey,X::Marker})
                {
                    const auto K=X::Place(V,I);
                    Bounds=std::max(Bounds,Frame(Shot,{K.X,K.Y,K.Z+1.}));
                }
                assert(X::Visible(V,X::Marker)==V.Caught);
                assert(X::Visible(V,X::SourceCard)==(V.Pick!=3));
                assert(X::Visible(V,X::VoiceLine)==(V.Pick==3));
                if (!V.Caught) assert(X::Press(V)==0.);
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
                if (X::Speaking(V,Friend) && Shot.Cut!=704)
                    for (auto P:Rig.Centers)
                    {
                        const auto Eye=Get(B.data(),4).Point(P).UE(100);
                        Framing=std::max(Framing,Frame(Shot,{A.X+Eye.X,A.Y+Eye.Y,Eye.Z}));
                    }
                if (!Friend && V.Now==X::Phase::After && V.T>=1.71 && V.T<=4.62 && Frames%(Hz/6)==0)
                {
                    std::vector<Vec> Rim;
                    for (const auto& P:Rig.Parts[PosadkaRig::Face].Rest)
                        if (P.P.X<-.074f && P.P.Y>=1.575f && P.P.Y<=1.677f)
                            Rim.push_back(Get(B.data(),4).Point(P.P));
                    double D=1.e5;
                    for (const auto& P:Rig.Parts[PosadkaRig::Body].Rest)
                    {
                        if (P.P.X>-.09f || P.P.Y<.56f || P.P.Y>.82f) continue;
                        const auto Palm=PosadkaRig::Bone(B.data(),P).Point(P.P);
                        if (Palm.Y<1.53f) continue;
                        for (const auto& R0:Rim) D=std::min(D,double((Palm+R0*(-1.f)).Size2()));
                    }
                    Ear=std::max(Ear,std::sqrt(D)*100.);
                }
                if (!Friend || V.Now!=X::Phase::Listen) continue;
                const auto Shoulder=Get(B.data(),2).Point({.1803f,1.383f,-.005f});
                const auto Elbow=Get(B.data(),6).Point({.1803f,1.093f,-.005f});
                const auto Wrist=Get(B.data(),7).Point({.1803f,.838f,-.005f});
                const auto Hand=Get(B.data(),7).Point({.1803f,.723f,-.005f});
                assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                const float Cos=(Hand+Wrist*(-1.f)).Unit().Dot((Wrist+Elbow*(-1.f)).Unit());
                Angle=std::max(Angle,std::acos(std::clamp(double(Cos),-1.,1.))*180./Pi);
                double Nearest=1.e5;
                for (const auto& P:Rig.Parts[PosadkaRig::Body].Rest)
                {
                    if (P.P.Y<.56f || P.P.Y>.82f || P.P.X<.09f) continue;
                    const auto H=PosadkaRig::Bone(B.data(),P).Point(P.P).UE(100);
                    const double X0=A.X+H.X-Q.X,Y0=A.Y+H.Y-Q.Y,Z0=H.Z-Q.Z;
                    const double D=std::max({std::abs(X0)-2.21,std::abs(Y0)-3.1,Z0-1.824});
                    Nearest=std::min(Nearest,D);
                    if (std::abs(X0)<2.43 && std::abs(std::abs(Y0)-7.25)<3.33)
                        NearKey=std::min(NearKey,H.Z-109.378);
                }
                assert(Nearest>=-.01);
                if (X::Tap(V)==1.f)
                {
                    Gap=std::max(Gap,std::abs(Nearest));
                    if (X::Press(V)==1.) ++Taps;
                }
                if (X::Tap(V)==0.f) Hover=std::max(Hover,Nearest);
            }
            V.Advance(1./Hz,V.Now==X::Phase::Choice && V.T>1.58 ? (Plan+1)/2:0,V.Window() && Plan%2 && V.T>=1.79);
        }
        assert(V.Pick==(Plan+1)/2 && V.Caught==bool(Plan%2) && X::Camera(V).Cut==713);
        std::printf("%d,%d,%d,%d,%.4f,%.4f,%.2f,%.4f,%.4f,%.3f,%.3f,%.4f,%.4f\n",Hz,Plan,Frames,Taps,Gap,Hover,Angle,
            Framing,Bounds,X::Turn(V,X::Supply),X::Turn(V,X::TakeUp),NearKey,Ear);
        std::fflush(stdout);
        assert((Taps>0)==V.Caught);
        assert(Gap<.005 && Hover>3.49 && Hover<3.51 && NearKey>.45);
        assert(Ear<.34 && Framing<.67 && Bounds<.70 && Angle<44.);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"room","desk","deck","cell","dyusha","engineer","cue","supply","takeup","marker"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I) Bytes+=Check(X::Set::Piece({},I),Names[I]);
    assert(Bytes<12*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    return 0;
}
