// №74. Геометрический контроль лямок и пальцев на игровом P35H.
// g++ -std=c++20 -O1 -pipe Tests/BackwaterBelt.cpp -o /tmp/belt
// /tmp/belt Content/PosadkaData каталог_Утюга
#include "BackwaterContact.h"
#include "BackwaterReview.h"
#include "StarletCast.h"
#include <cassert>
#include <cstdio>
#include <map>

namespace
{
using namespace BackwaterContact;
std::vector<Tri> Hands(const StarletReview::Cast& R,const PosadkaStarlet::Night& N)
{
    StarletReview::Bones B{};
    StarletReview::S::Pose(N,true,R.Gait,R.Pilot,B.data());
    const auto& Body=R.Pilot.Parts[PosadkaRig::Body];
    const auto Where=StarletReview::S::Partner(N);
    assert(Where.Yaw==0.f);
    std::vector<Tri> T;
    // Любой ненулевой вес на кисти, пальцах или большом пальце, включая
    // переход к запястью. Проверяем обе руки.
    const auto Hand=[](const auto& U)
    {
        for (int J=0;J<4;++J)
        {
            const auto I=U.Joint[J];
            if (U.Weight[J] && (I==7 || I==8 || I==11 || I==12 || I>=21)) return true;
        }
        return false;
    };
    const auto At=[&](const auto& U)
    {
        const auto P=PosadkaRig::Bone(B.data(),U).Point(U.P).UE(100);
        return Point{P.X+Where.X,P.Y+Where.Y,P.Z+Where.Z};
    };
    for (std::size_t I=0;I<Body.Index.size();I+=3)
    {
        const auto& A=Body.Rest[Body.Index[I]];
        const auto& D=Body.Rest[Body.Index[I+1]];
        const auto& C=Body.Rest[Body.Index[I+2]];
        if (Hand(A) || Hand(D) || Hand(C)) T.emplace_back(At(A),At(D),At(C));
    }
    assert(!T.empty());
    return T;
}

int Contacts(const Mesh& M,const std::vector<Tri>& T,const PosadkaStarlet::Night& N)
{
    // Проверка в кабине. Замок (Clasp) и его подсветка (Warning) отдельные,
    // в тест идут только обе лямки со швами, регулировкой и корпусом.
    const auto P=StarletReview::S::Position(N,X::Harness);
    assert(P.Yaw==0. && P.Pitch==0.);
    auto At=[&](std::size_t I)
    {
        const auto [A,B,C]=M.Vertices[M.Indices[I]].Position;
        return Point{P.P.X+A,P.P.Y+B,P.P.Z+C};
    };
    // Проверяем только общие слои по Z. Для высоких треугольников
    // учитываем пару ровно в одном, нижнем общем слое.
    std::map<int,std::vector<const Tri*>> Bins;
    for (const auto& Q:T)
        for (int J=int(std::floor(Q.Min.Z));J<=int(std::floor(Q.Max.Z));++J)
            Bins[J].push_back(&Q);
    int Count=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const Tri A(At(I),At(I+1),At(I+2));
        const int Z=int(std::floor(A.Min.Z));
        for (auto It=Bins.lower_bound(Z);It!=Bins.end() && It->first<=A.Max.Z;++It)
            for (const auto* Q:It->second)
                if ((It->first==Z || It->first==int(std::floor(Q->Min.Z))) &&
                    A.Bounds(*Q) && Intersect(A,*Q)) ++Count;
    }
    return Count;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    const auto M=X::Set::Piece({},X::Harness);
    assert(!M.Indices.empty());
    const Tri Test({0.,0.,0.},{2.,0.,0.},{0.,2.,0.});
    assert(Intersect(Test,{{.5,.5,-1.},{.5,.5,1.},{1.,.5,1.}}));
    assert(Intersect(Test,{{.5,.5,0.},{1.,.5,0.},{.5,1.,0.}}));
    assert(!Intersect(Test,{{1.5,1.5,0.},{1.,1.5,0.},{1.5,1.,0.}}));
    std::puts("tick,time,pressed,hand_triangles,harness_triangles,intersections");
    int Total=0,Frames=0,Marks=0;
    auto N=BackwaterReview::Start(1);
    for (int Tick=0;Tick<=22*120;++Tick)
    {
        if (N.Backwater.Now==X::Phase::Brace)
        {
            assert(N.Backwater.Braced==(Tick>=2556));
            const auto Hand=Hands(R,N);
            const int Count=Contacts(M,Hand,N);
            std::printf("%d,%.5f,%d,%zu,%zu,%d\n",Tick,Tick/120.,int(N.Backwater.Braced),
                        Hand.size(),M.Indices.size()/3,Count);
            Total+=Count;
            ++Frames;
            // 20.50, 21.20 перед нажатием, затем 21.40 после щелчка.
            if (Tick==2460 || Tick==2544 || Tick==2568) ++Marks;
        }
        BackwaterReview::Next(N,1,Tick,120);
    }
    assert(Frames==174 && Marks==3);
    return Total ? 1:0;
}
