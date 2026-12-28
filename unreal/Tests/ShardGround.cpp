// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/ShardGround.cpp -o ShardGround
// ./ShardGround > shards.csv
// 10 фрагментов на каждую из четырёх ступиц. Единицы СИ до пересчёта в CSV.
// Считаем фактические вершины ленты, а не габарит, используемый динамикой.
// Взаимных контактов и кузова в тесте нет.
#include "../Source/Posadka35/PosadkaTyreShreds.h"
#include <cstdio>
#include <map>
#include <set>
#include <stdexcept>

namespace
{
using namespace PosadkaTyres::Shreds;
using Mesh=PosadkaTyres::Cut::Mesh;
void Check(bool OK,const char* Why)
{
    if (!OK) throw std::runtime_error(Why);
}

struct Surface
{
    Point Up,Wall;
    double Offset;
    mutable int Rays=0;
    bool operator()(Point A,Point B,Point& P,Point& N) const
    {
        ++Rays;
        double Time=2.;
        auto Ray=[&](Point V,double Shift){
            const double Start=V.Dot(A)+Shift,End=V.Dot(B)+Shift;
            if (Start<0. || End>0. || Start==End) return;
            double T=Start/(Start-End);
            if (T<Time) {Time=T; N=V; P=A+(B-A)*Time;}
        };
        Ray(Up,0.);
        if (Offset) Ray(Wall,Offset);
        return Time<=1.;
    }
};
// Проход ребра через внутренность треугольника в локальных см.
// Не считаем общие вершины, касания и копланарные пары.
bool Cross(Point A,Point B,Point C,Point P,Point Q)
{
    const auto D=Q-P,E=B-A,F=C-A,H=D.Cross(F),T=P-A,K=T.Cross(E);
    const double Det=E.Dot(H);
    if (std::abs(Det)<1.e-10) return false;
    const double U=T.Dot(H)/Det,V=D.Dot(K)/Det,W=F.Dot(K)/Det;
    return U>1.e-8 && V>1.e-8 && U+V<1.-1.e-8 && W>1.e-8 && W<1.-1.e-8;
}
using Key=std::array<double,3>;
struct Shape
{
    std::vector<Point> Points;
    int Crossings=0,Edges=0;
    double Volume=0.;
    explicit Shape(const Mesh& M)
    {
        std::set<Key> Unique;
        std::map<std::pair<Key,Key>,std::array<int,2>> Counts;
        const auto P=[&](unsigned I){ return M.Nodes[M.Indices[I]].P; };
        const auto Id=[](Point V){return Key{V.X,V.Y,V.Z};};
        std::vector<std::pair<Key,Key>> Boxes;
        for (unsigned I=0;I<M.Indices.size();I+=3)
        {
            const auto A=P(I),B=P(I+1),C=P(I+2);
            Check((B-A).Cross(C-A).Length()>1.e-10,"invalid strip triangle");
            Volume+=A.Dot(C.Cross(B))/6.;
            for (int K=0;K<3;++K)
            {
                auto U=Id(P(I+K)),V=Id(P(I+(K+1)%3));
                if (Unique.insert(U).second) Points.push_back(P(I+K)*.01);
                if (U<V) ++Counts[{U,V}][0]; else ++Counts[{V,U}][1];
            }
            auto L=Id(A),H=L;
            for (auto U:{Id(B),Id(C)}) for (int K=0;K<3;++K)
            {
                L[K]=std::min(L[K],U[K]);
                H[K]=std::max(H[K],U[K]);
            }
            Boxes.push_back({L,H});
            for (unsigned J=0;J<I;J+=3)
            {
                const auto& [V,W]=Boxes[J/3];
                if (H[0]<V[0] || W[0]<L[0] || H[1]<V[1] || W[1]<L[1] || H[2]<V[2] || W[2]<L[2]) continue;
                bool Hit=false;
                for (int K=0;K<3 && !Hit;++K)
                    Hit=Cross(A,B,C,P(J+K),P(J+(K+1)%3)) ||
                        Cross(P(J),P(J+1),P(J+2),P(I+K),P(I+(K+1)%3));
                Crossings+=Hit;
            }
        }
        for (const auto& Entry:Counts) Edges+=Entry.second!=std::array{1,1};
    }
    double Gap(const Piece& S,Point N) const
    {
        const Point Axis={N.Dot(S.X),N.Dot(S.Y),N.Dot(S.Z)};
        double Min=1.e9;
        for (const auto V:Points) Min=std::min(Min,V.Dot(Axis));
        return N.Dot(S.Centre)+Min;
    }
};
void Run(const char* Name,int Corner,double U,double Rise,double Bank,Point Wall={},double Offset=0.)
{
    const int Side=Corner%2 ? 1 : -1;
    const Surface Ground{Unit({-Rise,-Bank,1.}),Wall,Offset};
    Cloud C;
    C.Release({},{U,0.,0.},0.,Side,.165,Corner);
    Check(C.Parts.size()==10,"empty batch");
    for (auto& S:C.Parts)
    {
        const auto Start=S.Centre;
        Ground.Rays=0;
        S.Place(Ground,{});
        if (!Offset && !Rise && !Bank)
            Check((S.Centre-Start).Length()==0.,"changed initial pose on flat road");
        const Shape M(Strip(S));
        double MinG=1.,MinWall=1.,AtRest=0.,MaxDet=0.,MaxSpeed=0.,Gap=0.,Floating=0.,Initial=0.,Worst=0.;
        int Under=0,InWall=0;
        for (int K=0;K<=120*10;++K)
        {
            if (K) S.Step(1./120.,Ground);
            Gap=M.Gap(S,Ground.Up);
            Check(std::isfinite(Gap+S.Speed.Length()+S.Omega.Length()),"nonfinite step");
            if (!K) Initial=Gap;
            else if (Gap<0.) Worst=std::min(Worst,Gap);
            MinG=std::min(MinG,Gap);
            Under+=Gap<-.000001;
            if (Offset)
            {
                const double W=M.Gap(S,Wall)+Offset;
                InWall+=W<-.000001;
                MinWall=std::min(MinWall,W);
            }
            MaxSpeed=std::max(MaxSpeed,S.Speed.Length());
            MaxDet=std::max(MaxDet,std::abs(S.X.Cross(S.Y).Dot(S.Z)-1.));
            if (S.Rest>.1) Floating=std::max(Floating,Gap);
            if (S.Rest>.23) {AtRest=K/120.;break;}
        }
        std::printf("%s,%d,%u,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.4f,%d,%.4f,%.4f,%.4f,%.3g,%.5f,%d\n",
            Name,Corner,S.Key,M.Crossings,M.Edges,M.Volume,Initial*1000.,1000.*MinG,1000.*Worst,Gap*1000.,Under,
            Offset ? 1000.*MinWall : 0.,InWall,Floating*1000.,AtRest,MaxSpeed,MaxDet,S.Centre.Z,Ground.Rays);
        Check(!M.Crossings && !M.Edges && M.Volume>0.,"strip topology");
        Check(!Under && !InWall,"through surface");
        Check(AtRest>0. && std::abs(Gap)<1.e-6 && MaxDet<1.e-10,"unstable rest");
        const int Before=Ground.Rays;
        const Point Centre=S.Centre;
        S.Step(1./120.,Ground);
        Check(!S.Speed.Length() && !S.Omega.Length() && !(S.Centre-Centre).Length() &&
            Ground.Rays==Before,"sleeping strip moved");
    }
}
}
int main()
try
{
    std::puts("test,corner,key,self,bad_edges,volume_cm3,start_mm,min_mm,min_step_mm,end_mm,under_ticks,wall_mm,in_wall_ticks,max_sleep_mm,sleep_s,max_speed_mps,basis_error,end_z,rays");
    for (int C=0;C<4;++C)
    {
        const int S=C%2 ? 1 : -1;
        Run("flat",C,15.,0.,0.);
        Run("back",C,-12.,0.,0.);
        Run("frontwall",C,15.,0.,0.,{-1.,0.,0.},.25);
        Run("sidewall",C,15.,0.,0.,{0.,-double(S),0.},.25);
        Run("up10",C,15.,.10,0.);
        Run("down10",C,15.,-.10,0.);
        Run("down20",C,15.,-.20,0.);
        Run("cross15",C,15.,0.,.15*S);
        Run("fast44",C,44.,0.,0.);
        Run("fastwall",C,44.,0.,0.,{-.8,-.6*S,0.},.5);
        Run("bankwall",C,-12.,.1,-.15*S,{.6,-.8*S,0.},.25);
        Run("upwall",C,15.,.2,0.,{-1.,0.,0.},.25);
        Run("backwall",C,-12.,-.1,0.,{1.,0.,0.},.25);
    }
    return std::fflush(stdout) ? 2 : 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
