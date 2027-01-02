// bash Tests/WestStream.sh Saved/WestStream
// Подлинные WestStream и цикл загрузки слоёв Stream. Операции движка,
// видимость, аудио и объекты плиток заменены счётчиками.
#include "PosadkaWestRoad.h"
#include "PosadkaWard.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>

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
    FVector operator+(FVector V) const{return {X+V.X,Y+V.Y,Z+V.Z};}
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
    Actor* GetCapsuleComponent(){return this;}
    double GetScaledCapsuleHalfHeight() const{return 88.;}
    int Messages=0;
    void ClientMessage(const char*){++Messages;}
};
static bool IsValid(const Actor* A){return A && A->Valid;}
struct Status : std::string
{
    using std::string::operator=;
    bool IsEmpty() const{return empty();}
    void Reset(){clear();}
    const char* operator*() const{return c_str();}
};
#define TEXT(x) x
#define UE_LOG(Category,Level,Format,Reason) do { assert(*(Reason)); ++Logs; } while(false)
#define SCENE_QUERY_STAT(Name) 0
enum Type {ECC_WorldStatic};
struct FCollisionObjectQueryParams {Type Objects;};
struct FCollisionQueryParams
{
    int Ignored=0;
    FCollisionQueryParams(int,bool Complex,const Actor* Car){assert(Complex && Car);}
    void AddIgnoredActor(const Actor* A){assert(A);++Ignored;}
};
struct FHitResult {bool bStartPenetrating=false; FVector ImpactNormal,ImpactPoint;};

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
    Actor Van,Civilian,Patrol,Audio,Broken,User,Bed;
    Actor Parked{{100.*PosadkaWard::PullOver.X,100.*PosadkaWard::PullOver.Y}};
    Actor Foot{{100.*PosadkaBeat::Cot.X+60.,100.*PosadkaBeat::Cot.Y,88.}};
    Actor *Car=&Parked,*Walker=&Foot,*PassAudio=&Audio,*WestVan=&Van;
    Actor *Driver=&User,*ClinicCart=&Bed;
    std::array<Actor*,3> Civilians{&Civilian,nullptr,&Broken},Patrols{&Broken,&Patrol,nullptr};
    Status Error;
    std::string ChapterWarning;
    bool FailRoad=false,FailReturn=false;
    int Logs=0,Probes=0,Fault=0,WestAttempts=0,SharedAttempts=0;
    bool FailShared=false,FailSpawn=false;
    Tiles ActiveTiles,DetailTiles;
    bool bWestStream=false,bClashStream=false;
    int Forced=0,Followed=0,Restored=0;
    FVector Last{};
    APosadkaMode(){Broken.Valid=false;}
    void WestStream(bool Run);
    APosadkaMode* GetWorld(){return this;}
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
                                     FCollisionObjectQueryParams Objects,FCollisionQueryParams Query)
    {
        assert(!bWestStream && Forced>Restored && Last==Foot.At && ActiveTiles.Contains(0));
        assert(Objects.Objects==ECC_WorldStatic && Query.Ignored==2);
        const auto P=++Probes==1 ? Parked.At : Foot.At-FVector{0.,0.,88.};
        assert(A.X==P.X && A.Y==P.Y && B.X==P.X && B.Y==P.Y && A.Z>P.Z && B.Z<P.Z);
        Hit.ImpactPoint=P;
        Hit.ImpactNormal.Z=Fault==3 ? .4:1.;
        if (Fault==4) Hit.ImpactPoint.Z-=25.;
        if (Fault==5) Hit.bStartPenetrating=true;
        return Fault!=Probes;
    }
    void BuildTile(int I,bool Detail)
    {
        if (I==0 && Detail && FailShared)
        {
            ++SharedAttempts;
            if (bWestStream)
            {
                Error="shared";
                if (FailSpawn) return;
            }
        }
        (Detail ? DetailTiles:ActiveTiles).Loaded[I]=true;
        if (I==5 && !Detail)
        {
            ++WestAttempts;
            if (FailRoad) Error="route";
        }
        if (FailReturn && I==0 && Detail) Error="home";
    }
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

static void RouteFailures()
{
    // Плитка у мотеля не загрузилась. ЦРБ уже за радиусом декора.
    for (int Fault=0;Fault<=6;++Fault)
    {
        APosadkaMode M;
        M.ChapterWarning="save failed";
        M.Van.At=Cm(PosadkaWest::Road[0]);
        M.WestStream(true);
        M.Van.At=Cm(std::end(PosadkaWest::Road)[-1]);
        M.FailRoad=true;
        M.Fault=Fault;
        M.FailReturn=Fault==6;
        M.WestStream(true);
        M.WestStream(false);
        assert(!M.bWestStream && M.Forced==1 && M.Last==M.Foot.At && M.Logs==1);
        assert(M.ChapterWarning=="save failed" && !M.ActiveTiles.Contains(5) && M.WestAttempts==1);
        if (Fault)
        {
            assert(M.Error.starts_with("route") && !M.Restored && !M.User.Messages);
            if (Fault==6) assert(M.Error.ends_with("home") && !M.Probes && !M.DetailTiles.Contains(0));
            else assert(M.Probes==(Fault==2 ? 2:1));
            continue;
        }
        assert(M.Error.IsEmpty() && M.Probes==2 && M.Restored==1 && M.User.Messages==1);
        M.FailRoad=false;
        M.WestStream(true);
        assert(M.bWestStream && M.ActiveTiles.Contains(5) && M.WestAttempts==2 && M.Civilian.Hidden==2);
        M.WestStream(false);
        assert(!M.bWestStream && M.Restored==2 && M.Error.IsEmpty() && M.Logs==1);
    }
    // R у мотеля возвращает фургон к больнице. Участок нужен при обоих
    // вызовах Stream, поэтому выгрузка по расстоянию не скроет битую группу.
    for (bool BeforeRegistration:{false,true})
    {
        APosadkaMode M;
        M.Van.At=Cm(std::end(PosadkaWest::Road)[-1]);
        M.WestStream(true);
        assert(!M.DetailTiles.Contains(0));
        M.FailShared=true;
        M.FailSpawn=BeforeRegistration;
        M.Van.At=Cm(PosadkaWest::Road[0]);
        M.WestStream(true);
        assert(M.SharedAttempts==2 && M.DetailTiles.Contains(0) && !M.bWestStream);
        assert(M.Error.IsEmpty() && M.Restored==1 && M.Probes==2 && M.Logs==1);
    }
    for (int Missing=0;Missing<4;++Missing)
    {
        APosadkaMode M;
        M.Van.At=Cm(PosadkaWest::Road[0]);
        M.WestStream(true);
        if (Missing==0) M.Driver=nullptr;
        if (Missing==1) M.Car=nullptr;
        if (Missing==2) M.Walker=nullptr;
        if (Missing==3) M.PassAudio=nullptr;
        M.FailRoad=true;
        M.Van.At=Cm(std::end(PosadkaWest::Road)[-1]);
        M.WestStream(true);
        assert(!M.bWestStream && M.Forced==1 && M.Logs==1 && M.Error.starts_with("route"));
        assert(!M.User.Messages && !M.Probes && !M.Restored);
    }
    std::puts("WestStream: route failure, 2 shared-tile rebuilds, two ground checks, retry, 6 unsafe returns and 4 missing actors/components OK");
}

int main()
{
    const double Length=CheckRoad();
    RouteFailures();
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
    M.Van.Valid=true;M.PassAudio=nullptr;M.WestStream(true);M.Error="prior";M.WestStream(false);
    assert(M.Forced==4 && M.Restored==3 && !M.bWestStream && M.Error=="prior" && !M.Logs);
    M.Error.Reset();
    M.WestStream(true);M.Car=nullptr;M.WestStream(false);
    assert(M.Forced==4 && M.Restored==3 && !M.bWestStream);
    std::printf("WestStream: %.3f m, %zu poses, 4 base tiles retained, traffic restored, cancellation and failures OK\n",
                Length,std::size(PosadkaWest::Road));
}
