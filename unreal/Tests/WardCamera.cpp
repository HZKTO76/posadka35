// bash Tests/WardCamera.sh Saved/WardCamera
// Реальные методы UpdateWardWorld, ActWard и WardCamera. Трассировка, капсула,
// видимость и применение поз — заглушки. Кости проверяет WardPose.cpp.
#include "PosadkaWardPush.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

namespace FMath
{
double DegreesToRadians(double A){return A*(std::numbers::pi/180.);}
}
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator+(FVector P) const{return {X+P.X,Y+P.Y,Z+P.Z};}
    FVector operator-(FVector P) const{return {X-P.X,Y-P.Y,Z-P.Z};}
    double SizeSquared() const{return X*X+Y*Y+Z*Z;}
    FVector Rotation() const{return *this;} // Проверяем оптическую ось.
};
static bool Near(FVector A,FVector B){return (A-B).SizeSquared()<1.e-10;}
struct FRotator
{
    double Pitch=0,Yaw=0,Roll=0;
    double Quaternion() const{assert(Pitch==0. && Roll==0.);return Yaw;}
    static const FRotator ZeroRotator;
};
const FRotator FRotator::ZeroRotator{};
struct FMinimalViewInfo
{
    FVector Location,Rotation;
    float FOV=83.f,AspectRatio=1.f;
    bool bConstrainAspectRatio=false;
};
struct Actor
{
    bool Live=true;
    FVector At;
    FVector GetActorLocation() const{assert(Live);return At;}
};
template<class T> bool IsValid(const T* A){return A && A->Live;}
struct Trolley:Actor
{
    double Bank=0.;
    void SetRelativeLocation(FVector V){assert(Live);At=V;}
    void SetRelativeRotation(FRotator R){assert(Live && R.Pitch==0. && R.Yaw==0.);Bank=R.Roll;}
    const Trolley& GetComponentTransform() const{assert(Live);return *this;}
    FVector TransformPositionNoScale(FVector P) const
    {
        const auto& Cot=PosadkaBeat::Cot;
        const double C=std::cos(Cot.Yaw),S=std::sin(Cot.Yaw);
        const double R=FMath::DegreesToRadians(Bank);
        const auto Local=At+FVector(P.X,P.Y*std::cos(R)+P.Z*std::sin(R),P.Z*std::cos(R)-P.Y*std::sin(R));
        return {100.*Cot.X+C*Local.X-S*Local.Y,100.*Cot.Y+S*Local.X+C*Local.Y,-21.5+Local.Z};
    }
    double TransformRotation(double Degrees) const{return PosadkaBeat::Cot.Yaw+FMath::DegreesToRadians(Degrees);}
};
struct Body:Actor
{
    bool Partner=false,Visible=false,World=false;
    int Samples=0,Restores=0;
    double Time=-2.,Yaw=0.;
    bool HasRole(bool Who) const{return Live && Partner==Who;}
    bool IsVisible() const{return Visible;}
    void SetVisibility(bool Show,bool Children){assert(Live && Children);Visible=Show;}
    void SetWorldLocationAndRotation(FVector P,double Angle){assert(Live);At=P;Yaw=Angle;World=true;}
    void SetRelativeLocationAndRotation(FVector P,FRotator R)
    {
        assert(Live && R.Pitch==0. && R.Yaw==0. && R.Roll==0.);
        At=P;
        World=false;
        ++Restores;
    }
    void WardTake(const PosadkaWard::Rescue& V){assert(Live);Time=V.T;++Samples;}
};

struct APosadkaMode;
#define SCENE_QUERY_STAT(x) 1
struct FCollisionQueryParams
{
    int Id;
    bool Complex;
    const Actor* Owner;
    const Actor* Ignore=nullptr;
    void AddIgnoredActor(const Actor* A){assert(A!=Owner && IsValid(A));Ignore=A;}
};
enum {ECC_Camera};
struct FQuat {static constexpr int Identity=0;};
struct FCollisionShape {static float MakeSphere(float R){return R;}};
struct World
{
    APosadkaMode* Mode=nullptr;
    bool Block=false;
    int Traces=0;
    FVector Focus,Eye;
    template<class T> T* GetAuthGameMode() const{return Mode;}
    bool SweepTestByChannel(FVector A,FVector B,int,int Channel,float Radius,const FCollisionQueryParams& Q);
};
struct APosadkaWalker:Actor
{
    World* Stage=nullptr;
    Body* Hero=nullptr;
    bool bOnWard=false,bWardBlocked=false,bThirdPerson=false;
    World* GetWorld() const{return Stage;}
    bool HasHero() const{return IsValid(Hero);}
    APosadkaWalker* GetCharacterMovement(){return this;}
    APosadkaWalker* GetCapsuleComponent(){return this;}
    float GetUnscaledCapsuleHalfHeight() const{return 89.f;}
    bool IsMovingOnGround() const{return true;}
    FVector GetVelocity() const{return {};}
    bool ActWard(const APosadkaMode*);
    bool WardCamera(FMinimalViewInfo&);
};
struct Player
{
    APosadkaWalker* Pawn=nullptr;
    APosadkaWalker* GetPawn() const{return Pawn;}
    void GetPlayerViewPoint(FVector&,FRotator& Out) const{Out.Yaw=.74;}
};
struct APosadkaMode
{
    bool bChapters=true,bWardAnimated=false;
    PosadkaChapters::Rehearsal Chapters;
    PosadkaWard::Rescue WardRun;
    Trolley* WardBase=nullptr;
    Body* WardPatient=nullptr;
    Actor* ClinicCart=nullptr;
    Actor* Car=nullptr;
    APosadkaWalker* Walker=nullptr;
    Player* Driver=nullptr;
    void UpdateWardWorld();
    void PoseWard();
    void StepWard(){UpdateWardWorld();PoseWard();}
};
bool World::SweepTestByChannel(FVector A,FVector B,int,int Channel,float Radius,const FCollisionQueryParams& Q)
{
    assert(Channel==ECC_Camera && Radius==5.f && !Q.Complex && Q.Owner==Mode->Walker && Q.Ignore==Mode->ClinicCart);
    Focus=A;Eye=B;
    ++Traces;
    return Block;
}
#include "WardCamera.inl"

struct Scene
{
    APosadkaMode M;
    World Stage;
    APosadkaWalker Walker;
    Actor Cart;
    Trolley Base;
    Body Friend,Patient;
    Player Driver;
    Scene(bool Third)
    {
        Stage.Mode=&M;
        Cart.At=Base.TransformPositionNoScale({});
        Walker.At=Base.TransformPositionNoScale({0.,-165.,89.});
        Walker.bThirdPerson=Third;
        Walker.Stage=&Stage;
        Walker.Hero=&Friend;
        Friend.Partner=true;
        Friend.Visible=Third;
        Patient.Visible=true;
        M.Chapters.Book.Page=21;
        M.Driver=&Driver;
        Driver.Pawn=&Walker;
        M.Walker=&Walker;
        M.WardBase=&Base;
        M.WardPatient=&Patient;
        M.ClinicCart=&Cart;
        M.StepWard();
        assert(M.WardRun.AtGrip && M.WardRun.Ready && !Walker.ActWard(&M));
        M.WardRun.Begin();
    }
    void Stop()
    {
        FMinimalViewInfo View;
        assert(!Walker.ActWard(&M) && !Walker.WardCamera(View));
        assert(!Walker.bOnWard && !Walker.bWardBlocked && !Friend.World);
        assert(Friend.Visible==Walker.bThirdPerson && Near(Friend.At,{0.,0.,-89.}));
        const int Restored=Friend.Restores;
        assert(!Walker.ActWard(&M) && Restored==Friend.Restores);
    }
};

struct Shot
{
    FVector Friend,Patient,Eye,Axis;
    float Fov;
};
std::vector<Shot> Take(int Hz,bool Caught,bool Third)
{
    Scene S(Third);
    const auto Start=S.Walker.At;
    auto& V=S.M.WardRun;
    std::vector<Shot> Frames;
    int Cuts=0;
    float Last=0.;
    for (int I=0;I<=7*Hz;++I)
    {
        S.M.UpdateWardWorld();
        if (I)
        {
            const bool Grab=Caught && I==4*Hz;
            V.Advance(1.f/Hz,Grab || I==2*Hz,Caught && I>=4*Hz);
        }
        S.M.PoseWard();
        assert(V.Ready && V.AtGrip && V.Ground && S.Walker.ActWard(&S.M));
        assert(S.Walker.bOnWard && S.Friend.IsVisible() && S.Friend.World && S.Patient.IsVisible());
        assert(S.Friend.Time==V.T && S.Patient.Time==V.T && S.Friend.Samples==I+1 && S.Patient.Samples==I+1);
        assert(Near(S.Walker.At,Start) && Near(S.Base.At,{0.,V.Travel(),0.}) && S.Base.Bank==V.Pitch());
        assert(Near(S.Friend.At,S.Base.TransformPositionNoScale({0.,PosadkaWard::AtHead,0.})));
        assert(std::abs(S.Friend.Yaw-PosadkaWard::PullOver.Yaw)<.00001);
        const auto Patient=S.Base.TransformPositionNoScale({});
        const double FromHead=std::sqrt((S.Friend.At-Patient).SizeSquared());
        assert(std::abs(FromHead+PosadkaWard::AtHead)<1.e-6);
        FMinimalViewInfo View;
        assert(S.Walker.WardCamera(View));
        assert(View.bConstrainAspectRatio && View.AspectRatio==2.39f && View.FOV==V.Frame().Fov);
        const auto ShotView=V.Frame();
        assert(Near(S.Stage.Eye,S.Base.TransformPositionNoScale({ShotView.X,ShotView.Y,ShotView.Z})));
        assert(Near(S.Stage.Focus,S.Base.TransformPositionNoScale({ShotView.A,ShotView.B,ShotView.C})));
        assert(Near(S.Stage.Eye,View.Location) && Near(S.Stage.Focus-S.Stage.Eye,View.Rotation));
        if (I && Last!=View.FOV) ++Cuts;
        Last=View.FOV;
        if (I%(Hz/30)==0) Frames.push_back({S.Friend.At,Patient,View.Location,View.Rotation,View.FOV});
    }
    assert(V.Review() && V.Caught==Caught && V.Knock && Cuts==3);
    assert(S.Stage.Traces==7*Hz+1 && std::abs(V.Travel()-225.)<1.e-5);
    V.Reset();
    S.M.StepWard();
    assert(S.Patient.Time==-1. && !S.M.bWardAnimated && Near(S.Base.At,{}));
    S.Stop();
    return Frames;
}

int Interrupt(bool Third)
{
    int Count=0;
    for (double Time:{.35,2.01,3.65,5.52,7.}) for (int Fail=0;Fail<10;++Fail)
    {
        Scene S(Third);
        auto& V=S.M.WardRun;
        auto& W=S.Walker;
        V.T=Time;
        S.M.StepWard();
        assert(W.ActWard(&S.M));
        FMinimalViewInfo View;
        switch (Fail)
        {
        case 0: V.Reset();break;
        case 1: S.M.bChapters=false;break;
        case 2: S.M.Walker=nullptr;break;
        case 3: S.Friend.Partner=false;break;
        case 4: S.Base.Live=false;break;
        case 5: S.Patient.Partner=true;S.M.StepWard();assert(!V.Ready);break;
        case 6: S.Cart.Live=false;S.M.StepWard();assert(!V.Ready);break;
        case 7: S.Patient.Live=false;S.M.StepWard();assert(!V.Ready);break;
        case 8:
            S.Stage.Mode=nullptr;
            assert(!W.WardCamera(View) && !W.ActWard(nullptr));
            S.M.bChapters=false;
            break;
        default:
            // Остаток текущего дубля не мигает при смене результата Sweep.
            S.Stage.Block=true;
            assert(!W.WardCamera(View) && W.bWardBlocked && S.Stage.Traces==1);
            S.Stage.Block=false;
            assert(W.ActWard(&S.M) && !W.WardCamera(View) && S.Stage.Traces==1);
            assert(View.FOV==83.f && !View.bConstrainAspectRatio);
            V.Begin();
            S.M.StepWard();
            assert(W.ActWard(&S.M) && W.WardCamera(View) && S.Stage.Traces==2 && !W.bWardBlocked);
            V.Reset();
            View={};
            break;
        }
        assert(!W.WardCamera(View) && View.FOV==83.f && !View.bConstrainAspectRatio);
        S.Stop();
        assert(S.Friend.Restores==1);
        ++Count;
    }
    return Count;
}

int main()
{
    std::puts("hz,caught,third,frames,cuts,common_frames,interruptions");
    for (bool Third:{false,true}) for (bool Held:{false,true})
    {
        std::vector<Shot> Reference;
        for (int Hz:{30,60,120})
        {
            const auto Rows=Take(Hz,Held,Third);
            if (Hz==30) Reference=Rows;
            assert(Rows.size()==211);
            for (std::size_t K=0;K<Rows.size();++K)
            {
                const auto& A=Rows[K];
                const auto& B=Reference[K];
                assert(A.Fov==B.Fov && Near(A.Friend,B.Friend) && Near(A.Patient,B.Patient));
                assert(Near(A.Eye,B.Eye) && Near(A.Axis,B.Axis));
            }
            const int Cases=Hz==30 && !Held ? Interrupt(Third):0;
            std::printf("%d,%d,%d,%d,3,%zu,%d\n",Hz,Held,Third,7*Hz+1,Rows.size(),Cases);
        }
    }
}
