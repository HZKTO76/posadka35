// №93. Камеры распада. ApartLens <PosadkaData> <UtugBake> [quick].
#include "StarletCast.h"
#include "StairsSight.h"
#include "PosadkaSummitScene.h"
#include "BridgeRig.h"
#include <map>
#include <numbers>

namespace
{
using namespace StarletReview;
namespace X=PosadkaSummit;
using PosadkaFirst::Get;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
using PosadkaStory::Handset::Mesh;
Point Sub(Point A,Point B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
Point Cross(Point A,Point B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}

// Двустороннее пересечение отрезка «центр камеры — глаз» с треугольником.
// За глазом луч не продолжается. Пропускаем целые группы дальних граней.
struct Screen
{
    struct Bounds
    {
        Point Lo{1.e8,1.e8,1.e8},Hi{-1.e8,-1.e8,-1.e8};
        std::size_t Start=0,End=0;
        void Add(Point P)
        {
            Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
            Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
        }
        bool Overlaps(const Bounds& B) const
        {
            return Hi.Z>=B.Lo.Z && Lo.Z<=B.Hi.Z && Hi.X>=B.Lo.X &&
                Lo.X<=B.Hi.X && Hi.Y>=B.Lo.Y && Lo.Y<=B.Hi.Y;
        }
    };
    Mesh Shape;
    std::vector<Bounds> Batches;
    Point At(std::size_t I) const
    {
        const auto& P=Shape.Vertices[Shape.Indices[I]].Position;
        return {P[0],P[1],P[2]};
    }
    explicit Screen(Mesh M):Shape(std::move(M))
    {
        assert(!Shape.Indices.empty() && Shape.Indices.size()%3==0);
        for (std::size_t I=0;I<Shape.Indices.size();I+=192)
        {
            auto& B=Batches.emplace_back();
            B.Start=I;B.End=std::min(I+192,Shape.Indices.size());
            for (auto J=I;J<B.End;++J) B.Add(At(J));
        }
    }
    static bool Hit(Point From,Point Delta,Point A,Point B,Point C)
    {
        const auto E=Sub(B,A),F=Sub(C,A),H=Cross(Delta,F);
        const double Det=Dot(H,E);
        if (std::abs(Det)<1.e-9) return false;
        const auto D=Sub(From,A);
        const double U=Dot(D,H)/Det;
        if (U<0. || U>1.) return false;
        const auto G=Cross(D,E);
        const double V=Dot(Delta,G)/Det;
        if (V<0. || U+V>1.) return false;
        const double T=Dot(F,G)/Det;
        return T>0. && T<1.;
    }
    bool Blocks(Point From,Point To) const
    {
        Bounds Ray;
        Ray.Add(From);Ray.Add(To);
        const auto D=Sub(To,From);
        for (const auto& B:Batches) if (B.Overlaps(Ray))
            for (auto I=B.Start;I<B.End;I+=3)
                if (Hit(From,D,At(I),At(I+1),At(I+2))) return true;
        return false;
    }
};

struct Face
{
    double Across=0.,Vertical=0.,Facing=0.;
    bool Open=true;
    double Edge() const {return std::max(Across,Vertical);}
    void Project(const Shot& C,Point P)
    {
        const auto D=Sub(C.Target,C.Eye),Q=Sub(P,C.Eye);
        const double R=std::hypot(D.X,D.Y),L=std::hypot(R,D.Z);
        assert(R>0. && C.Fov>0. && C.Fov<179.);
        const double Depth=Dot(D,Q)/L;
        if (Depth<10.) {Open=false;Across=Vertical=10.;return;}
        const double Width=Depth*std::tan(C.Fov*std::numbers::pi/360.);
        Across=std::max(Across,std::abs((D.X*Q.Y-D.Y*Q.X)/(R*Width)));
        Vertical=std::max(Vertical,std::abs(2.39*(Q.Z*R-D.Z*(D.X*Q.X+D.Y*Q.Y)/R)/(L*Width)));
    }
};
struct Cut
{
    int Total=0,Required=0,Visible=0,Rays=0,SetHits=0,ShieldHits=0,Profiles=0;
    double Nearest=1.e6,Across=0.,Vertical=0.,Facing=1.;
};

bool Inspect(const Cast& People,const Screen& Set,const Screen& Fence,int Hz,bool Tower,int Pick)
{
    X::Take V;
    V.Now=X::Phase::Apart;
    V.Past.Bond=V.Bond=PosadkaChapters::Trust::Split;
    V.DealMade=Tower;V.Split=true;V.Pick=Pick;
    V.Clock=52.17+.59*Pick+.713*Tower+.41*Hz;
    std::map<int,Cut> Plan;
    const StairsSight::Actor Actors[]{StairsSight::Actor(People.Writer),StairsSight::Actor(People.Pilot)};
    for (int I=0;I<=9*Hz;++I)
    {
        const auto C=X::Camera(V);
        const double T=V.ApartTime();
        assert(V.AtApart() && T>=0. && T<=9.000001);
        auto& A=Plan[C.Cut];
        ++A.Total;
        assert(C.Cut>=1097 && C.Cut<=1107);
        const bool Insert=C.Cut==1097;
        Face Both[2];
        for (int J=0;J<2;++J)
        {
            const auto& Actor=Actors[J];
            Bones B{};
            X::Pose(V,J!=0,People.Gait,Actor.Rig,B.data());
            const auto M=X::Where(V,J!=0);
            A.Nearest=std::min(A.Nearest,double(Actor.Gap(B.data(),M,C.Eye)));
            if (Insert) continue;
            auto& F=Both[J];
            const auto Head=Get(B.data(),4);
            const double Yaw=M.Yaw*std::numbers::pi/180.;
            const auto Turn=[&](PosadkaRig::Vec P)
            {
                const auto Q=P.UE(100);
                return Point{Q.X*std::cos(Yaw)-Q.Y*std::sin(Yaw),
                    Q.Y*std::cos(Yaw)+Q.X*std::sin(Yaw),Q.Z};
            };
            Point Eyes[2]{};
            for (int K=0;K<2;++K)
            {
                const auto Eye=Get(B.data(),25+K).Point(Actor.Rig.Centers[K]);
                const auto Q=Turn(Head.Point(Eye));
                Eyes[K]={M.X+Q.X,M.Y+Q.Y,M.Z+Q.Z};
                F.Project(C,Eyes[K]);
            }
            const auto View=Sub(C.Eye,Eyes[0]);
            F.Facing=Dot(Turn(Head.Rotate({0,0,1})),View)/std::max(.001,100.*std::sqrt(Dot(View,View)));
            if (F.Edge()>1.) {F.Open=false;continue;}
            for (auto Eye:Eyes)
            {
                const bool Scenery=Set.Blocks(C.Eye,Eye),Shield=Fence.Blocks(C.Eye,Eye);
                ++A.Rays;A.SetHits+=Scenery;A.ShieldHits+=Shield;
                if (Scenery || Shield) F.Open=false;
            }
        }
        if (!Insert)
        {
            ++A.Required;
            // В ответных планах нужен именно Утюг. В общем плане ухода
            // оба героя сняты со спины, проверяем обе пары глаз в рамке.
            const bool Reply=C.Cut==1100 || C.Cut==1101 || C.Cut==1104 || C.Cut==1107;
            auto Focus=Both[Reply ? 1:0];
            if (C.Cut==1106)
            {
                Focus.Open=Both[0].Open && Both[1].Open;
                Focus.Across=std::max(Both[0].Across,Both[1].Across);
                Focus.Vertical=std::max(Both[0].Vertical,Both[1].Vertical);
                Focus.Facing=std::max(Both[0].Facing,Both[1].Facing);
            }
            if (Focus.Open)
            {
                ++A.Visible;
                if (Focus.Facing<0.) ++A.Profiles;
                if (Focus.Facing<0. && A.Profiles==1 && C.Cut!=1106)
                    std::fprintf(stderr,"ApartLens %d/%d cut %d at %.3f, turned %.3f\n",
                        Tower,Pick,C.Cut,T,Focus.Facing);
                A.Facing=std::min(A.Facing,Focus.Facing);
                A.Across=std::max(A.Across,Focus.Across);
                A.Vertical=std::max(A.Vertical,Focus.Vertical);
            }
            else if (A.Visible+1==A.Required)
                std::fprintf(stderr,"ApartLens %d/%d cut %d at %.3f, margins %.3f/%.3f, hits %d/%d\n",
                    Tower,Pick,C.Cut,T,Both[0].Edge(),Both[1].Edge(),A.SetHits,A.ShieldHits);
        }
        if (I!=9*Hz) V.Advance(1./Hz,0,false,false);
    }
    assert(V.Now==X::Phase::LastFrame && V.ApartTime()==9.);
    bool Ok=Plan.contains(1097) && Plan.size()>1;
    for (const auto& [Id,A]:Plan)
    {
        std::printf("%d,%d,%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%.4f,%.4f,%.3f,%d\n",Hz,Tower,Pick+7,Id,
            A.Total,A.Nearest,A.Required,A.Visible,A.Rays,A.SetHits,A.ShieldHits,A.Across,A.Vertical,A.Facing,A.Profiles);
        std::fflush(stdout);
        if (A.Nearest<=20. || A.Required!=A.Visible || (Id!=1106 && A.Profiles) ||
            A.Across>=.91 || A.Vertical>=.94 || A.ShieldHits || A.SetHits) Ok=false;
    }
    return Ok;
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    Cast People(argv[1],argv[2]);
    BridgeRig(People.Writer);BridgeRig(People.Pilot);
    const Screen Bridge(X::Part(X::Outside,false)),Tower(X::Part(X::Outside,true)),Fence(X::Part(X::Outside+2));
    // Положительные контроли по настоящим сеткам, в том числе
    // ограничение луча глазом перед перилами, а не за ними.
    assert(Bridge.Blocks({47.,240.,115.},{47.,165.,115.}));
    assert(!Bridge.Blocks({47.,240.,115.},{47.,205.,115.}));
    assert(Tower.Blocks({-382.,43.,122.},{-260.,43.,122.}));
    assert(Fence.Blocks({842.,-367.,96.},{955.,-367.,96.}));
    std::puts("hz,tower,ending,cut,frames,near_cm,need_face,visible,rays,site_hits,shield_hits,across,vertical,front_cos,turned");
    bool Ok=true;
    for (int Hz:{30,60,120})
    {
        for (bool Deal:{false,true}) for (int Pick:{1,2,3})
            if (!Inspect(People,Deal ? Tower:Bridge,Fence,Hz,Deal,Pick)) Ok=false;
        if (argc==4) break;
    }
    assert(Ok);
}
