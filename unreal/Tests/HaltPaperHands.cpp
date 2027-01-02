// №79. Из unreal/: HaltPaperHands Content/PosadkaData UTUG.
// After 0..4 с. Минимум между треугольниками в см, в том числе рёбра.
// Пересечение поверхностей проверяется в каждом кадре, без интерполяции.
#include "PosadkaHaltBody.h"
#include "PosadkaHaltStage.h"
#include "PosadkaUtug.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace H=PosadkaHalt;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Cross;
Vec operator-(Vec A,Vec B){return A+B*(-1.f);}
using Triangle=std::array<Vec,3>;

struct Gap
{
    float D=1.e9f;
    Vec Point{};
    void Add(float Value,Vec P)
    {
        if (Value<D) {D=Value;Point=P;}
    }
    // Вершина или ребро против плоскости второй грани.
    void Face(const Triangle& A,const Triangle& B)
    {
        const auto N=Cross(B[1]-B[0],B[2]-B[0]);
        if (N.Size2()<1.e-14f) return;
        const auto Inside=[&](Vec P)
        {
            for (int J=0;J<3;++J)
                if (Cross(B[(J+1)%3]-B[J],P-B[J]).Dot(N)<0.f) return false;
            return true;
        };
        for (int I=0;I<3;++I)
        {
            const Vec P=A[I],Q=A[(I+1)%3];
            const float X=N.Dot(P-B[0]),Y=N.Dot(Q-B[0]);
            if (X*X<D*N.Size2() && Inside(P)) Add(X*X/N.Size2(),P);
            if (X*Y<0.f)
            {
                const Vec Hit=P+(Q-P)*(X/(X-Y));
                if (Inside(Hit)) Add(0.f,Hit);
            }
        }
    }
    void Test(const Triangle& A,const Triangle& B)
    {
        Face(A,B);Face(B,A);
        for (int I=0;I<3 && D>0.f;++I) for (int J=0;J<3;++J)
        {
            const auto P=A[I],Q=B[J],U=A[(I+1)%3]-P,V=B[(J+1)%3]-Q,R=P-Q;
            const float S=U.Size2(),T=V.Size2(),L=U.Dot(V),M=U.Dot(R),N=V.Dot(R);
            const float Det=S*T-L*L;
            const float X=Det>1.e-14f ? std::clamp((L*N-T*M)/Det,0.f,1.f):0.f;
            const float Y=std::clamp((L*X+N)/std::max(T,1.e-14f),0.f,1.f);
            const auto F=P+U*std::clamp((Y*L-M)/std::max(S,1.e-14f),0.f,1.f);
            Add((F-(Q+V*Y)).Size2(),F);
        }
    }
};

struct Box
{
    Vec Lo{1.e6f,1.e6f,1.e6f},Hi{-1.e6f,-1.e6f,-1.e6f};
    void Add(Vec P)
    {
        Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
        Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
    }
    float Distance(const Box& B) const
    {
        const auto A=Lo-B.Hi,C=B.Lo-Hi;
        return Vec{std::max({A.X,C.X,0.f}),std::max({A.Y,C.Y,0.f}),std::max({A.Z,C.Z,0.f})}.Size2();
    }
};

// Топология деревьев общая для всех поз, границы актёров обновляются после скиннинга.
struct Tree
{
    struct Node {Box Bounds;int Index,Right=-1;};
    std::vector<Node> Nodes;
    std::vector<std::array<int,3>> Faces;
    std::vector<Vec> Points;

    Triangle Get(int K) const
    {
        const auto& F=Faces[K];
        return {Points[F[0]],Points[F[1]],Points[F[2]]};
    }
    int Build(int First,int Last)
    {
        assert(First<Last);
        const int Id=int(Nodes.size());
        Box B;
        for (int I=First;I<Last;++I) for (Vec P:Get(I)) B.Add(P);
        Nodes.push_back({B,First});
        if (Last-First==1) return Id;
        const auto Span=B.Hi-B.Lo;
        const auto Key=[&](const auto& F)
        {
            const Vec P=Points[F[0]]+Points[F[1]]+Points[F[2]];
            return Span.X>std::max(Span.Y,Span.Z) ? P.X:Span.Y>Span.Z ? P.Y:P.Z;
        };
        const int Mid=(First+Last)/2;
        std::nth_element(Faces.begin()+First,Faces.begin()+Mid,Faces.begin()+Last,
            [&](const auto& A,const auto& C){return Key(A)<Key(C);});
        Build(First,Mid);
        Nodes[Id].Right=Build(Mid,Last);
        return Id;
    }
    void Refit()
    {
        if (Nodes.empty()) {Build(0,int(Faces.size()));return;}
        for (int I=int(Nodes.size())-1;I>=0;--I)
        {
            auto& N=Nodes[I];
            Box B;
            if (N.Right<0) for (Vec P:Get(N.Index)) B.Add(P);
            else
            {
                B=Nodes[I+1].Bounds;
                B.Add(Nodes[N.Right].Bounds.Lo);B.Add(Nodes[N.Right].Bounds.Hi);
            }
            N.Bounds=B;
        }
    }
    void Compare(const Tree& Other,Gap& G,int I=0,int J=0) const
    {
        const auto& A=Nodes[I];
        const auto& B=Other.Nodes[J];
        if (A.Bounds.Distance(B.Bounds)>=G.D) return;
        if (A.Right<0 && B.Right<0) G.Test(Get(A.Index),Other.Get(B.Index));
        else if (B.Right<0 || (A.Right>=0 && (A.Bounds.Hi-A.Bounds.Lo).Size2()>(B.Bounds.Hi-B.Bounds.Lo).Size2()))
        {
            Compare(Other,G,I+1,J);Compare(Other,G,A.Right,J);
        }
        else
        {
            Compare(Other,G,I,J+1);Compare(Other,G,I,B.Right);
        }
    }
    // В After Антон лежит без движения. Для билета оставляем координаты локальными.
    void Prop(const H::Take& V,int I,bool Local=false)
    {
        const auto M=H::Part(V,I);
        const auto O=H::Place(V,I);
        const double Y=H::Turn(V,I)*std::numbers::pi/180.,P=H::Pitch(V,I)*std::numbers::pi/180.;
        const int Offset=int(Points.size());
        for (const auto& U:M.Vertices)
        {
            const auto [X0,Y0,Z0]=U.Position;
            if (Local) {Points.push_back({float(X0),float(Y0),float(Z0)});continue;}
            const auto X=X0*std::cos(P)-Z0*std::sin(P);
            Points.push_back({float(O.X+X*std::cos(Y)-Y0*std::sin(Y)),float(O.Y+X*std::sin(Y)+Y0*std::cos(Y)),
                              float(O.Z+X0*std::sin(P)+Z0*std::cos(P))});
        }
        for (size_t K=0;K<M.Indices.size();K+=3)
            Faces.push_back({Offset+int(M.Indices[K]),Offset+int(M.Indices[K+1]),Offset+int(M.Indices[K+2])});
    }
};

struct Actor
{
    Tree Hand,Torso,Pad,Thumb,Free;
    bool Friend;
    Vec PriorWrist{},PriorElbow{},PriorAim{},PriorTwist{};
    void Reset(){PriorAim={};}
    const PosadkaRig::Section& Body;
    Actor(const PosadkaRig::Model& Rig,bool U):Friend(U),Body(Rig.Parts[PosadkaRig::Body])
    {
        Hand.Points.resize(Body.Rest.size());Torso.Points.resize(Body.Rest.size());
        const auto Group=[&](int I)
        {
            const auto& V=Body.Rest[I];
            const int K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            const bool Palm=Friend ? K==7 || K==8 || K==21 || K==23:K==11 || K==12 || K==22 || K==24;
            const bool Spare=Friend && (K==11 || K==12 || K==22 || K==24);
            return Palm ? 1:K<=3 ? 2:Spare ? 3:0;
        };
        for (size_t I=0;I<Body.Index.size();I+=3)
        {
            const int A=Body.Index[I],B=Body.Index[I+1],C=Body.Index[I+2];
            const int G=Group(A);
            if (!G || G!=Group(B) || G!=Group(C)) continue;
            (G==1 ? Hand:G==2 ? Torso:Free).Faces.push_back({A,B,C});
            if (G==1)
            {
                const auto& V=Body.Rest[A];
                const int K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
                (K==(Friend ? 23:24) ? Thumb:Pad).Faces.push_back({A,B,C});
            }
        }
    }
    // Независимо от руки проверяем обе стороны хвата в системе
    // координат билета. Индексы листа и перфорации не меняются.
    void Grip(const H::Take& V)
    {
        const auto W=H::Slip(V);
        const auto X=W.Vector({1,0,0}),Y=W.Vector({0,1,0}),Z=W.Vector({0,0,1});
        const auto Dot=[](H::Site N,Vec P){return float(N.X*P.X+N.Y*P.Y+N.Z*P.Z);};
        Pad.Points.resize(Hand.Points.size());
        for (const auto& Face:Hand.Faces) for (int I:Face)
        {
            const auto D=Hand.Points[I]-Vec{float(W.At.X),float(W.At.Y),float(W.At.Z)};
            Pad.Points[I]={Dot(X,D),Dot(Y,D),Dot(Z,D)};
        }
        Thumb.Points=Pad.Points;
        Pad.Refit();Thumb.Refit();
    }
    void Pose(const H::Take& V,const PosadkaRig::Model& Rig,const PosadkaGait::Library& Gait,int Hz)
    {
        float B[27*12]{};
        H::Pose(V,Friend,Gait,Rig,B);
        using PosadkaReunion::Gesture::Get;
        const int K=Friend ? 5:9;
        const float X=Friend ? .1803f:-.1803f;
        const auto Wrist=Get(B,K+2).Point({X,.838f,-.005f});
        const auto Elbow=Get(B,K+1).Point({X,1.093f,-.005f});
        const auto Aim=Get(B,K+2).Rotate({0,-1,0});
        const auto Twist=Get(B,K+1).Rotate({1,0,0});
        if (PriorAim.Size2()>.5f)
        {
            // Лимиты в м/с и радианах в секунду, одинаковые при любом шаге.
            assert((Wrist-PriorWrist).Size2()*Hz*Hz<1.2f*1.2f);
            assert((Elbow-PriorElbow).Size2()*Hz*Hz<1.f);
            assert(Aim.Dot(PriorAim)>std::cos(4.f/Hz));
            assert(Twist.Dot(PriorTwist)>std::cos(6.f/Hz));
        }
        PriorWrist=Wrist;PriorElbow=Elbow;PriorAim=Aim;PriorTwist=Twist;
        const auto M=H::Where(V,Friend);
        const float A=M.Yaw*std::numbers::pi_v<float>/180.f,C=std::cos(A),S=std::sin(A);
        for (size_t I=0;I<Body.Rest.size();++I)
        {
            const auto& U=Body.Rest[I];
            const auto P=PosadkaRig::Bone(B,U).Point(U.P).UE(100);
            Hand.Points[I]=Torso.Points[I]={M.X+C*P.X-S*P.Y,M.Y+S*P.X+C*P.Y,M.Z+P.Z};
        }
        Hand.Refit();Torso.Refit();
        if (Friend) {Free.Points=Hand.Points;Free.Refit();}
    }
};
struct Row
{
    Gap Best;
    double At=-1.,First=-1.,Last=-1.;
    int Hits=0;
    void Check(const Tree& A,const Tree& B,double T)
    {
        Gap Current=Best;
        Current.D=std::max(1.e-10f,Best.D);
        A.Compare(B,Current);
        if (Current.D<Best.D) {Best=Current;At=T;}
        if (Current.D==0.f)
        {
            if (!Hits) First=T;
            Last=T;++Hits;
        }
    }
};

template<class T> void Read(T& Out,const std::filesystem::path& File)
{
    std::ifstream Input(File,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    assert(Input && Out.Load(Bytes.data(),Bytes.size()));
}
}

#ifndef P35_HALT_PAPER_LIBRARY
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaRig::Model Rig[2];
    PosadkaGait::Library Gait;
    Read(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Rig[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(Rig[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    assert(!PosadkaUtug::IsWitness(Rig[0]) && PosadkaUtug::IsWitness(Rig[1]));
    Actor T(Rig[0],false),U(Rig[1],true);
    H::Take Static;
    Static.Now=H::Phase::After;
    Tree Bed,Room,Anton;
    Bed.Prop(Static,H::Cot);Room.Prop(Static,H::Room);
    for (int I:{H::Legs,H::Jacket,H::Knuckle}) Anton.Prop(Static,I);
    Bed.Refit();Room.Refit();Anton.Refit();
    std::puts("plan,hz,frames,pair,min_cm,after_s,x,y,z,hits,first_s,last_s,max_grip_mm");
    bool Good=true;
    for (int Plan=1;Plan<=6;++Plan) for (int Hz:{30,60,120})
    {
        H::Take V;
        V.Cut(H::Phase::Entry);
        if (Plan>=5) {V.Pick=3;V.Called=true;}
        for (int I=0;I<30*Hz && V.Now!=H::Phase::After;++I)
            V.Advance(1./Hz,I+1==14*Hz && Plan<5 ? (Plan+1)/2:0,I==102*Hz/10 && Plan%2);
        assert(V.Now==H::Phase::After && V.Pick==(Plan+1)/2 && V.Caught==bool(Plan%2));
        Tree Card;
        Card.Prop(V,H::Ticket,true);
        if (V.Caught) Card.Prop(V,H::TearOff,true);
        Card.Refit();
        T.Reset();U.Reset();
        Row Check[20];
        // От камеры к центру печати. Проверяем ладони на всём
        // движении, включая смену плана на макро.
        Tree Sight;
        Sight.Faces.push_back({0,1,1});
        float Grip[4]{};
        for (int I=0;I<=4*Hz;++I)
        {
            T.Pose(V,Rig[0],Gait,Hz);U.Pose(V,Rig[1],Gait,Hz);
            Check[0].Check(T.Hand,U.Hand,V.T);
            Check[14].Check(U.Free,U.Hand,V.T);
            Check[15].Check(U.Free,U.Torso,V.T);
            Check[16].Check(U.Free,Anton,V.T);
            if (I>=Hz && I<=3*Hz)
            {
                Check[9].Check(T.Hand,U.Hand,V.T);
                const auto O=H::Camera(V).Eye;
                const auto C=H::Place(V,H::Ticket);
                Sight.Points={{float(O.X),float(O.Y),float(O.Z)},{float(C.X),float(C.Y),float(C.Z)}};
                Sight.Refit();
                Check[17].Check(T.Hand,Sight,V.T);
                Check[18].Check(U.Hand,Sight,V.T);
                Check[19].Check(U.Free,Sight,V.T);
            }
            for (int J:{0,1})
            {
                auto& Who=J ? U:T;
                auto* Q=Check+1+4*J;
                Q[0].Check(Who.Hand,Who.Torso,V.T);
                Q[1].Check(Who.Hand,Anton,V.T);
                Q[2].Check(Who.Hand,Bed,V.T);
                Q[3].Check(Who.Hand,Room,V.T);
                if (H::Visible(V,H::Ticket) && I<3*Hz)
                {
                    Who.Grip(V);
                    for (int K:{0,1})
                    {
                        const Tree& Skin=K ? Who.Thumb:Who.Pad;
                        Check[10+2*J+K].Check(Skin,Card,V.T);
                        if (J ? V.T>=1.18 && V.T<=2.29:V.T<=1.33)
                        {
                            Gap G;
                            G.D=.16f;
                            Skin.Compare(Card,G);
                            // Во время удержания подушечки с обеих сторон не далее миллиметра.
                            Grip[2*J+K]=std::max(Grip[2*J+K],std::sqrt(G.D));
                            Good&=G.D<.01f;
                        }
                    }
                }
            }
            V.Advance(1./Hz,0,false);
        }
        const char* Names[]={"hands","T_torso","T_anton","T_bed","T_room","U_torso","U_anton","U_bed","U_room","hands_1_to_3","T_pad","T_thumb","U_pad","U_thumb","U_hands","U_free_torso","U_free_anton",
                             "T_sight","U_sight","U_free_sight"};
        for (int J=0;J<20;++J)
        {
            const auto& R=Check[J];
            const auto P=R.Best.Point;
            assert(R.At>=0.);
            Good&=R.Hits==0;
            std::printf("%d,%d,%d,%s,%.5f,%.5f,%.3f,%.3f,%.3f,%d,%.5f,%.5f,%.3f\n",
                Plan,Hz,J>=10 && J<14 ? 2*Hz:(J==9 || J>=17 ? 2*Hz:4*Hz)+1,Names[J],std::sqrt(R.Best.D),R.At,P.X,P.Y,P.Z,R.Hits,R.First,R.Last,J>=10 && J<14 ? 10.f*Grip[J-10]:-1.f);
        }
        std::fflush(stdout);
    }
    return Good ? 0:1;
}
#endif
