// Feet <PosadkaData> <UtugData>. Сравнение на одинаковых трассах с 9e05a6d.
#include "../Source/Posadka35/PosadkaPlant.h"
#include <fstream>
#include <cstdio>
#include <cassert>
#include <filesystem>
#include <iterator>
namespace
{
using namespace PosadkaLocomotion;
using namespace PosadkaRig;
using Library=PosadkaGait::Library;
using Bones=std::array<float,324>;
constexpr float Rad=.01745329252f;

template<class T> void Load(T& D,const std::filesystem::path& Name)
{
    std::ifstream In(Name,std::ios::binary);
    std::vector<unsigned char> B{std::istreambuf_iterator<char>(In),{}};
    assert(D.Load(B.data(),B.size()));
}

struct Old
{
    float Phase=0,Move=0,Run=0;
    void Step(float V,float Dt)
    {
        Move+=std::clamp(std::min(V/200.f,1.f)-Move,-9*Dt,9*Dt);
        Run=Smooth((V-220)/180);
        Phase=std::fmod(Phase+V*Dt/Library::StrideCm(Run),1.f);
    }
};

struct Stats
{
    int Pairs=0,Count=0;
    float Worst=0,Bottom=1,Top=-1,JointPeak=0,MaxBoneError=0,High=0;
    double Slip=0,Total=0;
    bool Stance[2]{};
    Vec Last[2]{};
    Bones Prev{};
    Root Before;
    bool Started=false;
    void Observe(const Model& M,const Bones& B,Root R,float Phase,float Run,float Dt)
    {
        const auto World=[&](Vec P,Root Origin)
        {
            return Rotate(P,float(Origin.Yaw)*Rad)+Vec{float(R.Y-Origin.Y)*.01f,0,float(Origin.X-R.X)*.01f};
        };
        float Low[2]={1,1};
        for(int I:{0,1})
        {
            const int J=13+I*4;
            const Vec A=Ankle(I);
            const Vec Hip=Get(B.data(),J).Point({A.X,.94f,0});
            const Vec Knee=Get(B.data(),J+1).Point({A.X,.5f,0});
            const Vec Boot=Get(B.data(),J+2).Point(A);
            const auto Len=[](Vec V){return std::sqrt(V.Size2());};
            MaxBoneError=std::max({MaxBoneError,std::abs(Len(Hip+Knee*(-1))-.44f),std::abs(Len(Knee+Boot*(-1))-.42f)});
            assert(Boot.Valid(2) && Knee.Valid(2));
            const bool Planted=Support(Phase,I,Run)>.999f;
            if(Started)
            {
                const Vec PrevPoint=World(Last[I],Before);
                const Vec Delta=World(Boot,R)+PrevPoint*(-1);
                High=std::max(High,Len(Delta)/Dt);
                if(Planted && Stance[I])
                {
                    const float Shift=1000.f*std::hypot(Delta.X,Delta.Z);
                    Worst=std::max(Worst,Shift);
                    Slip+=Shift;
                    ++Pairs;
                }
            }
            Last[I]=Boot;
            Stance[I]=Planted;
        }
        int Id[2]={-1,-1};
        const auto& Mesh=M.Parts[Body].Rest;
        for(int J=0;J<int(Mesh.size());++J)
        {
            const auto& V=Mesh[J];
            if(V.P.Y>.125f) continue;
            const int I=V.P.X<0;
            const float Y=Bone(B.data(),V).Point(V.P).Y;
            if(Y<Low[I]){Low[I]=Y;Id[I]=J;}
        }
        for(int I:{0,1})
        {
            assert(Id[I]>=0);
            if(!Started || Low[I]>.008f) continue;
            const auto& V=Mesh[Id[I]];
            const Vec OldP=Bone(Prev.data(),V).Point(V.P);
            if(OldP.Y>.008f) continue;
            const Vec D=World(Bone(B.data(),V).Point(V.P),R)+World(OldP,Before)*(-1);
            const float Roll=100.f*std::hypot(D.X,D.Z)/Dt;
            Total+=Roll;
            JointPeak=std::max(JointPeak,Roll);
            ++Count;
        }
        const float FloorY=std::min(Low[0],Low[1]);
        Bottom=std::min(Bottom,FloorY);Top=std::max(Top,FloorY);
        Before=R;Prev=B;Started=true;
    }
};

enum Test { Straight,Curve,Stop,Change,Reverse,Blocked };
void Route(int Hz,int Hero,const Model& M,const Library& G,Test RouteId,float Speed)
{
    constexpr const char* Name[]={"level","curve","stop","change","reverse","blocked"};
    const float Dt=1.f/Hz;
    State S;Feet Ground;Old Legacy;Stats A,Z;
    Root R{378981.,-412334.,0.,150.};
    S.Advance(R,Dt,false,0);
    for(int I=0;I<4*Hz;++I)
    {
        const float T=I*Dt;
        const bool StopNow=RouteId==Stop && T>=2.29f;
        const bool Stuck=RouteId==Blocked && T>=2.29f;
        const float V=StopNow ? 0.f:RouteId==Change ? 275.f+235.f*std::sin(3.14159265f*T):Speed;
        const float Yaw=RouteId==Curve ? 120.f:0;
        R.Yaw=std::remainder(R.Yaw+Yaw*Dt,360.);
        double Travel=R.Yaw;
        if(RouteId==Reverse && I>=2*Hz)
        {
            R.Yaw=std::min(330.,150.+420.*(I-2*Hz+1)*Dt);
            Travel=330.;
        }
        if(!Stuck)
        {
            R.X+=V*Dt*std::cos(Travel*Rad);
            R.Y+=V*Dt*std::sin(Travel*Rad);
        }
        S.Advance(R,Dt,false,0);
        Legacy.Step(V,Dt);
        Bones B{},C{};
        G.Sample(T,Legacy.Phase,Legacy.Move,Legacy.Run,0,0,2,B.data());
        PosadkaFooting::Align(M,B.data(),Legacy.Run,0,0);
        PosadkaGait::UpperBody Inertia;
        S.Act(Inertia);
        G.Sample(T,S.Phase,S.Move*S.Amplitude,S.Run,0,0,2,C.data(),&Inertia);
        PosadkaFooting::Align(M,C.data(),S.Run,0,0);
        Ground.Apply(S,C.data(),M,0,[](Vec){return Floor{};});
        if(I>=Hz)
        {
            A.Observe(M,B,R,Legacy.Phase,Legacy.Run,Dt);
            Z.Observe(M,C,R,S.Phase,S.Run,Dt);
        }
    }
    std::printf("%d,%d,%s,%.0f,%d,%d,%.4f,%.4f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.6f\n",
        Hz,Hero,Name[RouteId],Speed,A.Count,Z.Count,A.Total/std::max(A.Count,1),Z.Total/std::max(Z.Count,1),
        A.Worst,Z.Worst,A.JointPeak,Z.JointPeak,A.High,Z.High,Z.Bottom*1000,Z.Top*1000,Z.MaxBoneError*1000);
    assert(Z.Count>0 && Z.MaxBoneError<.00004f && Z.Bottom>-.0002f);
    assert(Z.Total/Z.Count<A.Total/A.Count);
    assert(Z.JointPeak<A.JointPeak);
    if(Speed<=200 && RouteId!=Change) assert(Z.Top<.0002f);
    if(RouteId==Blocked) assert(S.Current==Mode::Rest && S.Move==0);
}

void Terrain(int Hz,const Model& M,const Library& G)
{
    State S;Feet F;
    Root R;
    const float Dt=1.f/Hz;
    for(int I=0;I<Hz*3;++I)
    {
        S.Advance(R,Dt,false,0);
        Bones B{};
        G.Sample(I*Dt,S.Phase,S.Move,S.Run,0,0,2,B.data());
        PosadkaFooting::Align(M,B.data(),S.Run,S.Air,0);
        const auto Before=B;
        F.Apply(S,B.data(),M,0,[&](Vec P)
        {
            return I<Hz ? Floor{P.X>0 ? .08f:0.f,{0,1,0}}:
                I<2*Hz ? Floor{.11f*P.X,{-.11f,.994f,0}}:Floor{1.f,{}};
        });
        const auto Height=[&](int J){return Get(B.data(),15+J*4).Point(Ankle(J)).Y;};
        if(I==Hz-1) assert(Height(0)>Height(1)+.073f);
        if(I==2*Hz-1) assert(Height(0)>Height(1)+.012f);
        if(I==3*Hz-1) assert(std::abs(Height(0)-Height(1))<.01f);
        assert(std::equal(B.begin()+300,B.end(),Before.begin()+300));
        for(float X:B) assert(std::isfinite(X));
    }
    for(int I=0;I<Hz;++I)
    {
        S.Advance(R,Dt,true,300.f-I*Dt*600);
        Bones B{};
        G.Sample(I*Dt,S.Phase,S.Move,S.Run,S.Air,300.f-I*Dt*600,2,B.data());
        const auto Before=B;
        F.Apply(S,B.data(),M,0,[](Vec){assert(false);return Floor{};});
        assert(B==Before);
    }
}

}
int main(int argc,char** argv)
{
    assert(argc==3);
    setvbuf(stdout,nullptr,_IONBF,0);
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    std::puts("hz,hero,route,cm_s,old_pairs,new_pairs,old_sole_cm_s,new_sole_cm_s,old_stance_mm,new_stance_mm,old_peak_cm_s,new_peak_cm_s,old_boot_m_s,new_boot_m_s,low_mm,high_mm,bone_error_mm");
    for(int I:{0,1})
    {
        Model M;
        Load(M,std::filesystem::path(argv[1+I])/"runtime"/(I ? "utug.rig":"hero.rig"));
        for(int Hz:{30,60,120})
        {
            for(float V:{50,100,150,200,310,550}) Route(Hz,I,M,G,Straight,V);
            for(auto Q:{Curve,Stop,Change,Reverse,Blocked}) Route(Hz,I,M,G,Q,200);
            Terrain(Hz,M,G);
        }
    }
}
