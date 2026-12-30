// Из unreal/ — c++ -std=c++20 -O2 Tests/BoxDrive.cpp -o /tmp/box && /tmp/box
// Штатная кинематика ВАЗ-2114 на сухом основании. Вместо четырёх
// трассировок UE берём Patch или треугольники Fill в каждом пятне контакта.
// Аргумент box-height.csv добавляет уклон двора. Без стен и деформированных стоек.
#include "../Source/Posadka35/PosadkaBoxYard.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>

namespace
{
using PosadkaDrive::StepTime;
using PosadkaBox::Phase;
using PosadkaBox::Lane;
constexpr int Model=PosadkaLineup::Torp;
constexpr auto Hub(int I){return PosadkaLineup::Hub(I,Model);}

// Аналог RoadRotation().RotateVector(X,Y,0) до вращения по курсу.
struct Axes
{
    double CP,SP,CR,SR;
    explicit Axes(const PosadkaDrive::State& D):CP(std::cos(D.Pitch)),SP(std::sin(D.Pitch)),
        CR(std::cos(D.Roll)),SR(std::sin(D.Roll)){}
    double Up() const {return CP*CR;}
    double Mount(double X,double Y) const {return SP*X-CP*SR*Y;}
};

// Основание из BoxRoute.py. Мировые отметки P35M в метрах.
struct Yard
{
    double Z[65][17]{};
    PosadkaBox::Field Land;
    explicit Yard(const char* File)
    {
        if (!File) return;
        std::ifstream Input(File);
        std::string Line;
        assert(std::getline(Input,Line) && Line=="s_m,b_m,z_m");
        for (int J=0;J<65;++J) for (int K=0;K<17;++K)
        {
            double S,B;
            char A,C;
            assert((Input>>S>>A>>B>>C>>Z[J][K]) && A==',' && C==',' && S==.5*J-2. && B==.5*K-4.);
            assert(std::isfinite(Z[J][K]));
        }
        for (int I=0;I<2;++I) for (int J=0;J<9;++J) for (int K=0;K<13;++K)
            Land.Z[I][J][K]=100.*Z[int(2.*PosadkaBox::Crest(I))+J][K+2];
    }
    double Level(double S,double B) const
    {
        const double X=2.*S+4.,Y=2.*B+8.;
        assert(X>=0. && X<=64. && Y>=0. && Y<=16.);
        const int J=std::min(63,int(X)),K=std::min(15,int(Y));
        return std::lerp(std::lerp(Z[J][K],Z[J+1][K],X-J),
                         std::lerp(Z[J][K+1],Z[J+1][K+1],X-J),Y-K);
    }
};

// Вторая серия — отвесные лучи на сетке из Fill. В обеих сериях проверка днища остаётся игровой (Pose::Gap).
struct Surface
{
    Yard Base;
    PosadkaStory::Handset::Mesh M;
    double MinNZ=1.,Peak=0.;
    explicit Surface(const char* File):Base(File),M(PosadkaBox::Fill(Base.Land))
    {
        using namespace PosadkaStory::FirstDeck::Detail;
        assert(M.Indices.size()==2*66*114*6);
        const auto Vertex=[&](unsigned I)
        {
            const auto& P=M.Vertices[M.Indices[I]].Position;
            return PosadkaStory::Handset::Point{P[0],P[1],P[2]};
        };
        for (unsigned I=0;I<M.Indices.size();I+=3)
        {
            const auto P=Vertex(I),Q=Vertex(I+1),R=Vertex(I+2);
            const auto N=Unit(Cross(Minus(R,P),Minus(Q,P)));
            assert(N.Z>=.66);
            MinNZ=std::min(MinNZ,N.Z);
            Peak=std::max(Peak,P.Z-100.*Base.Level(.01*P.X,.01*P.Y));
        }
        assert(Peak>22. && Peak<=26.);
    }
    double Height(int I,double U,double V) const
    {
        const double Soil=Base.Level(U,V);
        const double X=33.+20.*(U-PosadkaBox::Crest(I)),Y=57.+20.*V;
        if (X<0. || Y<0. || X>=66. || Y>=114.) return Soil;
        const int A=int(X),B=int(Y),K=6*((I*114+B)*66+A);
        const double DX=X-A,DY=Y-B;
        const auto Z=[&](int J){return M.Vertices[M.Indices[K+J]].Position[2];};
        const double H=DY>=DX ? (1.-DY)*Z(0)+(DY-DX)*Z(1)+DX*Z(2)
                              : (1.-DX)*Z(3)+DY*Z(4)+(DX-DY)*Z(5);
        return std::max(Soil,.01*H);
    }
};

struct Trial
{
    PosadkaDrive::State D;
    double S,B,Z=0.;
    double Height=0.,Pitch=0.,Roll=0.,Speed=0.;
    double Min[2]{1000.,1000.};
    int Touch=4;
    const Surface& Floor;
    bool Mesh;
    Trial(double Start,double Side,double Drop,const Surface& SurfaceIn,bool UseMesh):S(Start),B(Side),Floor(SurfaceIn),Mesh(UseMesh)
    {
        Z=Floor.Base.Level(S,B);
        D.Pitch=std::atan(Floor.Base.Level(S+.5,B)-Floor.Base.Level(S-.5,B));
        D.Roll=-std::atan(Floor.Base.Level(S,B+.5)-Floor.Base.Level(S,B-.5));
        D.Spec=PosadkaLineup::Cars[Model].Spec;
        // Равное занижение обеих осей, дополнительный наклон Ride.Applied.Pitch() нулевой.
        D.Lowering=.001*Drop;
        D.HalfTrack=Hub(1).Y*.01;
        D.RearHalfTrack=Hub(3).Y*.01;
        D.SetRoadWetness(0.,true);
    }
    PosadkaBox::Pose Pose() const
    {
        const Axes A(D);
        return {S,B,std::cos(D.Yaw),std::sin(D.Yaw),3.6*std::hypot(D.Vx,D.Vy),
            170.+1000.*(Z-D.Lowering),1000.*A.SP,-1000.*A.CP*A.SR};
    }
    void Tick(bool Turn,double Goal)
    {
        const Axes A(D);
        const auto P=Pose();
        PosadkaDrive::Contact Wheels[4]{};
        for (int I=0;I<4;++I)
        {
            const auto H=Hub(I);
            const double X=H.X*.01,Y=H.Y*.01;
            auto& W=Wheels[I];
            W.Hit=true;
            W.X=A.CP*X+A.SP*A.SR*Y;
            W.Y=A.CR*Y;
            W.MountHeight=A.Mount(X,Y);
            const double U=S+W.X*P.Ahead-W.Y*P.Side,V=B+W.X*P.Side+W.Y*P.Ahead;
            W.Height=Mesh ? Floor.Height(U>12.5,U,V):Floor.Base.Level(U,V)+.001*PosadkaBox::Patch(U>12.5,U,V);
        }
        PosadkaDrive::Road Road(Wheels,D.Pitch,D.Roll);
        D.Support(Road,Wheels,A.Up(),Z);
        Touch=std::min(Touch,int(std::count(Road.Touch.begin(),Road.Touch.end(),true)));
        // Простой стендовый водитель. Управляет только педалями и рулём.
        const double Error=1.65-D.Forward();
        const bool Stop=S>23.72;
        const double Gas=Stop ? 0.:std::clamp(.036+.63*Error,-.25,.48);
        const double Aim=std::clamp(.53*(Goal-B),-.36,.36);
        const double Steer=Turn ? std::clamp(3.65*(Aim-D.Yaw),-1.,1.):0.;
        D.Advance({Gas,Steer,Stop},Road,Z);
        const Axes Tilt(D);
        double Travel[4]{};
        for (int I=0;I<4;++I)
        {
            const auto H=Hub(I);
            const double Offset=Tilt.Mount(H.X*.01,H.Y*.01);
            Travel[I]=D.RestStroke((Wheels[I].Height-Z-Offset)*100./Tilt.Up(),0.,true);
        }
        Z+=.01*D.ResolveStrokes(Travel)*Tilt.Up();
        S+=StepTime*D.Vx;
        B+=StepTime*D.Vy;
        const auto Q=Pose();
        assert(Q.Valid() && std::isfinite(Z) && !D.Tyres.Mask);
        Height=std::max(Height,1000.*(Z-Floor.Base.Level(S,B)));
        Pitch=std::max(Pitch,std::abs(D.Pitch));
        Roll=std::max(Roll,std::abs(D.Roll));
        Speed=std::max(Speed,Q.Kmh);
        // Проезд продолжается и после скрежета: измеряем также вторую
        // насыпь, но результат миссии после первого касания не меняем.
        for (double X:{1.86,1.24,.58,0.,-.68,-1.23,-1.82}) for (double Y:{-.69,0.,.69})
        {
            const int I=Q.S+Q.Ahead*X-Q.Side*Y>12.5;
            Min[I]=std::min(Min[I],Q.Gap(X,Y,Floor.Base.Land));
        }
    }
};

enum class Way {Straight,First,Second,Switch};
void Ride(int Hz,int Drop,Way Route,const Surface& Floor,bool Mesh)
{
    const bool Second=Route==Way::Second,First=Route==Way::First;
    Trial Vehicle(Second ? 12.:0.,First ? Lane(0):Second ? Lane(1):0.,Drop,Floor,Mesh);
    PosadkaBox::Run Course;
    Course.Land=Floor.Base.Land;
    Course.Here=Vehicle.Pose();
    Course.Start();
    if (Second) Course.Passed=1; // Частный замер только второй насыпи.
    double Scrape=-1.;
    int Frame=0;
    while (++Frame<=Hz*30)
    {
        const double Goal=Course.Target();
        for (int K=0;K<120/Hz;++K) Vehicle.Tick(Route==Way::Switch,Goal);
        if (Route==Way::Switch)
            for (int I=0;I<2;++I)
                if (Course.Here.S<PosadkaBox::Crest(I) && Vehicle.S>=PosadkaBox::Crest(I))
                    assert(std::abs(Vehicle.B-Lane(I))<.10);
        Course.Move(Vehicle.Pose(),1./Hz);
        if (Course.Now==Phase::Scrape && Scrape<0.) Scrape=Vehicle.S;
        if (First ? Vehicle.S>=12.:Vehicle.S>=23.72 && Vehicle.Pose().Kmh<.01) break;
    }
    assert(Frame<=Hz*30 && Vehicle.Speed>5.8 && Vehicle.Speed<6.5);
    assert(First || (Vehicle.S>=24. && Vehicle.Pose().Kmh<.01));
    if (Route==Way::Straight)
    {
        assert(Course.Now==Phase::Scrape && Course.Passed==0 && Scrape>4.4 && Scrape<7.);
        for (double Gap:Vehicle.Min) assert(Gap<0. && Gap+Drop>-15. && Gap+Drop<0.);
        assert(Vehicle.Height>50. && Vehicle.Pitch>.03 && Vehicle.Roll>.05);
    }
    else
    {
        assert(Scrape<0. && Course.Lowest>30. && Vehicle.Touch==4);
        assert(Vehicle.Min[0]>30. && Vehicle.Min[1]>30.);
        if (First) assert(Course.Now==Phase::Drive && Course.Passed==1 && Vehicle.S>=12.);
        else assert(Course.ParkedAtEnd() && Course.Passed==2);
        if (Route==Way::Switch) assert(std::abs(Vehicle.B)<.05);
    }
    const char* Which=First ? "left_only":Second ? "right_only":Route==Way::Switch ? "both":"straight";
    std::printf("%s,%.4f,%.4f,%s,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.2f,%.4f,%.4f,%.2f,",
        Mesh ? "triangles":"patch",Floor.MinNZ,Floor.Peak,Which,Hz,170-Drop,int(Course.Now),Vehicle.S,Vehicle.B,Frame/double(Hz),Vehicle.Speed,
        Vehicle.Height,Vehicle.Pitch,Vehicle.Roll,Course.Lowest);
    if (!Second) std::printf("%.2f",Vehicle.Min[0]);
    std::putchar(',');
    if (!First) std::printf("%.2f",Vehicle.Min[1]);
    std::putchar(',');
    if (Scrape>=0.) std::printf("%.3f",Scrape);
    std::printf(",%d,%d\n",Vehicle.Touch,Course.Passed);
}
}

int main(int Count,char** Paths)
{
    std::puts("support,mesh_min_normal_z,mesh_peak_cm,route,hz,clearance_mm,phase,s_m,b_m,seconds,"
              "top_kmh,z_mm,max_pitch_rad,max_roll_rad,checked_mm,left_mm,right_mm,first_touch_m,min_loaded,passed");
    const Surface Floor(Count>1 ? Paths[1]:nullptr);
    for (bool Mesh:{false,true}) for (int Drop:{0,60,120}) for (auto Route:{Way::Straight,Way::First,Way::Second,Way::Switch})
        for (int Hz:{30,60,120}) Ride(Hz,Drop,Route,Floor,Mesh);
}
