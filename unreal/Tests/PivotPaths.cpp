// Из unreal/ с -I Source/Posadka35. Для прогона до правки добавить перед ним
// -I <копия PosadkaPlant.h и PosadkaLocomotion.h из 0f66837>.
// PivotPaths <PosadkaData> <UtugData> > PivotPaths.csv
// PivotPaths <PosadkaData> <UtugData> --reverse > Reversal.csv
// PivotPaths <PosadkaData> <UtugData> --contact 30 -45 > left.csv
#include "PosadkaPlant.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <initializer_list>
#include <numbers>
#include <string_view>

namespace
{
using namespace PosadkaLocomotion;
using namespace PosadkaRig;
using Library=PosadkaGait::Library;
using Bones=std::array<float,27*12>;
constexpr double Rad=std::numbers::pi/180.,Walk=200.;

template<class T> void Load(T& D,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<unsigned char> B{std::istreambuf_iterator<char>(In),{}};
    assert(In && D.Load(B.data(),B.size()));
}

struct Totals
{
    int Frames=0,Contacts=0;
    double Sum=0;
    float Slip=0,Knee=0,Boot=0,DeltaVelocity=0,Low=1,High=-1;
};

// Первая секунда после команды. Включаем и стык с последним прямым шагом.
struct Trial
{
    State S;
    Feet Ground;
    Root R,Last;
    Bones Previous{};
    Vec Velocity[2]{};

    // Дополнительный отчёт фиксирует по одной вершине на каждой подошве
    // через 100 мс после начала поворота. Следим за ними и при перекате.
    struct Sample {Root At; Bones Pose; float Phase;};
    std::vector<Sample> Steps;
    void Contact(const std::vector<const Vertex*>& Mesh,int Hz,int Angle) const
    {
        assert(int(Steps.size())==Hz+1);
        std::puts("tick,hz,angle,side,phase,x_mm,y_mm,z_mm,speed_cm_s,loaded,sole_index");
        for (int Side:{0,1})
        {
            const auto& Ref=Steps[Hz/10];
            const Vertex* Point=nullptr;
            float Low=1.f;
            for (const Vertex* V:Mesh)
            {
                if ((V->P.X<0)!=bool(Side)) continue;
                const float Y=Bone(Ref.Pose.data(),*V).Point(V->P).Y;
                if (Y<Low) {Point=V; Low=Y;}
            }
            assert(Point);
            const auto Index=std::find(Mesh.begin(),Mesh.end(),Point)-Mesh.begin();
            Vec Start{},LastPoint{};
            for (int I=0;I<=Hz;++I)
            {
                const auto& Frame=Steps[I];
                const auto& Origin=Steps[0].At;
                const Vec P=Bone(Frame.Pose.data(),*Point).Point(Point->P);
                const Vec Shift{float((Origin.Y-Frame.At.Y)*.01),0,float((Frame.At.X-Origin.X)*.01)};
                const Vec World=Shift+Rotate(P,float(Frame.At.Yaw*Rad));
                if (!I) Start=LastPoint=World;
                const Vec D=World+LastPoint*(-1.f);
                const float Speed=100.f*Hz*std::hypot(D.X,D.Z);
                const bool Loaded=I && World.Y<=.008f && LastPoint.Y<=.008f;
                std::printf("%d,%d,%d,%d,%.6f,%.4f,%.4f,%.4f,%.4f,%d,%td\n",I,Hz,Angle,Side,Frame.Phase,
                    (World.Z-Start.Z)*1000,(Start.X-World.X)*1000,World.Y*1000,Speed,int(Loaded),Index);
                LastPoint=World;
            }
        }
    }

    void Measure(const std::vector<const Vertex*>& Mesh,const Bones& Pose,int Hz,Totals& Out,bool Count)
    {
        const auto Shift=[&](Vec Local,Vec Before)
        {
            // Мировое смещение в метрах. Сначала вычитаем координаты в double.
            const Vec Delta{float((Last.Y-R.Y)*.01),0,float((R.X-Last.X)*.01)};
            return Delta+Rotate(Local,float(R.Yaw*Rad))+Rotate(Before,float(Last.Yaw*Rad))*(-1);
        };
        float Low[2]{1,1};
        const Vertex* Point[2]{};
        if (Count) for (const Vertex* V:Mesh)
        {
            const int I=V->P.X<0;
            const float H=Bone(Pose.data(),*V).Point(V->P).Y;
            if (H<Low[I]) {Low[I]=H;Point[I]=V;}
        }
        for (int I:{0,1})
        {
            const int J=15+4*I;
            const auto Joint=[](const Bones& B,int K,Vec Rest){return Get(B.data(),K).Point(Rest);};
            const Vec A=Ankle(I),N{A.X,.50f,0};
            const Vec V=Shift(Joint(Pose,J,A),Joint(Previous,J,A))*float(Hz);
            if (Count)
            {
                const Vec D=Joint(Pose,J-1,N)+Joint(Previous,J-1,N)*(-1);
                assert(V.Valid(100.f) && D.Valid(1.f) && Point[I]);
                Out.Knee=std::max(Out.Knee,std::sqrt(D.Size2())*Hz);
                Out.Boot=std::max(Out.Boot,std::sqrt(V.Size2()));
                Out.DeltaVelocity=std::max(Out.DeltaVelocity,std::sqrt((V+Velocity[I]*(-1)).Size2()));
                // Сравниваем одну и ту же вершину в пределах 8 мм над полом,
                // как в Feet. Не считаем перекат с пятки на носок скольжением.
                const Vertex& P=*Point[I];
                const Vec Old=Bone(Previous.data(),P).Point(P.P);
                if (Low[I]<=.008f && Old.Y<=.008f)
                {
                    const Vec Step=Shift(Bone(Pose.data(),P).Point(P.P),Old);
                    const float Speed=100.f*Hz*std::hypot(Step.X,Step.Z);
                    Out.Sum+=Speed;
                    Out.Slip=std::max(Out.Slip,Speed);
                    ++Out.Contacts;
                }
            }
            Velocity[I]=V;
        }
        if (Count)
        {
            const float FloorY=std::min(Low[0],Low[1]);
            Out.Low=std::min(Out.Low,FloorY);
            Out.High=std::max(Out.High,FloorY);
            ++Out.Frames;
        }
        Last=R;
        Previous=Pose;
    }

    void Run(const Model& M,const Library& G,const std::vector<const Vertex*>& Mesh,
             int Hz,int Angle,bool Ramp,float Phase,Totals& Out,bool Record=false)
    {
        const float Dt=1.f/Hz;
        const double Start=Angle<0 ? -170.:170.;
        R={378981.,-412334.,0.,Start};
        S.Advance(R,Dt,false,0);
        const auto Move=[&](double X,double Y,double Heading)
        {
            R.X+=X/Hz;
            R.Y+=Y/Hz;
            R.Yaw=std::remainder(Heading,360.);
            S.Advance(R,Dt,false,0);
            assert(!S.Cut);
        };
        const double X=Walk*std::cos(Start*Rad),Y=Walk*std::sin(Start*Rad);
        for(int I=0;I<Hz;++I) Move(X,Y,Start);
        // Задаём фазу до разминки, затем полный цикл с реальной опорой.
        const int Lead=4*Hz/5;
        S.Phase=Phase+2.f-float(Walk*(Lead+1)/Hz)/Library::StrideCm(0);
        S.Phase-=std::floor(S.Phase);
        double Heading=Start;
        const int Before=Out.Contacts;
        for(int I=-Lead;I<=Hz;++I)
        {
            // Интерполяция вектора скорости, не угла. При реверсе с разгоном
            // путь проходит через ноль. Знак точного полуоборота задан тестом.
            const double End=Start+Angle;
            const double DX=Walk*std::cos(End*Rad)-X,DY=Walk*std::sin(End*Rad)-Y;
            const double F=I<=0 ? 0.:Ramp ? std::min(1.,1350.*I/(Hz*std::hypot(DX,DY))):1.;
            const double VX=X+F*DX,VY=Y+F*DY;
            if (std::hypot(VX,VY)>=5.)
            {
                double Remain=std::remainder(std::atan2(VY,VX)/Rad-Heading,360.);
                if (std::abs(Remain)>179.999) Remain=std::copysign(std::abs(Remain),double(Angle));
                Heading+=std::clamp(Remain*(1.-std::exp(-12.*Dt)),-420.*Dt,420.*Dt);
            }
            Move(VX,VY,Heading);
            if (I==0) assert(std::abs(std::remainder(S.Phase-Phase,1.f))<.001f);
            Bones B{};
            PosadkaGait::UpperBody BodyPose;
            S.Act(BodyPose);
            G.Sample(2.f+I*Dt,S.Phase,S.Move*S.Amplitude,S.Run,S.Air,0,2,B.data(),&BodyPose);
            PosadkaFooting::Align(M,B.data(),S.Run,S.Air,0);
            Ground.Apply(S,B.data(),M,0,[](Vec){return Floor{};});
            if (Record && I>=0) Steps.push_back({R,B,S.Phase});
            if (I==-1) {Previous=B;Last=R;}
            if (I>=0) Measure(Mesh,B,Hz,Out,I>0);
        }
        assert(Out.Contacts>Before+Hz/2 && S.Current==Mode::Walk);
        assert(std::abs(Heading-Start-Angle)<.5 && std::abs(S.Speed-Walk)<.01);
    }
};
}

#ifndef P35_PIVOT_PATHS_LIBRARY
int main(int argc,char** argv)
{
    const bool Record=argc==6 && std::string_view(argv[3])=="--contact";
    const bool Extra=argc==4 && std::string_view(argv[3])=="--extra";
    const bool Reverse=argc==4 && std::string_view(argv[3])=="--reverse";
    if (argc!=3 && !Record && !Extra && !Reverse) return 2;
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    if (!Record) std::puts("utug,hz,angle_deg,ramp,paths,frames,contacts,sole_cm_s,peak_cm_s,knee_m_s,boot_m_s,boot_delta_v_m_s,low_mm,high_mm");
    for(int Hero:{0,1})
    {
        Model M;
        Load(M,std::filesystem::path(argv[1+Hero])/"runtime"/(Hero ? "utug.rig":"hero.rig"));
        std::vector<const Vertex*> Mesh;
        for(const auto& V:M.Parts[Body].Rest) if (V.P.Y<=.125f) Mesh.push_back(&V);
        if (Record)
        {
            if (!Hero) continue;
            const int Hz=std::stoi(argv[4]),Angle=std::stoi(argv[5]);
            if ((Hz!=30 && Hz!=60 && Hz!=120) || !Angle || Angle< -180 || Angle>180) return 2;
            Totals T;
            Trial Path;
            Path.Run(M,G,Mesh,Hz,Angle,true,Angle<0 ? .10f:.60f,T,true);
            Path.Contact(Mesh,Hz,Angle);
            return 0;
        }
        // Промежуточные углы и другие фазы проверяем отдельным проходом.
        constexpr std::array<float,4> NormalPhase{.10f,.35f,.60f,.85f},OtherPhase{.05f,.28f,.55f,.78f};
        const std::initializer_list<int> NormalAngles{-180,-135,-90,-45,45,90,135,180};
        const std::initializer_list<int> OtherAngles{-150,-110,-75,-60,-30,30,60,75,110,150};
        // Мгновенная смена направления. Берём фазы до и после опоры каждой ноги.
        constexpr std::array<float,4> ReversePhase{.095f,.13f,.595f,.63f};
        const std::initializer_list<int> ReverseAngles{-175,-165,-150,-140,-130,-120,-105,105,120,130,140,150,165,175};
        const auto& Angles=Reverse ? ReverseAngles:Extra ? OtherAngles:NormalAngles;
        const auto& Phases=Reverse ? ReversePhase:Extra ? OtherPhase:NormalPhase;
        for(int Hz:{30,60,120}) for(int Angle:Angles) for(int Ramp:{0,1})
        {
            if ((Extra && !Ramp) || (Reverse && Ramp)) continue;
            Totals T;
            for(float Phase:Phases) Trial{}.Run(M,G,Mesh,Hz,Angle,Ramp,Phase,T);
            std::printf("%d,%d,%d,%d,4,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f\n",
                Hero,Hz,Angle,Ramp,T.Frames,T.Contacts,T.Sum/T.Contacts,T.Slip,T.Knee,T.Boot,T.DeltaVelocity,T.Low*1000,T.High*1000);
            assert(T.Frames==4*Hz && std::isfinite(T.Sum));
            assert(T.Low>-.0002f && T.High<.0002f);
            // Пределы по исходному прогону 0f66837 с запасом до 15 %.
            // Скорость колена локальная, лодыжки и её скачок за кадр мировые.
            assert(T.Knee<10.f && T.Boot<9.5f && T.DeltaVelocity<10.f && T.Slip<1000.f);
        }
    }
}
#endif
