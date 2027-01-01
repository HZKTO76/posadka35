// RunTurns <PosadkaData> <UtugData> [--air | поток PivotView | --weave файл] [--baseline]. Открытая площадка, вид от плеча.
// Скорости, ускорение и правило BodyYaw из PosadkaWalker. Скорость меняем
// линейно как в PivotPaths, без трения CharacterMovement и препятствий UE.
#include "PosadkaPlant.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string_view>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaLocomotion;
using Library=PosadkaGait::Library;
using Bones=std::array<float,27*12>;
constexpr double Rad=std::numbers::pi/180.;
template<class T> void Load(T& D,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<unsigned char> B{std::istreambuf_iterator<char>(In),{}};
    assert(In && D.Load(B.data(),B.size()));
}

struct Path
{
    const char* Name;
    double Speed;
    int PeriodMs;
    int Angles[4];
    // Пределы по 83ed13f. Одна и та же нога может стоять дольше одного
    // шага при торможении. Не улучшаем скольжение исчезновением опоры.
    double MinFootPct,MaxAirPct,MaxFlightMs,MaxHoldMs;
};
struct Stats
{
    int Frames=0,Pairs=0,Air=0,Both=0,Foot[2]{},LongestAir=0,LongestHold=0;
    double Total=0;
    float Worst=0,Low=1,High=-1;
    double PeakY[2]{},PeakAcc[2]{},SumAcc2[2]{},KneeSpeed=0;
    int Flights=0; // Серии отсчётов в окне проверки, включая неполные на границах.
};

void Play(const Model& M,const Library& G,int Hz,const Path& Way,float Offset,Stats& T,std::ofstream* Clip)
{
    const float Dt=1.f/Hz;
    State S;
    Feet Ground;
    constexpr double Start=163.;
    Root R{378981.,-412334.,0.,Start};
    S.Advance(R,Dt,false,0);
    S.Phase=Offset;
    double VX=Way.Speed*std::cos(Start*Rad),VY=Way.Speed*std::sin(Start*Rad);
    Bones Prev{};
    double LastV[3]{};
    bool InFlight=false;
    int Hover=0,Hold[2]{},Touches[2]{};
    const int Period=Way.PeriodMs*Hz/1000;
    assert(Period*1000==Way.PeriodMs*Hz);
    for (int Frame=-Hz;Frame<4*Period;++Frame)
    {
        const double Angle=(Start+(Frame<0 ? 0:Way.Angles[Frame/Period]))*Rad;
        const double DX=Way.Speed*std::cos(Angle)-VX,DY=Way.Speed*std::sin(Angle)-VY;
        const double W=std::min(1.,1350.*Dt/std::max(1.e-12,std::hypot(DX,DY)));
        VX+=W*DX;
        VY+=W*DY;
        const double OldYaw=R.Yaw;
        if (std::hypot(VX,VY)>=5.)
        {
            double Turn=std::remainder(std::atan2(VY,VX)/Rad-R.Yaw,360.);
            if (std::abs(Turn)>179.99999) Turn=180.;
            R.Yaw=std::remainder(R.Yaw+std::clamp(Turn*(1.-std::exp(-12.*Dt)),-420.*Dt,420.*Dt),360.);
        }
        R.X+=VX*Dt;
        R.Y+=VY*Dt;
        S.Advance(R,Dt,false,0);
        assert(!S.Cut && std::abs(S.YawStep)<=420.*Dt+.001);
        Bones B{};
        PosadkaGait::UpperBody BodyPose;
        S.Act(BodyPose);
        G.Sample(2.f+Frame*Dt,S.Phase,S.Move*S.Amplitude,S.Run,S.Air,0,2,B.data(),&BodyPose);
        PosadkaFooting::Align(M,B.data(),S.Run,S.Air,0);
        const Bones Raw=B;
        Ground.Apply(S,B.data(),M,0,[](Vec){return Floor{};});
        if (Frame>=0 && Frame%Period==Period-1)
        {
            // На последнем кадре перед очередной командой повторяем позу
            // без хода часов. Затем проверяем сброс истории при переносе.
            auto Pause=S;
            Pause.Advance(R,0.f,false,0);
            auto FeetCopy=Ground;
            auto Repeat=Raw;
            FeetCopy.Apply(Pause,Repeat.data(),M,0,[](Vec){return Floor{};});
            for (size_t K=0;K<B.size();++K) assert(std::abs(B[K]-Repeat[K])<.00002f);
            Root Next=R;
            Next.Y+=900.;
            Pause.Advance(Next,Dt,false,0);
            assert(Pause.Cut);
            auto Cut=Raw;
            FeetCopy.Apply(Pause,Cut.data(),M,0,[](Vec){assert(false);return Floor{};});
            assert(Cut==Raw);
            Pause.Advance(Next,Dt,false,0);
            auto Fresh=Raw;
            FeetCopy.Apply(Pause,Cut.data(),M,0,[](Vec){return Floor{};});
            Feet{}.Apply(Pause,Fresh.data(),M,0,[](Vec){return Floor{};});
            assert(Cut==Fresh);
        }
        if (Clip && Frame>=-48 && Frame%3==0)
        {
            // Вдоль начального курса. Для зигзага сохраняем также смещение
            // поперёк курса, чтобы сравнить весь путь, включая повороты.
            if (std::string_view(Way.Name)=="weave")
            {
                const float CrossTrack=float(((R.Y+412334.)*std::cos(Start*Rad)-(R.X-378981.)*std::sin(Start*Rad))*.01);
                Clip->write(reinterpret_cast<const char*>(&CrossTrack),sizeof(CrossTrack));
            }
            const float Place=float(((R.X-378981.)*std::cos(Start*Rad)+(R.Y+412334.)*std::sin(Start*Rad))*.01);
            const float Yaw=float(std::remainder(R.Yaw-Start,360.));
            Clip->write(reinterpret_cast<const char*>(&Place),sizeof(Place));
            Clip->write(reinterpret_cast<const char*>(&Yaw),sizeof(Yaw));
            Clip->write(reinterpret_cast<const char*>(B.data()),B.size()*sizeof(float));
        }
        // Высота в метрах. Скорость в м/с и ускорение в м/с² по соседним позам.
        // Из разминки берём начальную скорость, но не пики. В плоскости
        // колени измеряем относительно корпуса, как в PivotPaths.
        if (Frame>=-1) for (int J:{0,1,2})
        {
            const int K=J ? 14+4*(J-1):0;
            const Vec Bind=J ? Vec{Ankle(J-1).X,.50f,0}:Vec{0,.94f,0};
            const Vec D=Get(B.data(),K).Point(Bind)+Get(Prev.data(),K).Point(Bind)*(-1);
            const double Speed=D.Y*double(Hz);
            const double Acc=(Speed-LastV[J])*Hz;
            LastV[J]=Speed;
            assert(D.Valid(1.f));
            if (Frame<0) continue;
            const int Group=J!=0;
            T.PeakY[Group]=std::max(T.PeakY[Group],std::abs(Speed));
            T.PeakAcc[Group]=std::max(T.PeakAcc[Group],std::abs(Acc));
            T.SumAcc2[Group]+=Acc*Acc;
            if (J) T.KneeSpeed=std::max(T.KneeSpeed,std::sqrt(double(D.Size2()))*Hz);
        }
        if (Frame<0) {Prev=B;continue;}
        const Vertex* Point[2]{};
        float H[2]{1,1};
        for (const auto& V:M.Parts[Body].Rest)
        {
            if (V.P.Y>.125f) continue;
            const int I=V.P.X<0;
            const float Y=Bone(B.data(),V).Point(V.P).Y;
            if (Y<H[I]) {H[I]=Y;Point[I]=&V;}
        }
        int Contact=0;
        for (int I:{0,1})
        {
            assert(Point[I]);
            // Контакт и длительность считаются даже при смене опорной вершины.
            if (H[I]>.008f) {Hold[I]=0;continue;}
            ++Contact;
            ++Touches[I];
            ++T.Foot[I];
            T.LongestHold=std::max(T.LongestHold,++Hold[I]);
            const auto& V=*Point[I];
            const Vec Before=Bone(Prev.data(),V).Point(V.P);
            if (Before.Y>.008f) continue;
            const Vec After=Bone(B.data(),V).Point(V.P);
            const Vec D=Rotate(After,float(R.Yaw*Rad))+Rotate(Before,float(OldYaw*Rad))*(-1);
            const float Slip=std::hypot(100*Hz*D.X-float(VY),100*Hz*D.Z+float(VX));
            T.Worst=std::max(T.Worst,Slip);
            T.Total+=Slip;
            ++T.Pairs;
        }
        const float Clearance=std::min(H[0],H[1]);
        T.Low=std::min(T.Low,Clearance);
        T.High=std::max(T.High,Clearance);
        Hover=Contact ? 0:Hover+1;
        T.LongestAir=std::max(T.LongestAir,Hover);
        T.Flights+=!Contact && !InFlight;
        InFlight=!Contact;
        T.Air+=Contact==0;
        T.Both+=Contact==2;
        ++T.Frames;
        Prev=B;
    }
    assert(Touches[0]>0 && Touches[1]>0);
}
}

int main(int argc,char** argv)
{
    const bool Before=argc>=5 && std::string_view(argv[argc-1])=="--baseline";
    const int Count=argc-int(Before);
    const bool Flight=Count==4 && std::string_view(argv[3])=="--air";
    const bool Weave=Count>=4 && std::string_view(argv[3])=="--weave";
    assert(Weave ? Count==5:Count==3 || Count==4);
    const bool Write=Count>=4 && !Flight;
    std::ofstream Clip;
    if (Write) {Clip.open(argv[Weave ? 4:3],std::ios::binary);assert(Clip.good());}
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    constexpr Path Cases[]={
        {"straight",550.,400,{0,0,0,0},24.,49.,150.,230.}, // Shift W
        {"reverse",550.,400,{180,180,180,180},33.,32.,160.,730.}, // Shift W → S
        {"square",550.,600,{90,180,-90,0},15.,69.,300.,235.},    // Shift W → D → S → A → W
        {"weave",550.,400,{90,0,-90,0},16.,66.,335.,290.},      // Shift W → D → W → A → W
        {"switch",200.,400,{180,0,180,0},40.,0.,0.,1450.}};      // W → S → W → S → W
    setvbuf(stdout,nullptr,_IONBF,0);
    if (Flight) std::puts("utug,hz,route,frames,flights,air_pct,mean_air_ms,peak_air_ms,gap_mm,hip_vy,hip_ay,hip_ay_rms,knee_vy,knee_ay,knee_ay_rms,knee_m_s");
    else std::puts("utug,hz,route,paths,frames,foot0_pct,foot1_pct,both_pct,air_pct,longest_air_ms,longest_hold_ms,low_mm,high_mm,pairs,sole_cm_s,peak_cm_s");
    for (int Hero:{0,1})
    {
        Model M;
        Load(M,std::filesystem::path(argv[1+Hero])/"runtime"/(Hero ? "utug.rig":"hero.rig"));
        for (int Hz:{30,60,120}) for (const auto& Way:Cases)
        {
            const bool Straight=std::string_view(Way.Name)=="straight";
            if (Straight && !Flight) continue;
            Stats T;
            const bool Switch=std::string_view(Way.Name)=="switch";
            const bool Zigzag=std::string_view(Way.Name)=="weave";
            for (float Offset:{.10f,.35f,.60f,.85f})
            {
                const bool Record=Write && Hero==0 && Hz==120 && (Weave ? Zigzag:Switch) && Offset==.35f;
                Play(M,G,Hz,Way,Offset,T,Record ? &Clip:nullptr);
            }
            assert(T.Pairs>0 && std::isfinite(T.Total));
            const double Pc=100./T.Frames,Ms=1000./Hz;
            if (Flight)
            {
                std::printf("%d,%d,%s,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                    Hero,Hz,Way.Name,T.Frames,T.Flights,T.Air*Pc,T.Air*Ms/std::max(1,T.Flights),
                    Ms*T.LongestAir,T.High*1000,T.PeakY[0],T.PeakAcc[0],std::sqrt(T.SumAcc2[0]/T.Frames),
                    T.PeakY[1],T.PeakAcc[1],std::sqrt(T.SumAcc2[1]/(2*T.Frames)),T.KneeSpeed);
                // Огибающие по 8ebfe2e плюс запас. На поворотах сравнивать
                // вторые разности при одном Hz. Это не силы в суставах.
                const bool Reverse=std::string_view(Way.Name)=="reverse";
                const int F=Hz==30 ? 0:Hz==60 ? 1:2;
                constexpr double PeakHip[2][3]={{42,82,152},{62,201,530}};
                constexpr double RmsHip[2][3]={{23,29,47},{22,33,66}};
                constexpr double PeakKnee[]={99,290,800},RmsKnee[]={42,74,124};
                assert(T.PeakY[0]<(Reverse ? 3.85:1.80) && T.PeakAcc[0]<PeakHip[Reverse][F]);
                assert(std::sqrt(T.SumAcc2[0]/T.Frames)<RmsHip[Reverse][F]);
                assert(T.PeakY[1]<(Reverse ? 5.10:3.90) && T.PeakAcc[1]<PeakKnee[F]);
                assert(std::sqrt(T.SumAcc2[1]/(2*T.Frames))<RmsKnee[F] && T.KneeSpeed<9.80);
                if (Straight) assert(T.Air*Pc>38. && T.LongestAir*Ms>=100.);
            }
            else std::printf("%d,%d,%s,4,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%d,%.3f,%.3f\n",
                Hero,Hz,Way.Name,T.Frames,T.Foot[0]*Pc,T.Foot[1]*Pc,T.Both*Pc,T.Air*Pc,
                Ms*T.LongestAir,Ms*T.LongestHold,T.Low*1000,T.High*1000,T.Pairs,T.Total/T.Pairs,T.Worst);
            assert(T.Foot[0]+T.Foot[1]==T.Frames+T.Both-T.Air);
            assert(std::min(T.Foot[0],T.Foot[1])*Pc>=Way.MinFootPct && T.Air*Pc<=Way.MaxAirPct);
            assert(T.LongestAir*Ms<=Way.MaxFlightMs && T.LongestHold*Ms<=Way.MaxHoldMs);
            assert(T.Low>-.0002f && T.High<(Way.Speed>200. ? .06f:.0002f));
            assert(T.Worst<950.f && T.Total/T.Pairs<180.);
            if (!Before && (Zigzag || std::string_view(Way.Name)=="square"))
            {
                // Сохранить полёт, ограничить зависание и не получить
                // вместо него скольжение или остановку одной ноги.
                assert(T.LongestAir*Ms<=240. && T.Air*Pc>40. && T.Air*Pc<60.);
                assert(T.Worst<270.f && T.Total/T.Pairs<95.);
            }
            if (!Before && Switch)
            {
                assert(T.LongestHold*Ms<=950. && T.Total/T.Pairs<155.);
                assert(T.Worst<570.f);
            }
        }
    }
    if (Write) assert(Clip.flush() && Clip.tellp()==80*(Weave ? 327:326)*4);
}
