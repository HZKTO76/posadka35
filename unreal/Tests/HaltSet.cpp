#include "HaltReview.h"
// №79. Проверка сеток и точек контакта двух героев на исходных P35H.
#include "../Source/Posadka35/PosadkaHaltBody.h"
#include "../Source/Posadka35/PosadkaHaltStage.h"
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


namespace X=PosadkaHalt;
using PosadkaRig::Vec;

// Сравнить верх рукава и пальцев с нижней поверхностью ладони.
// Считаем глубину двух сеток на общих лучах сетки 1 мм.
struct Screen
{
    static constexpr int W=240;
    std::vector<float> Top;
    double X0,Y0;
    explicit Screen(Point P):Top(W*W,-1000.f),X0(P.X-12.),Y0(P.Y-12.){}
    void Add(Point A,Point B,Point C,double Sign)
    {
        const int X=int(std::ceil(10.*(std::min({A.X,B.X,C.X})-X0)));
        const int Y=int(std::ceil(10.*(std::min({A.Y,B.Y,C.Y})-Y0)));
        const int U=int(std::floor(10.*(std::max({A.X,B.X,C.X})-X0)));
        const int V=int(std::floor(10.*(std::max({A.Y,B.Y,C.Y})-Y0)));
        if (X>=W || Y>=W || U<0 || V<0) return;
        B=Minus(B,A);C=Minus(C,A);
        const double D=B.X*C.Y-B.Y*C.X;
        if (std::abs(D)<1.e-9) return;
        for (int I=std::max(0,X);I<=std::min(W-1,U);++I)
        for (int J=std::max(0,Y);J<=std::min(W-1,V);++J)
        {
            const double H=X0+.1*I-A.X,K=Y0+.1*J-A.Y;
            const double L=(H*C.Y-K*C.X)/D,R=(K*B.X-H*B.Y)/D;
            if (L<0. || R<0. || L+R>1.) continue;
            auto& Z=Top[J*W+I];
            Z=std::max(Z,float(Sign*(A.Z+B.Z*L+C.Z*R)));
        }
    }
};
double Clearance(const X::Take& V,const PosadkaRig::Model& Rig,const float* Bones,bool Friend)
{
    const auto Q=Friend ? X::Contact(V):X::Shoulder(V,47.,-16.,13.);
    Screen Actor({Q.X,Q.Y,Q.Z}),Anton({Q.X,Q.Y,Q.Z});
    const auto Mark=X::Where(V,Friend);
    const double A=Mark.Yaw*Pi/180.;
    const auto& Body=Rig.Parts[PosadkaRig::Body];
    std::vector<Point> Hands(Body.Rest.size());
    for (size_t I=0;I<Body.Rest.size();++I)
    {
        const auto& P=Body.Rest[I];
        if (P.P.Y<.56f || P.P.Y>.84f || P.P.X*(Friend ? 1:-1)<.08f) continue;
        const auto H=PosadkaRig::Bone(Bones,P).Point(P.P).UE(100);
        Hands[I]={Mark.X+H.X*std::cos(A)-H.Y*std::sin(A),Mark.Y+H.X*std::sin(A)+H.Y*std::cos(A),Mark.Z+H.Z};
    }
    for (size_t I=0;I<Body.Index.size();I+=3)
    {
        const auto* Ix=Body.Index.data()+I;
        auto P=Hands[Ix[0]],B=Hands[Ix[1]],C=Hands[Ix[2]];
        if (P.Z>1. && B.Z>1. && C.Z>1.) Actor.Add(P,B,C,-1.);
    }
    static const auto Coat=X::Part({},X::Jacket),Palm=X::Part({},X::Knuckle);
    for (int I:{X::Knuckle,X::Jacket})
    {
        const auto& M=I==X::Knuckle ? Palm:Coat;
        const double D=X::Pitch(V,I)*Pi/180.,S=std::sin(D),C=std::cos(D);
        const auto O=X::Place(V,I);
        const auto World=[&](size_t J)->Point
        {
            const auto& P=M.Vertices[M.Indices[J]].Position;
            return {O.X+P[1],O.Y-P[0]*C+P[2]*S,O.Z+P[0]*S+P[2]*C};
        };
        for (size_t J=0;J<M.Indices.size();J+=3) Anton.Add(World(J),World(J+1),World(J+2),1.);
    }
    double Gap=1.e4;
    for (size_t I=0;I<Actor.Top.size();++I)
        Gap=std::min(Gap,double(-Actor.Top[I]-Anton.Top[I]));
    return Gap;
}
void RigChecks(const StarletReview::Cast& R)
{
    using PosadkaReunion::Gesture::Get;
    std::puts("hz,plan,frames,eyes_limit,ticket_limit,wrist_deg,hand_min_cm,hand_max_cm,shoulder_min_cm,shoulder_max_cm,probes,tap1_mm,tap2_mm,max_downturn,head_limit,entry_heads,entry_hands,reply_heads,reply_hands,turn_rad,nod_rad");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=6;++Plan)
    {
        auto N=HaltReview::Start(Plan);
        int Probes=0;
        double Palm[2]={100.,100.};
        float MaxDrop=0.f;
        double Heads=0.,Hands=0.,ReplyHeads=0.,ReplyHands=0.;
        double Turn=10.,Before=0.,Dip=0.,After=0.;
        int Samples=0;
        double Crown=0.,Framing=0.,Ticket=0.,WristAngle=0.,Low=100.,High=-100.,Back=100.,Far=-100.;
        for (int I=0;I<Hz*HaltReview::Length;++I)
        {
            const auto& V=N.Halt;
            const auto Shot=X::Camera(V);
            assert((Shot.Cut>=715 && Shot.Cut<=730) || (Shot.Cut>=1791 && Shot.Cut<=1794));
            if (Shot.Cut==1791)
            {
                assert(V.Pick==1 && V.Now==X::Phase::Source);
                assert(Frame(Shot,{294.,22.,98.})<.86);
            }
            if (Shot.Cut==1792 || Shot.Cut==1793)
            {
                const auto M=X::Where(V,false);
                assert(V.Pick==1 && Frame(Shot,{M.X,M.Y,120.})<.70);
            }
            if (Shot.Cut==724)
            {
                const auto FocusPoint=X::Contact(V);
                assert(Frame(Shot,{FocusPoint.X,FocusPoint.Y,FocusPoint.Z})<.90);
            }
            if (Shot.Cut==727 || Shot.Cut==1794)
            {
                const auto P=X::Slip(V);
                for (int Y:{-7,7}) for (int D:{-3,3})
                {
                    const auto W=P.Point({double(D),double(Y),0.});
                    Ticket=std::max(Ticket,Frame(Shot,{W.X,W.Y,W.Z}));
                }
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
                assert(Cue.Smile==0.f && Cue.Downturn>=0.f && Cue.Downturn<=1.f);
                assert(Friend ? Cue.Downturn>=.78f:Cue.Downturn==0.f);
                MaxDrop=std::max(MaxDrop,Cue.Downturn);
                if ((X::Speaking(V,Friend) && Shot.Cut!=720 && Shot.Cut!=727 && Shot.Cut!=1791 && Shot.Cut!=1792 && Shot.Cut!=724 && Shot.Cut!=1794) || Shot.Cut==730 || (Shot.Cut==725 && !Friend))
                    for (const auto P:Rig.Centers)
                    {
                        const auto Eye=Get(B.data(),4).Point(P).UE(100);
                        const double Z=A.Yaw*Pi/180.;
                        Framing=std::max(Framing,Frame(Shot,{A.X+Eye.X*std::cos(Z)-Eye.Y*std::sin(Z),
                            A.Y+Eye.X*std::sin(Z)+Eye.Y*std::cos(Z),Eye.Z+A.Z}));
                    }
                // От «Я за врачом» до первого шага. Проверяем взгляд по
                // осям обеих голов в мире и ответ Утюга по наклону головы.
                const bool Pair=Shot.Cut==721 && V.Pick==1 && V.T<=4.15;
                if (Pair)
                {
                    const auto Head=Get(B.data(),4);
                    const auto Aim=(Head.Point({0,0,1})+Head.Point({})*(-1)).UE();
                    const double Pitch=std::asin(Aim.Z);
                    if (V.T>=3.75 && V.T<4.05)
                    {
                        const double Yaw=std::atan2(Aim.Y,Aim.X)+A.Yaw*Pi/180.;
                        Turn=std::min(Turn,Friend ? -Yaw:Yaw);
                        ++Samples;
                    }
                    if (Friend)
                    {
                        if (V.T<=3.79) Before=Pitch;
                        else if (V.T<=4.01) Dip=Pitch;
                        else After=Pitch;
                    }
                }
                if (Shot.Cut==715 || Pair || (!Friend && (Shot.Cut==1792 || Shot.Cut==1793)))
                {
                    // Одна видимая точка на груди не исключает обрезанного лба.
                    const double Z=A.Yaw*Pi/180.;
                    const double C=std::cos(Z),S=std::sin(Z);
                    const auto Limit=[&](const auto& P)
                    {
                        const auto H=PosadkaRig::Bone(B.data(),P).Point(P.P).UE(100);
                        return Frame(Shot,{A.X+H.X*C-H.Y*S,A.Y+H.X*S+H.Y*C,H.Z+A.Z});
                    };
                    auto& Top=Pair ? ReplyHeads:Shot.Cut==715 ? Heads:Crown;
                    for (const auto Layer:{PosadkaRig::Face,PosadkaRig::Hair})
                        for (const auto& P:Rig.Parts[Layer].Rest)
                            Top=std::max(Top,Limit(P));
                    // Во время касания до склейки с лицом Утюга должны
                    // помещаться обе работающие кисти, вплоть до ногтей.
                    if ((Shot.Cut==715 && V.T>=2.60) || (Pair && V.T<=3.53))
                        for (const auto& P:Rig.Parts[PosadkaRig::Body].Rest)
                        {
                            const int K=P.Joint[std::max_element(P.Weight,P.Weight+4)-P.Weight];
                            if (Friend ? K==7 || K==8 || K==21 || K==23:K==11 || K==12 || K==22 || K==24)
                            {
                                auto& Bound=Pair ? ReplyHands:Hands;
                                Bound=std::max(Bound,Limit(P));
                            }
                        }
                }
                const int Arm=Friend ? 5:9;
                const float Side=Friend ? .1803f:-.1803f;
                const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                const auto Elbow=Get(B.data(),Arm+1).Point({Side,1.093f,-.005f});
                const auto Wrist=Get(B.data(),Arm+2).Point({Side,.838f,-.005f});
                const auto Hand=Get(B.data(),Arm+2).Point({Side,.723f,-.005f});
                assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Wrist+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
                const float Cos=(Hand+Wrist*(-1.f)).Unit().Dot((Wrist+Elbow*(-1.f)).Unit());
                WristAngle=std::max(WristAngle,std::acos(std::clamp(double(Cos),-1.,1.))*180./Pi);
                const bool Tap=X::Touch(V)>.94;
                if ((V.Now==X::Phase::Lift && I%(Hz/5)==0) || (V.Now==X::Phase::Listen && (Tap || (4*I)%Hz<4)))
                {
                    const auto G=Clearance(V,Rig,B.data(),Friend);
                    if (Friend && X::Touch(V)>.995)
                    {
                        assert(G>=0 && G<.12);
                        auto& Gap=Palm[V.T<1.3 ? 0:1];
                        Gap=std::min(Gap,G*10.);
                    }
                    if (Friend) {Low=std::min(Low,G);High=std::max(High,G);++Probes;}
                    else if (V.Now==X::Phase::Listen && V.Pick==1)
                    {
                        // За врачом ушёл Царёв. Утюг продолжает поддерживать Антона.
                        assert(G>1.);
                    }
                    else {Back=std::min(Back,G);Far=std::max(Far,G);}
                }
            }
            HaltReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%.4f,%.4f,%.3f,%.4f,%.4f,%.4f,%.4f,%d,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",Hz,Plan,Hz*HaltReview::Length,Framing,Ticket,WristAngle,Low,High,Back,Far,Probes,
                    Palm[0]==100. ? -1.:Palm[0],Palm[1]==100. ? -1.:Palm[1],MaxDrop,Crown,Heads,Hands,ReplyHeads,ReplyHands,Samples ? Turn:0.,Before-Dip);
        assert(Heads>0. && Heads<.94 && Hands>0. && Hands<.94);
        assert(MaxDrop>.95f);
        for (double Gap:Palm) assert(Plan>=5 ? Gap>=0. && Gap<1.2:Gap==100.);
        std::fflush(stdout);
        if (Plan<=2)
        {
            assert(Samples>=Hz/2 && Turn>.75 && Turn<1.30);
            assert(Before-Dip>.09 && After-Dip>.04);
            assert(ReplyHeads>0. && ReplyHeads<.94 && ReplyHands>0. && ReplyHands<.94);
        }
        else assert(!Samples && ReplyHeads==0. && ReplyHands==0.);
        assert(Plan<=2 ? Crown>0. && Crown<.92:Crown==0.);
        assert(Framing<.86 && Ticket<.73 && WristAngle<70 && Low>=0 && High<.45 &&
               Back>=0 && Far<.70 && Probes>=30);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"room","cot","ticket","legs","jacket","hand","stub","door","lever"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I) Bytes+=Check(X::Part({},I),Names[I]);
    assert(Bytes<14*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
}
