// №93. Съёмка у воды. ShoreLens <PosadkaData> <UtugBake> > shore-lens.csv
#include "PosadkaSummitScene.h"
#include "StarletCast.h"
#include "StairsSight.h"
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

// Двустороннее пересечение отрезка «центр камеры — цель» с треугольником.
// За целью луч не продолжается. Пропускаем целые группы дальних граней.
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

struct Frame
{
    double Across=0.,Vertical=0.;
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
        const double Offset=(D.X*Q.Y-D.Y*Q.X)/(R*Width);
        Across=std::max(Across,std::abs(Offset));
        Vertical=std::max(Vertical,std::abs(2.39*(Q.Z*R-D.Z*(D.X*Q.X+D.Y*Q.Y)/R)/(L*Width)));
    }
};
struct Cut
{
    int Total=0,Open=0,Rays=0,JettyHits=0,WaterHits=0,WakeHits=0;
    double Nearest=1.e6,Across=0.,Vertical=0.,Low=1.e6,High=-1.e6,Facing=1.;
};
namespace W=PosadkaWave;

// Поверхность пены движется в масштабированном компоненте. Луч проверяем
// в его локальных координатах по фактическому следу соответствующего пловца.
Point Unscale(Point P,const W::Spray& S)
{
    assert(S.Show && S.Yaw==0. && S.Size.X>0. && S.Size.Y>0. && S.Size.Z>0.);
    const auto Q=Sub(P,S.At);
    return {Q.X/S.Size.X,Q.Y/S.Size.Y,Q.Z/S.Size.Z};
}

bool Inspect(const Cast& People,const Screen& Jetty,const Screen& Bank,const std::array<Screen,2>& Wakes,int Hz,bool Knock,bool Answered)
{
    X::Take V;
    V.Now=X::Phase::Shore;V.Pick=2;V.WaveEnding=6;
    V.Pass=true;V.DealMade=false;V.Answered=Answered;
    V.Past.Bond=V.Bond=PosadkaChapters::Trust::InSync;
    V.Past.Record=PosadkaChapters::Profile::Clean;
    V.Past.GarageDollars=PosadkaChapters::GarageTarget-1;
    std::map<int,Cut> Plan;
    const StairsSight::Actor Actors[]{StairsSight::Actor(People.Writer),StairsSight::Actor(People.Pilot)};
    for (int I=0;I<=6*Hz;++I)
    {
        const auto C=X::Camera(V);
        const double T=V.ShoreTime();
        assert(V.AtShore() && V.CanReach() && X::Visible(V,X::Yard) && !X::Visible(V,X::Shutter));
        assert(std::abs(T-double(I)/Hz)<1.e-6 && C.Cut>=1115 && C.Cut<=1118);
        if (I==3*Hz) assert(V.Now==X::Phase::Reply && V.Knocked==Knock);
        if (C.Cut==1118 && T>5.18 && T<5.29)
        {
            const auto Face=X::Face(V,false);
            auto Other=V;Other.Answered=!Answered;
            const auto Compare=X::Face(Other,false);
            if (!Knock) assert(Face==Compare);
            else assert(Answered ? Face.Pitch<Compare.Pitch-.2f:Face.Pitch>Compare.Pitch+.2f);
        }
        auto& A=Plan[C.Cut];
        ++A.Total;
        const bool Friend=C.Cut!=1118;
        const auto& Actor=Actors[int(Friend)];
        Bones B{};
        X::Pose(V,Friend,People.Gait,Actor.Rig,B.data());
        const auto M=X::Where(V,Friend);
        A.Nearest=std::min(A.Nearest,double(Actor.Gap(B.data(),M,C.Eye)));
        const double Yaw=M.Yaw*std::numbers::pi/180.;
        const auto World=[&](PosadkaRig::Vec P)
        {
            const auto Q=P.UE(100);
            return Point{M.X+Q.X*std::cos(Yaw)-Q.Y*std::sin(Yaw),
                M.Y+Q.Y*std::cos(Yaw)+Q.X*std::sin(Yaw),M.Z+Q.Z};
        };
        Frame F;
        const auto Trail=W::Surface(V,W::Trail+(Friend ? W::Layers:0));
        const auto Trace=[&](Point P)
        {
            F.Project(C,P);
            const bool Post=Jetty.Blocks(C.Eye,P),Water=Bank.Blocks(C.Eye,P),
                Wave=Wakes[int(Friend)].Blocks(Unscale(C.Eye,Trail),Unscale(P,Trail));
            ++A.Rays;A.JettyHits+=Post;A.WaterHits+=Water;A.WakeHits+=Wave;
            if (Post || Water || Wave) F.Open=false;
            A.Low=std::min(A.Low,P.Z);A.High=std::max(A.High,P.Z);
        };
        if (C.Cut==1117)
        {
            // Выделяем правую кисть по ведущему суставу и убеждаемся, что
            // в рамке весь замах. Лучи идут к тылу ладони и обеим фалангам.
            Point Outer[3]{};
            for (auto& P:Outer) P.Z=-1.e6;
            for (const auto& R:Actor.Rig.Parts[PosadkaRig::Body].Rest)
            {
                const int K=R.Joint[0];
                if (K!=11 && K!=12 && K!=22 && K!=24) continue;
                const auto P=World(PosadkaRig::Bone(B.data(),R).Point(R.P));
                F.Project(C,P);
                auto& Tip=Outer[K==11 ? 0:K==12 ? 1:2];
                if (P.Z>Tip.Z) Tip=P;
            }
            for (const auto& Tip:Outer)
            {
                assert(Tip.Z>-650.);
                Trace(Tip);
            }
        }
        else
        {
            const auto Head=Get(B.data(),4);
            // На 1115 видим затылок. Планы 1116 и 1118 должны
            // сохранить поворот лица к камере на всю длину реакции.
            const auto Front=Sub(World(Head.Rotate({0,0,1})),World({0,0,0}));
            for (int K=0;K<2;++K)
            {
                const auto Eye=World(Head.Point(Get(B.data(),25+K).Point(Actor.Rig.Centers[K])));
                const auto View=Sub(C.Eye,Eye);
                A.Facing=std::min(A.Facing,Dot(Front,View)/std::sqrt(Dot(View,View)*Dot(Front,Front)));
                Trace(Eye);
            }
        }
        A.Across=std::max(A.Across,F.Across);
        A.Vertical=std::max(A.Vertical,F.Vertical);
        if (F.Open && F.Edge()<=1.) ++A.Open;
        else if (A.Open+1==A.Total)
            std::fprintf(stderr,"ShoreLens %d %d at %.3f, margins %.3f/%.3f, hits %d/%d/%d\n",
                Knock,C.Cut,T,F.Across,F.Vertical,A.JettyHits,A.WaterHits,A.WakeHits);
        if (I!=6*Hz) V.Advance(1./Hz,0,Knock && I==Hz,false);
    }
    assert(V.Now==X::Phase::LastFrame && V.ShoreTime()==6. && V.Knocked==Knock);
    bool Ok=Plan.size()==4;
    for (const auto& [Id,A]:Plan)
    {
        std::printf("%d,%d,%d,%d,%d,%d,%.3f,%d,%d,%d,%d,%.4f,%.4f,%.3f,%.3f,%.4f\n",
            Hz,Answered,Knock,Id,A.Total,A.Open,A.Nearest,A.Rays,A.JettyHits,A.WaterHits,A.WakeHits,
            A.Across,A.Vertical,A.Low,A.High,Id==1117 ? 0.:A.Facing);
        if ((Id==1116 || Id==1118) && A.Facing<=0.) Ok=false;
        if (Id==1117 && ((A.High-A.Low>10.)!=Knock)) Ok=false;
        if (A.Total!=A.Open || A.Nearest<=20. || A.Across>=.91 || A.Vertical>=.94) Ok=false;
    }
    return Ok;
}
}

int main(int argc,char** argv)
{
    assert(argc==3);
    const Cast People(argv[1],argv[2]);
    const Screen Pier(X::Part(X::Yard,false,true)),Bank(X::Part(X::Outside+1,false));
    const std::array<Screen,2> Wake{Screen(X::Part(X::Splash+int(W::Trail),false)),
        Screen(X::Part(X::Splash+int(W::Trail)+int(W::Layers),false))};
    assert(Pier.Blocks({-88.,5891.,-583.},{-88.,5891.,-620.}));
    assert(!Pier.Blocks({-88.,5891.,-583.},{-88.,5891.,-609.}));
    for (double Y0:{551.,5835.})
    {
        assert(Bank.Blocks({-88.,Y0,-600.},{-88.,Y0,-650.}));
        assert(!Bank.Blocks({-88.,Y0,-600.},{-88.,Y0,-630.}));
    }
    std::puts("hz,answered,knock,cut,frames,visible,near_cm,rays,pier_hits,bank_hits,wake_hits,across,vertical,min_z,max_z,front_cos");
    bool Ok=true;
    for (int Hz:{30,60,120}) for (bool Answered:{false,true}) for (bool Knock:{false,true})
        if (!Inspect(People,Pier,Bank,Wake,Hz,Knock,Answered)) Ok=false;
    assert(Ok);
}
