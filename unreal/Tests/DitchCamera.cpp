// Реальный APosadkaWalker::DitchCamera. Препятствие в секторе должно закрыть план до повтора.
#include "PosadkaDitch.h"
#include <cassert>
#include <cstdio>

using int32=int;
#define SCENE_QUERY_STAT(NAME) 0
constexpr int ECC_Camera=2;
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator-(FVector B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    FVector Rotation() const {return *this;}
};
struct FQuat {static constexpr int Identity=1;};
struct FCollisionQueryParams
{
    FCollisionQueryParams(int,bool,void*) {}
    void AddIgnoredActor(void* A){assert(A);}
};
struct FCollisionShape {static float MakeSphere(float R){return R;}};
namespace FMath
{
using std::atan;
double Max(double A,double B){return std::max(A,B);}
double RadiansToDegrees(double R){return R*57.295779513;}
double Atan(double R){return std::atan(R);}
}
struct FMinimalViewInfo {FVector Location,Rotation;float FOV=0;};
struct APlayerController
{
    int Width=0,Height=0;
    void GetViewportSize(int& W,int& H){W=Width;H=Height;}
};
template<class T> T* Cast(T* P){return P;}
struct Vehicle
{
    Vehicle GetActorTransform() const {return *this;}
    FVector TransformPositionNoScale(FVector V) const {return V;}
};
bool IsValid(Vehicle* P){return P!=nullptr;}
struct Pilot
{
    bool Shown=false;
    void SetVisibility(bool Show,bool){Shown=Show;}
};
struct APosadkaMode
{
    bool bChapters=true;
    void* Walker=nullptr;
    PosadkaDitch::Search Ditch;
    Vehicle* LostCar=nullptr;
};
struct Scene
{
    APosadkaMode M;
    bool Block=false;
    template<class T> T* GetAuthGameMode(){return &M;}
    bool SweepTestByChannel(FVector A,FVector B,int,int Type,float R,const FCollisionQueryParams&)
    {
        assert(Type==ECC_Camera && R>0 && A.Y>=100 && B.Y>A.Y && B.Z>A.Z && B.X<A.X);
        return Block;
    }
};
struct APosadkaWalker
{
    Scene World;
    APlayerController Pad;
    bool bLatchBlocked=false,bMomentVisible=false;
    Pilot Actor,*Hero=&Actor;
    bool HasHero() const{return Hero!=nullptr;}
    APlayerController* GetController(){return &Pad;}
    Scene* GetWorld(){return &World;}
    bool DitchCamera(FMinimalViewInfo&);
};
#include "DitchCamera.inl"

int main()
{
    int Frames=0;
    for (int Hz:{30,60,120}) for (int Width:{1024,1920,3840})
    {
        APosadkaWalker W;
        W.Pad={Width,1080};
        Vehicle Car;
        auto& M=W.World.M;
        M.Walker=&W;
        M.LostCar=&Car;
        FMinimalViewInfo V;
        assert(!W.DitchCamera(V));
        M.Ditch.Pull=true;
        for (int I=0;I<4*Hz;++I)
        {
            M.Ditch.T=double(I)/Hz;
            if (I==2*Hz) W.World.Block=true;
            if (I>2*Hz) W.World.Block=false;
            const bool Seen=W.DitchCamera(V);
            assert(Seen==(M.Ditch.T>=.86 && I<2*Hz));
            if (Seen)
            {
                assert(W.bMomentVisible && W.Hero->Shown && V.FOV>42.f && V.FOV<85.f);
                assert(V.Location.X==-241 && V.Location.Z==184 && V.Rotation.Y==-58);
            }
            ++Frames;
        }
        M.Ditch.Pull=false;
        assert(!W.DitchCamera(V) && !W.bLatchBlocked);
        M.Ditch.Pull=true;
        assert(W.DitchCamera(V));
        M.LostCar=nullptr;
        assert(!W.DitchCamera(V));
    }
    std::printf("DitchCamera OK: %d frames, obstruction, release, retry and missing car\n",Frames);
}
