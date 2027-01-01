// bash Tests/WestStream.sh Saved/WestStream
// Подлинные WestStream и цикл загрузки слоёв Stream. Операции движка,
// видимость, аудио и объекты плиток заменены счётчиками.
#include "PosadkaWestRoad.h"
#include "PosadkaWard.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

using int32=int;
namespace FMath
{
double Abs(double A){return std::abs(A);}
double Max(double A,double B){return std::max(A,B);}
double Square(double A){return A*A;}
}
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    bool operator==(const FVector&) const=default;
    FVector operator-(FVector V) const{return {X-V.X,Y-V.Y,Z-V.Z};}
    static double DistSquared2D(FVector A,FVector B){return FMath::Square(A.X-B.X)+FMath::Square(A.Y-B.Y);}
};
static FVector Cm(PosadkaWest::Point P){return {100.*P.X,100.*P.Y,100.*P.Z};}

static double CheckRoad()
{
    using namespace PosadkaWest;
    const auto& Cot=PosadkaBeat::Cot;
    const auto& A=Road[0];
    assert(std::hypot(A.X-Cot.X,A.Y-Cot.Y)>6.49 && std::hypot(A.X-Cot.X,A.Y-Cot.Y)<6.51);
    double Length=0.;
    for (size_t I=1;I<std::size(Road);++I)
    {
        const double Step=std::hypot(Road[I].X-Road[I-1].X,Road[I].Y-Road[I-1].Y);
        assert(Step>=2. && Step<=5. && std::isfinite(Road[I].Z));
        Length+=Step;
    }
    assert(std::abs(Length-3875.689379)<.001 && std::end(Road)[-1].Y>1800.);
    return Length;
}

struct Actor
{
    FVector At{};
    int Hidden=0;
    bool Valid=true;
    FVector GetActorLocation() const {assert(Valid);return At;}
    void Hide(){assert(Valid);++Hidden;}
    void Silence(){Hide();}
};
static bool IsValid(const Actor* A){return A && A->Valid;}

// world.json, см. Плитки 4,60,61,78 вокруг ЦРБ, соседняя 5, западная 0.
static constexpr FVector Centers[]={{-13000,-65000},{-39000,-65000},{-39000,-91000},
                                    {-13000,-91000},{-13000,-39000},{-39000,169000},{-13000,-13000},{13000,-117000}};
struct Tiles
{
    std::array<bool,std::size(Centers)> Loaded{};
    bool Destroyed=false;
    bool Contains(int I) const{return Loaded[I];}
    Tiles* FindChecked(int I){assert(Contains(I));return this;}
    void Destroy(){Destroyed=true;}
    void Remove(int I){assert(Destroyed && Contains(I));Destroyed=false;Loaded[I]=false;}
};
struct APosadkaMode
{
    Actor Van,Civilian,Patrol,Audio,Broken;
    Actor Parked{{100.*PosadkaWard::PullOver.X,100.*PosadkaWard::PullOver.Y}};
    Actor Foot{{100.*PosadkaBeat::Cot.X+60.,100.*PosadkaBeat::Cot.Y}};
    Actor *Car=&Parked,*Walker=&Foot,*PassAudio=&Audio,*WestVan=&Van;
    std::array<Actor*,3> Civilians{&Civilian,nullptr,&Broken},Patrols{&Broken,&Patrol,nullptr};
    struct Status{bool Good=true;bool IsEmpty() const{return Good;}} Error;
    Tiles ActiveTiles,DetailTiles;
    bool bWestStream=false,bClashStream=false;
    int Forced=0,Followed=0,Restored=0;
    FVector Last{};
    APosadkaMode(){Broken.Valid=false;}
    void WestStream(bool Run);
    void BuildTile(int I,bool Detail){(Detail ? DetailTiles:ActiveTiles).Loaded[I]=true;}
    void Stream(FVector P,bool Force)
    {
        assert(Force!=bWestStream);
        if (Force) ++Forced; else ++Followed;
        Last=P;
        for (int I=0;I<int(std::size(Centers));++I)
        {
            const auto Center=Centers[I],D=P-Center;
#include "WestTileLayers.inl"
        }
    }
    void UpdateTraffic(float Dt,bool Reset)
    {
        assert(!bWestStream && Forced>Restored && Dt==0.f && !Reset);
        assert(ActiveTiles.Contains(0) && DetailTiles.Contains(0));
        ++Restored;
    }
};
#include "WestStream.inl"

int main()
{
    const double Length=CheckRoad();
    APosadkaMode C;
    C.Walker=nullptr;
    C.Parked.At={-23364.9958,-3644.0749,0.};
    C.Stream(C.Parked.At,true);
    assert(C.ActiveTiles.Contains(6) && C.DetailTiles.Contains(6));
    C.bClashStream=true;
    C.Stream({7265.41,-112548.96,0.},true);
    assert(C.ActiveTiles.Contains(6) && !C.DetailTiles.Contains(6));
    assert(C.ActiveTiles.Contains(7) && C.DetailTiles.Contains(7));
    C.bClashStream=false;
    C.Stream(C.Parked.At,true);
    assert(C.ActiveTiles.Contains(6) && C.DetailTiles.Contains(6));
    APosadkaMode M;
    M.WestStream(false);
    assert(!M.Forced && !M.Restored);
    for (auto P:PosadkaWest::Road)
    {
        M.Van.At=Cm(P);
        M.WestStream(true);
        assert(M.bWestStream && M.Last==M.Van.At && !M.Forced && !M.Restored);
        assert(M.Civilian.Hidden==1 && M.Patrol.Hidden==1 && M.Audio.Hidden==1);
        for (int I=0;I<4;++I) assert(M.ActiveTiles.Contains(I));
    }
    for (int I=0;I<5;++I) assert(!M.DetailTiles.Contains(I));
    assert(!M.ActiveTiles.Contains(4) && M.ActiveTiles.Contains(5) && M.DetailTiles.Contains(5));
    M.WestStream(false);M.WestStream(false);
    assert(!M.bWestStream && M.Last==M.Foot.At && M.Forced==1 && M.Restored==1);
    assert(!M.ActiveTiles.Contains(5) && M.DetailTiles.Contains(4));

    M.Walker=nullptr;M.WestStream(true);M.WestStream(false);
    assert(M.Last==M.Parked.At && M.Forced==2 && M.Restored==2 && M.Audio.Hidden==2);
    M.WestStream(true);M.Van.Valid=false;M.WestStream(true);
    assert(!M.bWestStream && M.Forced==3 && M.Restored==3 && M.Last==M.Parked.At);
    M.Van.Valid=true;M.PassAudio=nullptr;M.WestStream(true);M.Error.Good=false;M.WestStream(false);
    assert(M.Forced==4 && M.Restored==3 && !M.bWestStream);
    M.WestStream(true);M.Car=nullptr;M.WestStream(false);
    assert(M.Forced==4 && M.Restored==3 && !M.bWestStream);
    std::printf("WestStream: %.3f m, %zu poses, 4 base tiles retained, traffic restored, cancellation and failures OK\n",
                Length,std::size(PosadkaWest::Road));
}
