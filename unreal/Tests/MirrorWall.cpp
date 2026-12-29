// g++ -std=c++20 -O2 Tests/MirrorWall.cpp -o MirrorWall && ./MirrorWall > mirrors.csv
// Нива 21214. Поза двери задана на каждом шаге, контакт и полёт считает код игры.
#include "../Source/Posadka35/PosadkaMirror.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaMirror;
constexpr double Dt=1./120.;

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

// Сухая ровная дорога и вертикальная кромка на высоте зеркала.
// Поперечная кромка начинается в 86 см от оси, мимо двери и пятки.
struct Kerb final : Scene
{
    int S=1;
    bool Front=false;
    bool Trace(Vec A,Vec B,Plane& Hit) const override
    {
        const Vec N=Front ? Vec{0,0,-1} : Vec{double(S),0,0};
        const double Start=A.Dot(N)+(Front ? 0. : 1.);
        const double End=B.Dot(N)+(Front ? 0. : 1.);
        double Near=2.;
        if (A.Y>0. && B.Y<=0.)
        {
            Near=A.Y/(A.Y-B.Y);
            Hit={A+(B-A)*Near,{0,1,0}};
        }
        if (Start*End<=0. && Start!=End)
        {
            const double T=Start/(Start-End);
            const Vec V=A+(B-A)*T;
            if (T<Near && V.Y>=1.09 && V.Y<=1.24 && (!Front || -S*V.X>.86))
            {
                Hit={V,Start>=0. ? N : N*(-1.)};
                return true;
            }
        }
        return Near<=1.;
    }
};

struct Trial
{
    Kerb World;
    Pair Rig;
    Pose Body;
    PosadkaPanels::Rack Rack;
    PosadkaDamage::Field Grid;

    Trial(int S,bool Front) { World.S=S; World.Front=Front; }
    Mount& Active() { return Rig.Side[World.S>0]; }
    void Step(double X,double Z)
    {
        Body.Origin={-World.S*X,0,Z};
        Rig.Step(Dt,Body,Rack,Grid,World);
        const auto& Other=Rig.Side[World.S<0];
        Check(!Other.Free && Other.Fold==0. && Other.Work==0.,"opposite mirror hit");
    }
    void Strike()
    {
        Step(World.Front ? 0. : -.040,World.Front ? -.540 : 0.);
        Step(World.Front ? 0. : -.040+8.*Dt,World.Front ? -.540+8.*Dt : 0.);
        Check(Active().Free && Active().Free->Axis.Mode==2 && Rig.Moving(),"strong strike did not release");
    }
    double Gap(bool Ground)
    {
        auto P=Active().Render(World.S,{});
        if (!Active().Free) PosadkaLampPose::Compose(P,Body);
        double Min=10.;
        for (const auto V:Mount::Shape(World.S))
        {
            const auto W=Mount::At(P,V);
            if (Ground) Min=std::min(Min,W.Y);
            else if (!World.Front) Min=std::min(Min,1.+World.S*W.X);
            else if (-World.S*W.X>.86) Min=std::min(Min,-W.Z);
        }
        return Min;
    }
};

void Brush(int S)
{
    // Скорость вдоль стены 8 м/с, в стену 0,3 м/с. Подмена нормальной
    // скорости полной оторвала бы корпус даже при скользящем касании.
    Trial T(S,false);
    T.Step(.016,0.);
    T.Step(.016+.3*Dt,8.*Dt);
    const auto& M=T.Active();
    Check(!M.Free && M.Fold>0. && M.Work>0. && M.Work<.23,"glancing hit used full speed");
    const double Angle=M.Fold;
    for (int I=2;I<=120;++I) T.Step(.016+.3*Dt,8.*I*Dt);
    Check(!M.Free && M.Fold==Angle && !M.Work && T.Gap(false)>=0.,"repeated glancing hit");
}

void Clear(int S)
{
    Trial T(S,false);
    for (int I=0;I<=120;++I) T.Step(.017,8.*I*Dt);
    Check(T.Gap(false)>=0. && T.Gap(false)<.001,"grazing pass too far");
    Check(!T.Rig.Broken() && T.Active().Work==0.,"grazing pass damaged mirror");
    T.World.Front=true;
    T.Step(0.,-1.8);
    T.Step(0.,.5);
    Check(!T.Rig.Broken() && T.Active().Work==0.,"teleport caused strike");
    T.Rig.Pause();
    T.Step(0.,-.54);
    T.Rig.Pause();
    T.Step(0.,-.45);
    Check(!T.Rig.Broken() && T.Active().Work==0.,"paused transfer caused strike");
}

void Jump(int S)
{
    // Перенос кузова за зеркало не должен ускорять уже оторванную деталь.
    // Эталон — тот же шаг с явным разрывом истории позы.
    auto Run=[&](bool Pause)
    {
        Trial T(S,false);
        T.Strike();
        if (Pause) T.Rig.Pause();
        T.Step(.6,2.5);
        Check(bool(T.Active().Free),"jump lost mirror");
        const auto& P=*T.Active().Free;
        return std::array<Vec,3>{P.Position,P.Velocity,P.Omega};
    };
    const auto Expected=Run(true),Actual=Run(false);
    Check(Norm(Expected[1])<10.,"paused jump accelerated mirror");
    for (int I=0;I<3;++I) Check(Norm(Expected[I]-Actual[I])<1.e-9,"jump changed free flight");
}

void Fold(int S,bool Front)
{
    Trial T(S,Front);
    T.Step(Front ? 0. : .016,Front ? -.497 : 0.);
    T.Step(Front ? 0. : .016+Dt,Front ? -.497+Dt : 0.);
    const auto& M=T.Active();
    Check(T.Rig.Broken() && !M.Free && !T.Rig.Moving(),"weak contact did not fold");
    Check(M.Fold>0. && M.Fold<=.45 && std::abs(M.Work-.23)<1.e-8,"wrong fold or work");
    const auto P=M.Render(S,{});
    Check(Norm(Mount::At(P,Mount::Hinge(S))-Mount::Hinge(S))<1.e-8,"pivot moved");
    const double Gap=T.Gap(false);
    Check(Gap>=0. && Gap<.03,"fold left casing inside wall or too far");
    const double Angle=M.Fold;
    std::cout<<S<<','<<Front<<",1,"<<M.Work<<','<<Angle<<','<<1000.*Gap<<",0,0,0\n";
    T.Rig.Pause();
    Check(!M.Sampled && !M.Work && M.Fold==Angle,"pause changed fold");
    for (int I=0;I<120;++I) T.Step(-S*T.Body.Origin.X,T.Body.Origin.Z);
    Check(!M.Free && M.Fold==Angle && !M.Work,"stationary repeated contact");
}

void NoRoad(int S)
{
    struct Empty final : Scene
    {
        bool Trace(Vec,Vec,Plane&) const override { return false; }
    } Void;
    Trial T(S,false);
    T.Strike();
    auto& M=T.Active();
    for (int I=0;I<1200 && T.Rig.Moving();++I) M.Fly(Dt,Void);
    Check(M.Lost && !T.Rig.Moving() && T.Rig.Broken(),"free fall never retired");
    T.Rig={};
    Check(!M.Lost && !T.Rig.Broken(),"missing mirror after repair");
}

void Advance(int S)
{
    // После первого касания самой выступающей оказывается другая часть
    // обода. Продолжаем медленно давить до механического упора.
    for (bool Front:{false,true})
    {
        Trial T(S,Front);
        bool Turned=false;
        for (int I=0;I<=72;++I)
        {
            const double X=.01+.002*I;
            T.Step(Front ? 0. : X,Front ? -.51+X : 0.);
            const auto& M=T.Active();
            if (M.Free) break;
            Turned|=M.Fold>.03;
            Check(T.Gap(false)>-.005,"slow push crossed wall");
        }
        Check(Turned && T.Active().Free,"continued push missed fold or stop");
    }
    Trial T(S,true);
    T.Step(0.,-.405);
    T.Step(0.,-.405-Dt);
    const auto& M=T.Active();
    Check(!M.Free && M.Fold<-.01 && M.Fold>=-1.15,"did not fold toward front in reverse");
}

void Break(int S,bool Front)
{
    Trial T(S,Front);
    T.Strike();
    const auto& M=T.Active();
    const auto& Part=*M.Free;
    Check(std::abs(M.Work-14.72)<1.e-7 && Part.Position.Y>1.13,"wrong release work or height");
    const auto Delta=Norm(Part.Position-Mount::At(T.Body,Mount::Center(S)));
    Check(Delta<.04,"release jumped away from wall");
    const double Gap=T.Gap(false);
    Check(Gap>=-.002,"release crossed wall");
    // Land — первый отсчёт на дороге с частотой 120 Гц.
    int Tick=0,Land=0;
    double Spin=0.;
    for (;Tick<1200 && T.Rig.Moving();)
    {
        ++Tick;
        // После лобового контакта машина продолжает ехать вдоль кромки.
        // После бокового удара отходит от неё со скоростью 1 м/с.
        if (Front) T.Step(0.,-.540+8.*(Tick+1)*Dt);
        else T.Step(-.040+8.*Dt-Tick*Dt,0.);
        const double H=T.Gap(true);
        Check(H>=-1.e-6 && H<1.4,"tunnelled through road or excessive launch");
        if (!Land && H<1.e-5) Land=Tick;
        Spin=std::max(Spin,Norm(Part.Omega));
    }
    Check(Land*Dt>.20 && Land*Dt<1. && Spin>.1,"free fall or spin missing");
    Check(!T.Rig.Moving() && Part.Axis.Mode==3 && T.Gap(true)<.001,"did not settle on road");
    const auto Rest=Part.Position;
    for (int I=0;I<60;++I) T.Step(0.,20.+I*Dt);
    Check(Norm(Part.Position-Rest)<1.e-9 && T.Rig.Broken(),"sleeping part followed car");
    std::cout<<S<<','<<Front<<",8,"<<M.Work<<','<<M.Fold<<','<<1000.*Gap<<','<<Land*Dt
             <<','<<Tick*Dt<<','<<1000.*T.Gap(true)<<'\n';
    T.Rig={};
    Check(!T.Rig.Moving() && !T.Rig.Broken() && !M.Sampled && !M.Work,"repair missed state");
    T.Step(0.,-.44);
    Check(!T.Rig.Broken() && M.Sampled,"repaired mirror struck along old path");
}
}

int main()
{
    std::cout<<std::fixed<<std::setprecision(6)
             <<"side,front,speed_mps,work_J,fold_rad,wall_gap_mm,land_s,sleep_s,road_gap_mm\n";
    int Errors=0;
    for (int S:{-1,1})
    {
        try { Clear(S); Brush(S); Jump(S); Advance(S); NoRoad(S); }
        catch (const std::exception& E)
        {
            ++Errors;
            std::cerr<<"side="<<S<<": "<<E.what()<<'\n';
        }
        for (bool Front:{false,true}) for (bool Strong:{false,true})
        {
            try
            {
                if (Strong) Break(S,Front);
                else Fold(S,Front);
            }
            catch (const std::exception& E)
            {
                ++Errors;
                std::cerr<<"side="<<S<<" front="<<Front<<" strong="<<Strong<<": "<<E.what()<<'\n';
            }
        }
    }
    return Errors ? 1 : 0;
}
