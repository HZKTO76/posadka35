// №93. TwoYearsLens <PosadkaData> <UtugBake> [quick] > two-years-lens.csv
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

struct Frame
{
    double Across=0.,Vertical=0.;
    bool Open=true;
    double Edge() const {return std::max(Across,Vertical);}
    double Project(const Shot& C,Point P)
    {
        const auto D=Sub(C.Target,C.Eye),Q=Sub(P,C.Eye);
        const double R=std::hypot(D.X,D.Y),L=std::hypot(R,D.Z);
        assert(R>0. && C.Fov>0. && C.Fov<179.);
        const double Depth=Dot(D,Q)/L;
        if (Depth<10.) {Open=false;Across=Vertical=10.;return 0.;}
        const double Width=Depth*std::tan(C.Fov*std::numbers::pi/360.);
        const double Offset=(D.X*Q.Y-D.Y*Q.X)/(R*Width);
        Across=std::max(Across,std::abs(Offset));
        Vertical=std::max(Vertical,std::abs(2.39*(Q.Z*R-D.Z*(D.X*Q.X+D.Y*Q.Y)/R)/(L*Width)));
        return Offset;
    }
};
struct Cut
{
    int Total=0,Required=0,Visible=0,Rays=0,SetHits=0,DoorHits=0,Contact=0;
    double Nearest=1.e6,Across=0.,Vertical=0.,Width=1.,Separation=0.;
};
namespace Y=PosadkaTwoYears;

bool Inspect(const Cast& People,const Screen& Set,const Screen& Door,int Hz)
{
    X::Take V;
    V.Now=X::Phase::Years;V.Pick=2;V.WaveEnding=7;
    V.Pass=true;V.DealMade=false;
    V.Past.Bond=V.Bond=PosadkaChapters::Trust::InSync;
    V.Past.Record=PosadkaChapters::Profile::Clean;
    V.Past.GarageDollars=PosadkaChapters::GarageTarget;
    std::map<int,Cut> Plan;
    const StairsSight::Actor Actors[]{StairsSight::Actor(People.Writer),StairsSight::Actor(People.Pilot)};
    for (int I=0;I<=12*Hz;++I)
    {
        const auto C=X::Camera(V);
        const double T=V.YearsTime();
        assert(V.AtYears() && X::Visible(V,X::Yard) && X::Visible(V,X::Shutter));
        auto& A=Plan[C.Cut];
        ++A.Total;
        assert(C.Cut>=1108 && C.Cut<=1114);
        const auto By=X::Motion<PosadkaStarlet::Prop>(V,X::Shutter).P;
        const auto Trace=[&](Frame& Focus,Point P)
        {
            Focus.Project(C,P);
            const bool Block=Set.Blocks(C.Eye,P);
            const bool Shut=Door.Blocks(Sub(C.Eye,By),Sub(P,By));
            ++A.Rays;A.SetHits+=Block;A.DoorHits+=Shut;
            if (Block || Shut) Focus.Open=false;
        };
        // В начале створка закрыта. С момента выхода её кромки за
        // центральный коридор оба глаза Царёва должны читаться непрерывно.
        const bool Required=C.Cut!=1108 || By.Y>=140.;
        const bool Contact=T>=Y::Touch && T<=Y::Release;
        std::vector<Point> Bodies[2];
        Frame Focus;
        Point Tips[2]{{-1.e6,0.,0.},{1.e6,0.,0.}};
        for (int J=0;J<2;++J)
        {
            const auto& Actor=Actors[J];
            Bones B{};
            X::Pose(V,J!=0,People.Gait,Actor.Rig,B.data());
            const auto M=X::Where(V,J!=0);
            A.Nearest=std::min(A.Nearest,double(Actor.Gap(B.data(),M,C.Eye)));
            const double Yaw=M.Yaw*std::numbers::pi/180.;
            const auto World=[&](PosadkaRig::Vec P)
            {
                const auto Q=P.UE(100);
                return Point{M.X+Q.X*std::cos(Yaw)-Q.Y*std::sin(Yaw),
                    M.Y+Q.Y*std::cos(Yaw)+Q.X*std::sin(Yaw),M.Z+Q.Z};
            };
            if (C.Cut==1112)
            {
                const auto& Skin=Actor.Rig.Parts[PosadkaRig::Body].Rest;
                if (Contact) Bodies[J].reserve(Skin.size());
                for (const auto& R:Skin)
                {
                    const int K=R.Joint[0];
                    const bool Right=K==11 || K==12 || K==22 || K==24;
                    if (!Right && !Contact) continue;
                    auto Hand=PosadkaRig::Bone(B.data(),R).Point(R.P).UE(100);
                    Y::Grip(T,J!=0,B.data(),R,Hand);
                    const Point Q{M.X+Hand.X*std::cos(Yaw)-Hand.Y*std::sin(Yaw),
                                  M.Y+Hand.Y*std::cos(Yaw)+Hand.X*std::sin(Yaw),M.Z+Hand.Z};
                    if (Contact) Bodies[J].push_back(Q);
                    if (!Right) continue;
                    if (J ? Q.X<Tips[J].X:Q.X>Tips[J].X) Tips[J]=Q;
                }
                Trace(Focus,Tips[J]);
                continue;
            }
            if ((C.Cut==1109 && !J) || ((C.Cut==1108 || C.Cut==1110) && J)) continue;
            const auto Head=Get(B.data(),4);
            for (int K=0;K<2;++K)
            {
                const auto Eye=Get(B.data(),25+K).Point(Actor.Rig.Centers[K]);
                Trace(Focus,World(Head.Point(Eye)));
            }
        }
        if (Contact)
        {
            assert(C.Cut==1112);
            const auto Delta=Sub(Tips[0],Tips[1]);
            A.Separation=std::max(A.Separation,std::sqrt(Dot(Delta,Delta)));
            ++A.Contact;
            // Костяшки сходятся в глубине кисти. Проверяем, что от
            // объектива до последних 6 см ни туловище, ни локоть не
            // закрывают сам стык с любой стороны.
            for (const auto& Tip:Tips)
            {
                const auto D=Sub(Tip,C.Eye);
                const auto Scale=1.-6./std::sqrt(Dot(D,D));
                const Point Ray{D.X*Scale,D.Y*Scale,D.Z*Scale};
                for (int J=0;J<2;++J)
                {
                    const auto& P=Bodies[J];
                    const auto& Indices=Actors[J].Rig.Parts[PosadkaRig::Body].Index;
                    for (std::size_t K=0;K<Indices.size();K+=3)
                        if (Screen::Hit(C.Eye,Ray,P[Indices[K]],P[Indices[K+1]],P[Indices[K+2]]))
                            Focus.Open=false;
                }
            }
        }
        if (C.Cut==1114)
        {
            // Внешний габарит девяти штатных сеток из SpotBrake --torp.
            // Ближний бампер, дальний свес и зеркала должны помещаться
            // вместе с колёсами. Кадрирование 2,39 с полосами.
            const auto Car=Y::Car(0);
            assert(Car.Yaw==-90.f);
            for (double X0:{-98.5,98.5}) for (double Y0:{-215.,197.2})
                for (double Z0:{17.77,140.6}) Trace(Focus,{Car.X+X0,Car.Y+Y0,Z0});
            for (int K=1;K<=4;++K)
            {
                const auto Wheel=Y::Car(K);
                // Луч к центру протектора выше рельефа на 3 мм.
                Focus.Project(C,{Wheel.X,Wheel.Y,Wheel.Z-28.48});
                Trace(Focus,{Wheel.X,Wheel.Y,Wheel.Z-28.18});
            }
            for (double S:{-1.,1.}) Trace(Focus,{Car.X+62.*S,Car.Y-200.,63.});
            const double Nose=Focus.Project(C,{Car.X,Car.Y-215.,57.});
            const double Tail=Focus.Project(C,{Car.X,Car.Y+197.2,57.});
            A.Width=std::min(A.Width,.5*std::abs(Tail-Nose));
        }
        if (Required)
        {
            ++A.Required;
            A.Across=std::max(A.Across,Focus.Across);
            A.Vertical=std::max(A.Vertical,Focus.Vertical);
            if (Focus.Open && Focus.Edge()<=1.) ++A.Visible;
            else if (A.Visible+1==A.Required)
                std::fprintf(stderr,"TwoYearsLens %d at %.3f, margins %.3f/%.3f, hits %d/%d\n",
                    C.Cut,T,Focus.Across,Focus.Vertical,A.SetHits,A.DoorHits);
        }
        if (I!=12*Hz) V.Advance(1./Hz,0,false,false);
    }
    assert(V.Now==X::Phase::LastFrame && V.YearsTime()==12.);
    bool Ok=Plan.size()==7;
    for (const auto& [Id,A]:Plan)
    {
        std::printf("%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%.4f,%.4f,%d,%.3f,%.4f\n",Hz,Id,
            A.Total,A.Nearest,A.Required,A.Visible,A.Rays,A.SetHits,A.DoorHits,A.Across,A.Vertical,
            A.Contact,A.Separation,Id==1114 ? A.Width:0.);
        if (A.Nearest<=20. || A.Required!=A.Visible || A.SetHits || (Id!=1108 && A.DoorHits) ||
            (Id==1112 && (!A.Contact || A.Separation>=.1)) || (Id==1114 && A.Width<.28)) Ok=false;
    }
    return Ok;
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    const Cast People(argv[1],argv[2]);
    const Screen Set(X::Part(X::Yard,false)),Door(X::Part(X::Shutter,false));
    assert(Door.Blocks({50.,25.,92.},{-50.,25.,92.}));
    assert(!Door.Blocks({50.,-205.,92.},{-50.,-205.,92.}));
    assert(Set.Blocks({50.,218.,156.},{-50.,218.,156.}));
    assert(!Set.Blocks({50.,25.,156.},{-50.,25.,156.}));
    std::puts("hz,cut,frames,near_cm,required,visible,rays,site_hits,gate_hits,across,vertical,contact_ticks,tip_cm,car_screen_fraction");
    bool Ok=true;
    for (int Hz:{30,60,120})
    {
        if (!Inspect(People,Set,Door,Hz)) Ok=false;
        if (argc==4) break;
    }
    assert(Ok);
}
