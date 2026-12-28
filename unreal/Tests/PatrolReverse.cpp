// C++20. Те же Guide и Barrier, что в UpdatePursuit, без UE.
// На четыре с лишним секунды перекрываем путь впереди. Сзади свободно,
// припаркован автомобиль либо активен блок. Второй вариант маршрута
// входит в дугу радиусом 11 м сразу после временного препятствия.
#include <PosadkaRoadblock.h>
#include <cassert>
#include <cstdio>
#include <numbers>
namespace {
using namespace PosadkaPursuit;
using PosadkaRoadblock::Block;
using PosadkaTraffic::Body;
using PosadkaTraffic::Touch;
struct Scene {
    Block B;
    bool Wall=true;
    unsigned Front=0,Back=0;
    World Connect() {
        World W;
        W.Context=this;
        W.Guide=[](void* Data,const Pose& P,Pose& Aim,double& Goal,double Wet) {
            static_cast<Scene*>(Data)->B.Guide(P,Aim,Goal,Wet);
        };
        W.Blocked=[](void* Data,int,const Pose& P,const Pose& Q) {
            auto& S=*static_cast<Scene*>(Data);
            if(S.Wall && Q.X>200.00001) {++S.Front;return true;}
            if(S.B.Barrier(P,Q)) {++S.Back;return true;}
            return false;
        };
        return W;
    }
};
void Run(int FPS,int Wet,int Turn,int Behind)
{
    Flow F;
    Route R;
    R.Path={{0.,0.,14.,0.},{216.,0.,14.,216.}};
    if(Turn) {
        for(int K=1;K<=32;++K) {
            const double T=std::numbers::pi*K/64.;
            const auto& Prev=R.Path.back();
            const double X=216.+11.*std::sin(T),Y=Turn*11.*(1.-std::cos(T));
            R.Path.push_back({X,Y,8.,Prev.S+std::hypot(X-Prev.X,Y-Prev.Y)});
        }
        R.Path.push_back({227.,Turn*111.,14.,R.Path.back().S+100.});
    }
    else R.Path.push_back({350.,0.,14.,350.});
    R.Length=R.Path.back().S;
    F.Roads.push_back(R);
    auto& Parked=F.Slots[0];
    Scene S;
    if(Behind==1) {
        Parked.Path=0;
        Parked.S=194.3;
        Parked.Car=R.Sample(Parked.S,3);
    } else if(Behind==2) {
        S.B.Path=0;
        S.B.Origin=R.Sample(196.5,0);
        S.B.PreviousReach=S.B.Reach=1.;
    }
    const World W=S.Connect();
    Chase C;
    C.SetStars(1);
    auto& A=C.Units[0];
    A.Path=0;
    A.S=200.;
    A.Car=R.Sample(A.S,6);
    const auto Target=Body(R.Sample(244.,6));
    bool Reverse=false;
    double Retreat=0.,MaxSpeed=0.,MaxStep=0.;
    for(int K=0;K<7*FPS;++K) {
        S.Wall=K<4.5*FPS;
        const auto P=A.Car;
        C.Advance(1./FPS,F,Target,nullptr,false,Wet,W);
        assert(A.Active() && C.InSight);
        if(S.Wall) assert(A.Car.X<=200.00001);
        if(Behind==1) assert(!Touch(A.Car,Body(Parked.Car)));
        if(Behind==2) assert(!S.B.Barrier(P,A.Car));
        if(A.Reverse>0.) {
            Reverse=true;
            MaxSpeed=std::max(MaxSpeed,A.Car.Speed);
        }
        Retreat=std::max(Retreat,200.-A.Car.X);
        MaxStep=std::max(MaxStep,std::hypot(A.Car.X-P.X,A.Car.Y-P.Y));
    }
    std::printf("%d,%d,%d,%d,%u,%u,%.6f,%.6f,%.6f,%.6f\n",FPS,Wet,Turn,Behind,S.Front,S.Back,Retreat,MaxSpeed,MaxStep,A.Car.X);
    assert(Reverse && !A.Reverse && MaxSpeed<=2.6 && MaxStep<.5 && S.Front>0);
    assert(Retreat>.4 && A.Car.X>201.);
    if(Behind==2) assert(S.Back>0);
}
}
int main() {
    std::puts("fps,wet,bend,rear,front_blocked,rear_barrier,retreat_m,max_reverse_mps,max_step_m,end_x");
    for(int FPS:{30,60,120}) for(int Wet:{0,1}) for(int Turn:{0,1,-1}) for(int Behind:{0,1,2}) Run(FPS,Wet,Turn,Behind);
}
