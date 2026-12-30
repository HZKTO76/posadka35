// bash Tests/WestCamera.sh Saved/WestCamera
// ActWest / WestCamera из проекта. Трансформ фургона, герой и ответы
// коллизии — адаптеры. Проверяем направление взгляда до пересчёта в Euler.
#include "PosadkaWestDrive.h"
#include "PosadkaWestStage.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

namespace W=PosadkaWest;
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    FVector operator+(FVector R) const{return {X+R.X,Y+R.Y,Z+R.Z};}
    FVector operator-(FVector R) const{return {X-R.X,Y-R.Y,Z-R.Z};}
    FVector operator*(double Scale) const{return {X*Scale,Y*Scale,Z*Scale};}
    double SizeSquared() const{return X*X+Y*Y+Z*Z;}
    FVector Rotation() const{return *this;}
};
static bool Near(FVector A,FVector B){return (A-B).SizeSquared()<1.e-10;}
struct FMinimalViewInfo
{
    FVector Location,Rotation;
    float FOV=90.f,AspectRatio=1.f;
    bool bConstrainAspectRatio=false;
};
struct Actor{bool Live=true;};
static bool IsValid(const Actor* A){return A && A->Live;}
struct Van:Actor
{
    W::View Pose{};
    const Van& GetActorTransform() const{assert(Live);return *this;}
    double GetRotation() const{return Pose.Yaw;}
    FVector TransformPositionNoScale(FVector P) const
    {
        const auto [X,Y,Z,Yaw,Pitch,Roll]=Pose;
        const double Side=P.Y*std::cos(Roll)+P.Z*std::sin(Roll);
        const double Height=P.Z*std::cos(Roll)-P.Y*std::sin(Roll);
        const double Along=P.X*std::cos(Pitch)-Height*std::sin(Pitch);
        return {100.*X+Along*std::cos(Yaw)-Side*std::sin(Yaw),
                100.*Y+Along*std::sin(Yaw)+Side*std::cos(Yaw),
                100.*Z+P.X*std::sin(Pitch)+Height*std::cos(Pitch)};
    }
};
struct FRotator{static constexpr double ZeroRotator=0.;};
struct Body:Actor
{
    FVector At;
    bool Visible=false;
    int Restores=0,Samples=0;
    double Time=-1.,Yaw=0.;
    bool IsVisible() const{return Visible;}
    void SetVisibility(bool Show,bool Children){assert(Children && Live);Visible=Show;}
    void SetWorldLocationAndRotation(FVector P,double Angle){assert(Live);At=P;Yaw=Angle;}
    void SetRelativeLocationAndRotation(FVector P,double Angle)
    {
        assert(Live && Angle==0.);
        At=P;
        ++Restores;
    }
    void WardTake(const PosadkaWard::Rescue& Grip){assert(Visible && Live);Time=Grip.T;++Samples;}
};

struct APosadkaMode;
#define SCENE_QUERY_STAT(x) 1
struct FCollisionQueryParams
{
    int Id;
    bool Complex;
    const Actor* Owner;
    const Actor* Ignore[2]={};
    int Count=0;
    void AddIgnoredActor(const Actor* A){assert(Count<2 && Owner!=A);Ignore[Count++]=A;}
};
struct FHitResult{FVector Location;};
enum {ECC_Camera};
struct FQuat{static constexpr int Identity=0;};
struct FCollisionShape{static float MakeSphere(float R){return R;}};
struct World
{
    APosadkaMode* Mode=nullptr;
    double BlockAt=-1.;
    FVector Aim,Eye,Hit;
    int Traces=0;
    template<class T> T* GetAuthGameMode() const{return Mode;}
    bool SweepSingleByChannel(FHitResult&,FVector,FVector,int,int,float,const FCollisionQueryParams&);
};
struct APosadkaWalker:Actor
{
    Body* Hero=nullptr;
    World* Stage=nullptr;
    bool bThirdPerson=false,bOnWest=false;
    int Stops=0,Consumed=0;
    World* GetWorld() const{return Stage;}
    void ConsumeMovementInputVector(){++Consumed;}
    APosadkaWalker* GetCharacterMovement(){return this;}
    void StopMovementImmediately(){++Stops;}
    APosadkaWalker* GetCapsuleComponent(){return this;}
    float GetUnscaledCapsuleHalfHeight() const{return 89.f;}
    bool ActWest(const APosadkaMode*);
    bool WestCamera(FMinimalViewInfo&);
};
struct APosadkaMode
{
    W::Escape WestRun;
    bool bChapters=true;
    APosadkaWalker* Walker=nullptr;
    Van* WestVan=nullptr;
    Actor* ClinicCart=nullptr;
};
bool World::SweepSingleByChannel(FHitResult& Out,FVector A,FVector B,int,int Channel,float Radius,const FCollisionQueryParams& Q)
{
    assert(Channel==ECC_Camera && Radius==9.f && !Q.Complex && Q.Owner==Mode->Walker);
    assert(Q.Count==2 && Q.Ignore[0]==Mode->ClinicCart && Q.Ignore[1]==Mode->WestVan);
    ++Traces;
    Aim=A;
    Eye=B;
    if (BlockAt<0.) return false;
    assert(BlockAt<std::sqrt((B-A).SizeSquared()));
    Out.Location=Hit=A+(B-A)*(BlockAt/std::sqrt((B-A).SizeSquared()));
    return true;
}
#include "WestCamera.inl"

struct Scene
{
    APosadkaMode M;
    APosadkaWalker Walker;
    Van Vehicle;
    Actor Cart;
    Body Friend;
    World Stage;
    explicit Scene(bool Third)
    {
        Walker.bThirdPerson=Friend.Visible=Third;
        Walker.Hero=&Friend;
        Walker.Stage=&Stage;
        Stage.Mode=&M;
        M.Walker=&Walker;
        M.ClinicCart=&Cart;
        M.WestVan=&Vehicle;
        FMinimalViewInfo View;
        assert(!Walker.ActWest(&M) && !Walker.WestCamera(View));
        M.WestRun.Begin(false,true,W::Path().Length());
    }
    FMinimalViewInfo Frame()
    {
        const auto& V=M.WestRun;
        Vehicle.Pose=W::Path().Place(V);
        const int Before=Friend.Samples;
        assert(Walker.ActWest(&M) && Walker.bOnWest);
        assert(Friend.Visible==(V.LoadTime()<1.14));
        if (Friend.Visible)
        {
            assert(Friend.Time==V.Time && Friend.Samples==Before+1 && Friend.Yaw==Vehicle.Pose.Yaw);
            assert(Near(Friend.At,Vehicle.TransformPositionNoScale({-579.,0.,0.})));
        }
        else assert(Friend.Samples==Before);
        FMinimalViewInfo View;
        assert(Walker.WestCamera(View));
        const auto Cut=W::Shot(V);
        const auto At=[&](W::Mark P){return Vehicle.TransformPositionNoScale({P.X,P.Y,P.Z});};
        assert(View.FOV==float(Cut.Fov) && View.AspectRatio==2.39f && View.bConstrainAspectRatio);
        assert(Near(Stage.Aim,At(Cut.Look)) && Near(Stage.Eye,At(Cut.Eye)));
        if (Stage.BlockAt>=0. && Stage.BlockAt<300.)
        {
            const auto Roof=At({-31.,0.,368.});
            assert(Near(View.Location,Roof) && Near(View.Rotation,At({98.,0.,123.})-Roof));
        }
        else
        {
            assert(Near(View.Location,Stage.BlockAt<0. ? Stage.Eye:Stage.Hit));
            assert(Near(View.Rotation,Stage.Aim-View.Location));
        }
        return View;
    }
    void Released()
    {
        const int Before=Stage.Traces;
        FMinimalViewInfo View;
        assert(!Walker.ActWest(Stage.Mode) && !Walker.WestCamera(View));
        assert(!Walker.bOnWest && Friend.Visible==Walker.bThirdPerson && Near(Friend.At,{0.,0.,-89.}));
        assert(View.FOV==90.f && !View.bConstrainAspectRatio && Stage.Traces==Before);
        const int Saved=Friend.Restores;
        assert(!Walker.ActWest(Stage.Mode) && Friend.Restores==Saved);
    }
};

static int Interrupt(bool Third)
{
    int Cases=0;
    for (double At:{0.,3200.}) for (int Fail=0;Fail<5;++Fail)
    {
        Scene S(Third);
        auto& V=S.M.WestRun;
        if (At>0.) {V.At=At;V.Now=W::Stage::Roadway;}
        for (double D:{-1.,350.,299.99,0.,-1.})
        {
            S.Stage.BlockAt=D;
            S.Frame();
        }
        // R из активной поездки сразу начинает погрузку без выхода.
        V.Begin(true,false,W::Path().Length());
        S.Frame();
        assert(S.Friend.Visible && S.Friend.Time==0. && S.Walker.Stops==1 && S.Walker.Consumed==1);
        if (At>0.) {V.At=At;V.Now=W::Stage::Roadway;S.Frame();}
        if (Fail==0) V={};
        if (Fail==1) S.M.bChapters=false;
        if (Fail==2) S.M.Walker=nullptr;
        if (Fail==3) S.Vehicle.Live=false;
        if (Fail==4) S.Stage.Mode=nullptr;
        S.Released();
        assert(S.Friend.Restores==1);
        ++Cases;
    }
    return Cases;
}

int main()
{
    std::puts("hz,third,frames,common_frames,loading_cuts,interruptions");
    for (bool Third:{false,true})
    {
        std::vector<FMinimalViewInfo> Reference;
        for (int Hz:{30,60,120})
        {
            Scene S(Third);
            auto& V=S.M.WestRun;
            int Cuts=0,Mask=0;
            float Last=0.f;
            std::size_t Common=0;
            for (int I=0;I<Hz*450;++I)
            {
                const auto Frame=S.Frame();
                Mask|=1<<int(V.Now);
                if (V.Now==W::Stage::Loading && I && Last!=Frame.FOV) ++Cuts;
                Last=Frame.FOV;
                if (I%(Hz/30)==0)
                {
                    if (Hz==30) Reference.push_back(Frame);
                    assert(Common<Reference.size());
                    const auto& Match=Reference[Common++];
                    assert(Near(Frame.Location,Match.Location) && Near(Frame.Rotation,Match.Rotation) && Frame.FOV==Match.FOV);
                    if (V.Now==W::Stage::Finish) break;
                    if (V.NeedHelp()) assert(V.Answer(3));
                }
                W::Path().Step(V,{true,false,0},1./Hz);
            }
            assert(V.Now==W::Stage::Finish && V.Pick==3 && Mask==62 && Cuts==5 && Common==Reference.size());
            assert(S.Walker.Consumed==1 && S.Walker.Stops==1 && S.Friend.Restores==0);
            V={};
            S.Released();
            const int Frames=S.Stage.Traces;
            // Новый дубль после полного выхода снова останавливает капсулу.
            V.Begin(false,true,W::Path().Length());
            S.Frame();
            assert(S.Walker.Stops==2 && S.Walker.Consumed==2 && S.Friend.Visible);
            V={};
            S.Released();
            assert(S.Friend.Restores==2);
            std::printf("%d,%d,%d,%zu,%d,%d\n",Hz,Third,Frames,Common,Cuts,Hz==30 ? Interrupt(Third):0);
        }
    }
}
