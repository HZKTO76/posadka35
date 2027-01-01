// №75. Проверка сеток и точек контакта двух героев на исходных P35H.
#include "../Source/Posadka35/PosadkaPierSet.h"
#include "../Source/Posadka35/PosadkaPierStage.h"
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


namespace X=PosadkaPier;
using PosadkaRig::Vec;

void RigChecks(const StarletReview::Cast& R)
{
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,injury,mechanic,boat,frames,cast_frames,contact_frames,ring_throw_gap_cm,ring_grip_gap_cm,help_gap_cm,phone_gap_cm,tow_gap_cm,portrait_limit,throw_limit,wrist_degrees");
    for (int Hz:{30,60,120}) for (bool Hurt:{false,true}) for (bool Helper:{false,true})
    {
        X::Take V;
        V.Hurt=Hurt; V.Mechanic=Helper; V.Rope=true; V.UnderDeck=!Helper; V.LastCall=Helper;
        V.Cut(X::Phase::Entry);
        double Cast=0.,Grip=0.,Help=0.,Phone=0.,Tow=0.,Framing=0.,Throw=0.,Angle=0.;
        int Flights=0,Holds=0,Count=0;
        while (!V.Ready())
        {
            assert(++Count<Hz*36);
            const auto Shot=X::Camera(V);
            assert(Shot.Cut>=648 && Shot.Cut<661);
            if (V.Now==X::Phase::Cast)
            {
                const auto Q=X::Place(V,X::Buoy);
                Throw=std::max(Throw,Frame(Shot,{Q.X,Q.Y,Q.Z}));
                if (V.Ring.Now==PosadkaLifebuoy::Phase::Air) ++Flights;
            }
            std::vector<Point> Fingers;
            double Between=1.e5;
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
                    const double C=std::cos(A.Yaw*Pi/180.),S=std::sin(A.Yaw*Pi/180.);
                    const auto Q=P.UE(100);
                    return Point{A.X+Q.X*C-Q.Y*S,A.Y+Q.X*S+Q.Y*C,A.Z+Q.Z};
                };
                const int K=Shot.Cut;
                if (K==656)
                {
                    // Проверяем и первые кадры подхода, когда кисти ещё не встретились.
                    const auto E=Global(Get(B.data(),4).Point((Rig.Centers[0]+Rig.Centers[1])*.5f));
                    assert(Frame(Shot,{E.X,E.Y,E.Z+13.})<.97);
                    assert(Frame(Shot,{E.X,E.Y,E.Z-13.})<.97);
                    const auto H=X::HandOff(V);
                    assert(Frame(Shot,{H.X,H.Y,H.Z})<.86);
                }
                if (Friend ? (K==649 || K==652 || K==658 || K==660):(K==648 || K==654 || K==659))
                    for (auto Q:Rig.Centers)
                        Framing=std::max(Framing,Frame(Shot,Global(Get(B.data(),4).Point(Q))));
                for (int J:{0,1})
                {
                    const float Side=J ? -.1803f:.1803f;
                    const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                    const auto Elbow=Get(B.data(),6+4*J).Point({Side,1.093f,-.005f});
                    const auto Wrist=Get(B.data(),7+4*J).Point({Side,.838f,-.005f});
                    if (K==656 && X::LocalTime(V)>.81f && J==int(!Friend))
                    {
                        const auto Hand=Get(B.data(),7+4*J).Point({Side,.723f,-.005f});
                        const float Cos=(Hand+Wrist*(-1.f)).Unit().Dot((Wrist+Elbow*(-1.f)).Unit());
                        Angle=std::max(Angle,std::acos(std::clamp(double(Cos),-1.,1.))*180./Pi);
                    }
                    assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                    assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                }
                // Проверяем позу после скиннинга. Зазор до поверхности, а не
                // до заданной IK-цели. У телефона следим и за проникновением.
                const bool Lifting=K==656 && X::LocalTime(V)>.81f;
                const bool Throwing=!Friend && K==651 && V.Ring.Now==PosadkaLifebuoy::Phase::Aim;
                const bool Held=Friend && K==652 && V.T>1.;
                const bool Filming=!Friend && K==657;
                const bool Pulling=!Friend && K==654 && V.Pick==2;
                if (!Lifting && !Throwing && !Held && !Filming && !Pulling) continue;
                const auto P=Lifting ? X::HandOff(V):X::Place(V,Filming ? X::Phone:Pulling ? X::TowLoop:X::Buoy);
                const double Az=X::Turn(V,X::Phone)*Pi/180.,El=X::Pitch(V,X::Phone)*Pi/180.;
                double Best[]={1.e5,1.e5};
                for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
                {
                    const bool Left=U.P.X>0.f;
                    if (U.P.Y<.56f || U.P.Y>.82f || std::abs(U.P.X)<.09f) continue;
                    if (!Filming && Left!=(Held || Pulling || (Lifting && Friend))) continue;
                    const auto Q=Global(PosadkaRig::Bone(B.data(),U).Point(U.P));
                    const double Dx=Q.X-P.X,Dy=Q.Y-P.Y,Dz=Q.Z-P.Z;
                    if (Lifting)
                    {
                        // Ладони до первой фаланги. Кончики не должны
                        // скрывать отсутствие реального обхвата.
                        if (U.P.Y<.69f || U.P.Y>.818f) continue;
                        if (Dx*Dx+Dy*Dy+Dz*Dz>100.) continue;
                        if (!Friend) Fingers.push_back(Q);
                        else for (auto Tip:Fingers)
                        {
                            const auto D=Minus(Tip,Q);
                            Between=std::min(Between,Dot(D,D));
                        }
                        continue;
                    }
                    double D;
                    if (Filming)
                    {
                        const double W=Dx*std::cos(Az)+Dy*std::sin(Az);
                        const double L=Dy*std::cos(Az)-Dx*std::sin(Az);
                        D=std::max({std::abs(W*std::cos(El)+Dz*std::sin(El))-.425,
                                    std::abs(L)-7.5,std::abs(Dz*std::cos(El)-W*std::sin(El))-3.65});
                    }
                    else if (Pulling) D=std::max({std::abs(Dx-2.)-9.,std::abs(Dy)-4.,std::abs(Dz-43.)-2.});
                    else D=std::hypot(std::hypot(Dx,Dy)-29.,Dz*6.8/6.68)-6.8;
                    Best[Left]=std::min(Best[Left],D);
                }
                if (Throwing) Cast=std::max(Cast,std::abs(Best[0]));
                if (Held) {Grip=std::max(Grip,std::abs(Best[1]));++Holds;}
                if (Filming)
                {
                    assert(Best[0]>=0. && Best[1]>=0.);
                    Phone=std::max({Phone,Best[0],Best[1]});
                }
                if (Pulling) Tow=std::max(Tow,std::abs(Best[1]));
                if (Lifting && Friend) Help=std::max(Help,std::sqrt(Between));
            }
            V.Advance(1./Hz,V.Now==X::Phase::Boat ? (Helper ? 2:1):0,
                      V.Now==X::Phase::Cast && V.Ring.InReach(Helper));
        }
        std::printf("%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f\n",
            Hz,int(Hurt),int(Helper),V.Pick,Count,Flights,Holds,Cast,Grip,Help,Phone,Tow,Framing,Throw,Angle);
        std::fflush(stdout);
        assert(!Hurt || (Flights>Hz*.7 && Holds>Hz));
        assert(Cast<.05 && Grip<.05 && Phone<.05 && Tow<.05 && Help<.4);
        assert(Framing<.82 && Throw<.90);
        assert(Angle<56.);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"pontoon","shore","sky","wing","pier","boat","water","buoy","tow","phone","foam",
        "cord480","cord240","cord120","cord60","cord30","cord15","cord7","cord3","knot"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I)
        Bytes+=Check(X::Set::Piece({},I),Names[I]);
    assert(Bytes<10*1024*1024);
    X::Take V;V.Mechanic=true;
    Check(X::Set::Piece(V,X::BankSide),"shore_car");
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
    return 0;
}
