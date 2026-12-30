// Сначала Tests/FreightRoute.py. Из unreal/:
// c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG Tests/FreightDrive.cpp -o /tmp/FreightDrive
// /tmp/FreightDrive Saved/Freight/trace.csv > Saved/Freight/drive.csv
// Кинематический стенд на траекториях карты. Не симуляция колёс или трафика UE.
// © Участники OpenStreetMap, ODbL 1.0.
#include "../Source/Posadka35/PosadkaFreight.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>

namespace
{
using PosadkaFreight::Trip;
using PosadkaFreight::Box;
using Leg=Trip::Leg;
using PosadkaChapters::Reading;
constexpr double Dt=1./120.;
enum class Style { Careful,Late,Corner };
struct Point
{
    double X,Y;
    double To(Point Q) const {return std::hypot(Q.X-X,Q.Y-Y);}
};
// Центры зон из runtime/world.json в метрах UE.
constexpr Point Club{51.56194,-644.75557},Stadium{-434.98030,-54.92659};
constexpr Point Fuel{-3.18972,-1301.11061},Square{400.19675,396.20748};

struct Mark
{
    Point P;
    double S,V=0.,T=0.;
};
struct Road
{
    std::vector<Mark> A;
    void Push(Point P)
    {
        if (A.empty()) { A.push_back({P,0.}); return; }
        const auto& Last=A.back();
        const double Step=Last.P.To(P);
        assert(Step<=.27);
        if (Step>.00001) A.push_back({P,Last.S+Step});
    }
    Point At(double S) const
    {
        if (S<=0.) return A.front().P;
        if (S>=A.back().S) return A.back().P;
        const auto It=std::lower_bound(A.begin(),A.end(),S,[](const Mark& M,double D){return M.S<D;});
        const auto& L=*(It-1);
        const double U=(S-L.S)/(It->S-L.S);
        return {std::lerp(L.P.X,It->P.X,U),std::lerp(L.P.Y,It->P.Y,U)};
    }
    double Yaw(double S) const
    {
        const auto L=At(S-1.75),R=At(S+1.75),U=At(S-1.),V=At(S+1.);
        return std::atan2(R.Y-L.Y+V.Y-U.Y,R.X-L.X+V.X-U.X);
    }
    // Ограничение по поперечному ускорению, торможение до входа в вираж,
    // затем паспорт стенда по прямой. Без скачков скорости на стыках.
    void Plan(Style Mode)
    {
        for (auto& M:A)
        {
            // Пик кривизны может находиться между двумя узлами выгрузки.
            double K=0.;
            double Angle=Yaw(M.S-.36);
            for (int J=1;J<=12;++J)
            {
                const double Next=Yaw(M.S-.36+.06*J);
                K=std::max(K,std::abs(std::remainder(Next-Angle,6.283185307179586))/.06);
                Angle=Next;
            }
            const double Limit=Mode==Style::Corner && M.S>327. && M.S<376. ? 7.1:3.65;
            M.V=std::min(15.,std::sqrt(Limit/std::max(K,.0001)));
        }
        A.front().V=A.back().V=0.;
        if (Mode!=Style::Careful)
        {
            // Остановка после торможения на прямой или сразу за первым крутым поворотом.
            const double Stop=Mode==Style::Late ? 221.:395.;
            auto It=std::lower_bound(A.begin(),A.end(),Stop,[](const Mark& M,double S){return M.S<S;});
            assert(It!=A.end());
            It->V=0.;
        }
        for (int I=int(A.size())-2;I>=0;--I)
        {
            auto& L=A[I];
            const auto& R=A[I+1];
            const double Brake=Mode==Style::Late && L.S>187. && L.S<=221. ? 7.2:2.25;
            L.V=std::min(L.V,std::sqrt(R.V*R.V+2.*Brake*(R.S-L.S)));
        }
        for (int I=1;I<int(A.size());++I)
        {
            const auto& L=A[I-1];
            auto& R=A[I];
            R.V=std::min(R.V,std::sqrt(L.V*L.V+2.*1.8*(R.S-L.S)));
            assert(L.V+R.V>0.);
            R.T=L.T+2.*(R.S-L.S)/(L.V+R.V);
            if (R.V==0. && I+1<int(A.size()))
            {
                const auto Hold=Mark{R.P,R.S,0.,R.T+1.};
                A.insert(A.begin()+I+1,Hold);
                ++I;
            }
        }
    }
    Mark Sample(double T) const
    {
        if (T>=A.back().T) return A.back();
        const auto It=std::upper_bound(A.begin(),A.end(),T,[](double Time,const Mark& M){return Time<M.T;});
        const auto& L=*(It-1);
        const double V=std::lerp(L.V,It->V,(T-L.T)/(It->T-L.T));
        const double S=L.S+.5*(L.V+V)*(T-L.T);
        return {At(S),S,V,T};
    }
};

void Restore(Trip& F,Reading& B)
{
    PosadkaCafe::Trip Other;
    const auto Save=F.Save(B,Other);
    Trip Fresh;
    Reading Copy;
    assert(Fresh.Load(Save,Copy,Other));
    assert(Fresh.Save(Copy,Other)==Save && Copy.Encode()==B.Encode());
    assert(Fresh.Next==F.Next && Fresh.Route==F.Route && Fresh.Bumped==F.Bumped);
    assert(Fresh.Crate.Loose==F.Crate.Loose && !Fresh.Crate.Sampling);
    F=Fresh;
    B=Copy;
}

struct Result
{
    int LooseTick=-1,Fixes=0;
    double Shift=0.,Cross=0.,Brake=0.;
    bool operator==(const Result&) const=default;
};
Result Drive(const Road& R,char Path,Style Mode,int Hz)
{
    const bool Back=Path=='R';
    const int Choice=Path=='B' ? 2:1;
    const Point Mid=Choice==1 ? Club:Stadium;
    Trip F;
    Reading B;
    for (int I:{3,1,3}) assert(B.Record(I,true));
    F.Begin(Choice);
    Restore(F,B);
    if (Back)
    {
        // Исходное состояние рейса R — после выдачи на АЗС. Груза в машине уже нет.
        assert(F.Update(B,0.,0.,false,false));
        assert(F.Update(B,0.,0.,true,true));
        Restore(F,B);
    }
    const int Batch=120/Hz;
    const int Ticks=int(std::ceil(R.A.back().T*120.));
    Result Out;
    double LastX=0.,LastY=0.,Half=-1.,Repair=-1.;
    bool MovingRefused=false;
    Mark M{};
    for (int Tick=1;Tick<=Ticks+Batch;++Tick)
    {
        M=R.Sample(Tick*Dt);
        const double Heading=R.Yaw(M.S);
        const double C=std::cos(Heading),S=std::sin(Heading);
        const double X=M.V*C,Y=M.V*S;
        const double AX=(X-LastX)/Dt,AY=(Y-LastY)/Dt;
        Out.Cross=std::max(Out.Cross,std::abs(AY*C-AX*S));
        Out.Brake=std::max(Out.Brake,-AX*C-AY*S);
        LastX=X;
        LastY=Y;
        if (F.Moving())
        {
            F.Crate.Step(X,Y,Heading,Dt);
            Out.Shift=std::max(Out.Shift,F.Crate.Shift());
            if (F.Crate.Loose && Out.LooseTick<0) Out.LooseTick=Tick;
        }
        if (Tick%Batch) continue;
        const bool Stopped=M.V==0.;
        const bool End=Tick>=Ticks;
        const double Distance=M.P.To(Back ? Square:F.Next==Leg::Half ? Mid:Fuel);
        const double Frame=Batch*Dt;
        if (Back)
        {
            assert(!F.Update(B,Frame,Distance,Stopped,End));
            assert(!F.Crate.Sampling && !F.Moving() && B.Page==4);
        }
        else if (F.Crate.Loose)
        {
            // E на ходу не исправляет ремень. На месте сперва стоим без E.
            if (!Stopped)
            {
                const bool First=!F.Bumped;
                assert(F.Update(B,Frame,Distance,false,true)==First);
                assert(F.Crate.Loose && F.Bumped && B.Page==3);
                if (First) Restore(F,B);
                MovingRefused=true;
            }
            else
            {
                assert(MovingRefused && !F.Update(B,Frame,Distance,true,false) && F.Crate.Loose);
                assert(F.Update(B,0.,Distance,true,true) && !F.Crate.Loose && !F.Crate.Shift());
                Restore(F,B);
                Repair=M.S;
                ++Out.Fixes;
            }
        }
        else if (End)
        {
            assert(F.Next==Leg::Pump && Stopped && Distance<.01);
            assert(!F.Update(B,Frame,Distance,true,false));
            assert(F.Update(B,0.,Distance,true,true));
            Restore(F,B);
        }
        else
        {
            // Мимо промежуточной зоны без ввода, у АЗС пробуем E на ходу.
            const bool Early=F.Next==Leg::Pump && Distance<=45. && !Stopped;
            const bool Passed=F.Update(B,Frame,Distance,Stopped,Early);
            if (Passed)
            {
                assert(Half<0. && F.Next==Leg::Pump && !Stopped && Distance<=45.);
                Half=M.S;
                Restore(F,B);
            }
            assert(B.Page==3);
        }
        if (End) break;
    }
    assert(Back ? M.P.To(Square)<.01:Half>0.);
    assert(F.Next==Leg::Done && B.Page==4 && B.Choice[3]==Choice);
    assert(Out.Fixes==(Mode!=Style::Careful ? 1:0) && F.Bumped==(Out.Fixes==1));
    assert(Out.Cross<(Mode==Style::Corner ? 7.3:3.85));
    assert(Out.Brake<(Mode==Style::Late ? 7.3:2.35));
    if (Out.Fixes)
    {
        assert(std::abs(Out.Shift-Box::Stop)<1.e-9);
        assert(Mode==Style::Corner ? Out.Cross>7.:Out.Brake>7.);
    }
    else assert(Out.LooseTick<0 && Out.Shift<.01);
    const char* StyleName=Mode==Style::Careful ? "steady":Mode==Style::Late ? "brake":"turn";
    std::printf("%c,%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d\n",
        Path,StyleName,Hz,M.S,R.A.back().T,Out.Brake,Out.Cross,Out.Shift*1000.,
        Out.LooseTick<0 ? -1.:Out.LooseTick*Dt,Repair,Half,Out.Fixes,B.Page);
    return Out;
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream In(argv[1]);
    std::string Line;
    if (!std::getline(In,Line) || Line!="route,x,y") return 1;
    Road Routes[3];
    while (std::getline(In,Line))
    {
        char Id;
        Point P;
        if (std::sscanf(Line.c_str(),"%c,%lf,%lf",&Id,&P.X,&P.Y)!=3) return 1;
        assert(Id=='A' || Id=='B' || Id=='R');
        Routes[Id=='A' ? 0:Id=='B' ? 1:2].Push(P);
    }
    std::puts("route,profile,hz,metres,seconds,max_brake_mss,max_lateral_mss,max_shift_mm,loose_s,secured_m,checkpoint_m,repairs,page");
    int Index=0;
    for (char Id:{'A','B','R'})
    {
        const auto& Base=Routes[Index++];
        assert(Base.A.size()>8000 && Base.A.front().P.To(Id=='R' ? Fuel:Square)<.01);
        for (Style Mode:{Style::Careful,Style::Late,Style::Corner})
        {
            if (Id=='R' && Mode!=Style::Careful) continue;
            Road R=Base;
            R.Plan(Mode);
            const auto Standard=Drive(R,Id,Mode,120);
            for (int Hz:{30,60}) assert(Drive(R,Id,Mode,Hz)==Standard);
        }
    }
}
