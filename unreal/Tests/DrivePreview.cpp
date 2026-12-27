// WebAssembly-стенд. Ввод с клавиатуры меняет состояние тех же колёс,
// трансмиссии, машин потока и светофоров, что и в клиенте UE.
#include "../Source/Posadka35/PosadkaFleet.h"
#include "../Source/Posadka35/PosadkaCabin.h"
#include "../Source/Posadka35/PosadkaTraffic.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/Posadka35/PosadkaBench.h"
#include "../Source/Posadka35/PosadkaCrashSound.h"
#include "../Source/Posadka35/PosadkaPair.h"
#include "../Source/Posadka35/PosadkaInspection.h"

#ifdef __wasm__
// Граф и игрок при загрузке, девять дополнительных решёток при первых
// столкновениях в соответствующих слотах. Затем память используется повторно.
// До 11 полей по 512 КиБ на кузов (обе фары — жёсткие), 7 гаражных
// машин и 9 машин потока. Повторный ремонт сохраняет ёмкости полей.
alignas(16) static unsigned char Storage[144<<20];
static std::size_t Used=0;
void* operator new(std::size_t Size)
{
    if (Size>sizeof(Storage)-Used) __builtin_trap();
    const auto Result=Storage+Used;
    Used+=(Size+15)&~std::size_t(15);
    return Result;
}
void operator delete(void*) noexcept {}
void operator delete(void*,std::size_t) noexcept {}
#endif

namespace
{
using namespace PosadkaDrive;
using PosadkaTraffic::CrossingStart;
constexpr double East=66.9,North=-975.6;
constexpr int Width=1025;
std::int16_t Heights[Width*Width];
std::uint8_t Walls[Width*Width],Graph[512*1024];
double Hubs[7][8],Out[32+16*PosadkaTraffic::Flow::Capacity];
double Geometry[7][16],Posts[4][5];
State Drive;
PosadkaTraffic::Flow Traffic;
bool Loaded=false;
int Index=0;
double X,Y,Z,Spin[4],Travel[4];
PosadkaDamage::Bodies Bodies;
std::uint8_t GridData[PosadkaDamage::Bodies::Bytes];
double Effects[20],Cooldown;
std::int16_t CrashPcm[PosadkaSound::Impact::Rate];
struct Crumple
{
    PosadkaPanels::Rack Panels;
    PosadkaSoft::Body Shell;
    PosadkaDamage::Field Field;
    bool Loaded=false,Redraw=false;
    int Serial=0;
    double Wheels[12]{};
    void Strike(int Type,const PosadkaPair::Patch& B,double WidthM)
    {
        if (!Loaded)
        {
            if (B.Speed<1.5) return;
            Shell=Bodies.Source(Type);
            Shell.Reset();
            Panels.Reset();
            if (!Field.Init(Shell.Rest())) return;
            Loaded=true;
        }
        Shell.Hit(B.Point,B.Normal,B.Speed,WidthM);
        Panels.Hit(Type,B.Point,B.Normal,B.Speed,WidthM,B.Slip);
        Field.CopyScratches(Panels.Wear);
    }
    void Update(int Type)
    {
        if (!Redraw) return;
        Redraw=false;
        if (!Field.Update(Shell.Positions())) { Loaded=false; return; }
        ++Serial;
        for (int I=0;I<4;I++)
        {
            const auto D=PosadkaDamage::AtStrut(Field,I,{Hubs[Type][2*I]*100+(I<2 ? 12 : -12),
                Hubs[Type][2*I+1]*100,100*PosadkaDrive::Fleet[Type].WheelRadius+15.});
            Wheels[I*3]=D.Shift.X*.01;
            Wheels[I*3+1]=D.Shift.Y*.01;
            Wheels[I*3+2]=D.Toe;
        }
    }
};
Crumple Others[PosadkaTraffic::Flow::Capacity];
double Pieces[10][PosadkaPanels::Rack::Count][16]{},Trails[10][32][8]{};
PosadkaPanels::Frame PlayerFrame() {return {X,Y,Z,Drive.Yaw,Drive.Vx,Drive.Vy};}
void WritePanels(int Car,PosadkaPanels::Rack& Rack,PosadkaPanels::Frame F)
{
    for(int I=0;I<PosadkaPanels::Rack::Count;++I)
    {
        const auto P=Rack.Get(I,F);
        double* At=Pieces[Car][I];
        *At++=P.Mode;
        for(auto G:{P.Origin,P.Right,P.Up,P.Forward}) { *At++=G.X; *At++=G.Y; *At++=G.Z; }
        *At++=Rack.Broken(I);
        const auto* Frozen=Rack.Frozen(I);
        *At++=Frozen ? double(reinterpret_cast<std::uintptr_t>(Frozen->Texels.data())) : 0.;
        *At=Rack.SheetBreaks(I);
    }
    for(int I=0;I<32;++I)
    {
        const auto& S=Rack.Sparks[I];
        double* At=Trails[Car][I];
        for(double D:{S.X,S.Y,S.Z,S.Vx,S.Vy,S.Vz,S.Life,S.Heat}) *At++=D;
    }
}

void Hit(PosadkaSoft::Vec Point,PosadkaSoft::Vec Normal,double Speed,double Radius,double Slip=0.)
{
    if (Cooldown>0. || Speed<1.5) return;
    Bodies.Shell().Hit(Point,Normal,Speed,Radius);
    if (!Bodies.Shell().Active()) return;
    Bodies.Panels().Hit(Index,Point,Normal,Speed,Radius,Slip);
    Cooldown=.085;
    // Отдельный источник звука на каждый удар, в том числе при быстрой серии контактов.
    PosadkaSound::Impact Sound;
    Sound.Reset();
    Sound.Hit(Speed,Radius);
    std::fill_n(CrashPcm,PosadkaSound::Impact::Rate,std::int16_t(0));
    Sound.Mix(CrashPcm,PosadkaSound::Impact::Rate);
    Effects[2]+=1.;
}

void SyncDamage()
{
    Effects[0]+=1.;
    Effects[1]=Bodies.Damaged();
    Effects[3]=Bodies.Shell().Active();
    for (int I=0;I<4;++I)
    {
        const auto D=Bodies.AtStrut(I,{100*Hubs[Index][2*I]+(I<2 ? 12 : -12),
            100*Hubs[Index][2*I+1],100*Drive.Spec.WheelRadius+15.});
        auto* P=Effects+4+I*4;
        P[0]=D.Shift.X*.01; P[1]=D.Shift.Y*.01; P[2]=D.Shift.Z*.01; P[3]=D.Toe;
    }
    Drive.FrontToe=.5*(Effects[7]+Effects[11]);
    Drive.RearToe=.5*(Effects[15]+Effects[19]);
}

double Height(double A,double B)
{
    const double U=std::clamp(512.+4*(A-East),0.,1023.9999);
    const double V=std::clamp(512.+4*(B-North),0.,1023.9999);
    const auto P=Heights+int(U)+int(V)*Width;
    const auto Sample=[&](int J){ return P[J]+(U-int(U))*(P[J+1]-P[J]); };
    return .001*(Sample(0)+(V-int(V))*(Sample(Width)-Sample(0)));
}

PosadkaDrive::Road Surface(int Type,double A,double B,double Heading,Contact (&Points)[4])
{
    const double C=std::cos(Heading),S=std::sin(Heading);
    for (int I=0; I<4; ++I)
    {
        auto& P=Points[I];
        P.X=Hubs[Type][I*2];
        P.Y=Hubs[Type][I*2+1];
        P.Height=Height(A+C*P.X-S*P.Y,B+S*P.X+C*P.Y);
        P.Hit=true;
    }
    return {Points,0.,0.};
}

PosadkaTraffic::Occupant Player()
{
    const auto& Layout=PosadkaFleet::Cabin(Index);
    return {X,Y,Drive.Yaw,Drive.Vx,Drive.Vy,false,Layout.TrafficLength,Layout.TrafficWidth};
}

bool Wall(double A,double B)
{
    const int I=int(512.5+4*(A-East)),J=int(512.5+4*(B-North));
    return I<0 || J<0 || I>=Width || J>=Width || Walls[I+Width*J];
}
bool Obstructed(void*,int,const PosadkaTraffic::Pose&,const PosadkaTraffic::Pose& To)
{
    const PosadkaPair::Box Shape(To.Type,{To.X,To.Y},To.Heading);
    for (int I=-10;I<=10;I++) for (int K=-4;K<=4;K++)
    {
        if (std::abs(I)!=10 && std::abs(K)!=4) continue;
        const auto P=Shape.Center+Shape.Forward*(.1*I*Shape.L)+Shape.Right*(.25*K*Shape.W);
        if (Wall(P.X,P.Y)) return true;
    }
    return false;
}

// Участок ограничен радиусом 105 м. Для препятствий проверяем весь контур,
// включая длинные стороны при заносе. В полном клиенте это зона Sweep UE.
int Move(double PrevYaw)
{
    const double Nx=X+StepTime*Drive.Vx,Ny=Y+StepTime*Drive.Vy;
    if (PosadkaTraffic::Sq(Nx-East,Ny-North)>105.*105.) return 2;
    const double C=std::cos(Drive.Yaw),S=std::sin(Drive.Yaw);
    const auto& Size=PosadkaFleet::Cabin(Index).Extent;
    const auto Bump=[&](double A,double B,double Vx=0.,double Vy=0.,double Radius=.24)
    {
        Drive.Yaw=PrevYaw;
        const double R=std::max(.001,std::sqrt(A*A+B*B));
        const double Forward=C*A+S*B,Right=C*B-S*A;
        const double Closing=((Drive.Vx-Vx)*A+(Drive.Vy-Vy)*B)/R;
        Hit({-std::clamp(Right,-.84,.84),.54,std::clamp(Forward,-2.15,2.15)},
            {Right/R,0.,-Forward/R},Closing,Radius,((Drive.Vx-Vx)*B-(Drive.Vy-Vy)*A)/R-Drive.YawRate*R);
        Drive.Impact(-A/R,-B/R,A,B,Vx,Vy);
        Drive.YawRate*=.35;
    };
    for (int I=0;I<Traffic.Capacity;++I)
    {
        auto& Slot=Traffic.Slots[I];
        PosadkaPair::Contact Pair;
        if (!Slot.Active() || !PosadkaPair::Resolve(Drive,Index,{Nx,Ny},Slot.Car,Pair)) continue;
        if (Pair.Width>0. && Cooldown<=0.)
        {
            Hit(Pair.Player.Point,Pair.Player.Normal,Pair.Player.Speed,Pair.Width,Pair.Player.Slip);
            Others[I].Strike(Slot.Car.Type,Pair.Other,Pair.Width);
        }
        const double Push=std::min(.45,Pair.Depth+.006);
        X=Nx-Pair.Axis.X*Push;
        Y=Ny-Pair.Axis.Y*Push;
        return 1;
    }
    for (int I=-10;I<=10;I++) for (int K=-4;K<=4;K++)
    {
        if (std::abs(I)!=10 && std::abs(K)!=4) continue;
        const double A=.001*I*Size.X,B=.0025*K*Size.Y;
        const double Dx=C*A-S*B,Dy=S*A+C*B;
        if (Wall(Nx+Dx,Ny+Dy))
        {
            Bump(Dx,Dy);
            return 1;
        }
    }
    X=Nx;Y=Ny;
    return 0;
}
void Sample(int Event)
{
    WritePanels(0,Bodies.Panels(),PlayerFrame());
    Out[0]=X;Out[1]=Y;Out[2]=Z;
    Out[3]=Drive.Yaw;Out[4]=Drive.Pitch;Out[5]=Drive.Roll;
    Out[6]=Drive.BodyPitch;Out[7]=Drive.BodyRoll;
    Out[8]=Drive.Forward();Out[9]=Drive.Rpm;Out[10]=Drive.Gear;
    Out[11]=Drive.Pedal;Out[12]=Drive.Slip;Out[13]=Drive.BrakingByPedal;
    for (int I=0;I<4;I++)
    {
        if (I<2) Out[14+I]=Drive.WheelAngle(Hubs[Index][2*I+1]);
        Out[16+I]=Spin[I];Out[20+I]=Travel[I]*.01;
    }
    Out[24]=Traffic.Seconds;
    for (int I=0;I<2;I++) Out[25+I]=PosadkaSignal::Lamps(PosadkaSignal::At(Traffic.Seconds,I+1));
    Out[27]=Event;Out[28]=Drive.Spec.MaxSpeed;Out[29]=Drive.Spec.Hp;
    Out[30]=Drive.Spec.Kg;Out[31]=Drive.Spec.FrontDrive;
    for (int I=0;I<Traffic.Capacity;I++)
    {
        auto* O=Out+32+I*16;
        const auto& A=Traffic.Slots[I];
        const auto& P=A.Car;
        auto& D=Others[I];
        if (!P.Wreck || !A.Active())
        {
            if(D.Loaded) { D.Panels.Reset(); WritePanels(I+1,D.Panels,{}); }
            D.Loaded=D.Redraw=false;
        }
        if (D.Loaded) D.Update(P.Type);
        O[10]=P.Wreck;O[11]=D.Loaded ? D.Serial : 0;O[12]=P.Spin;O[13]=P.Speed;
        O[0]=A.Active() && PosadkaTraffic::Sq(P.X-East,P.Y-North)<120.*120. ? P.Type : 0;
        if (!O[0]) continue;
        Contact Points[4]{};
        const auto Road=Surface(P.Type,P.X,P.Y,P.Heading,Points);
        if (D.Loaded) WritePanels(I+1,D.Panels,{P.X,P.Y,Road.Height,P.Heading,P.SlideX,P.SlideY});
        O[1]=P.X;O[2]=P.Y;O[3]=Road.Height;O[4]=P.Heading;
        O[5]=Road.Pitch;O[6]=Road.Roll;O[7]=P.Steer;O[8]=P.Distance;O[9]=P.Brake;
    }
}
}

namespace
{
PosadkaOrbit::Camera WheelRig;
double WheelShot[8];
}

extern "C" {
// Начало, перелёт, осмотр, возврат. Цель и расстояние задаются в метрах
// мастерской. Буфер на выходе в сантиметрах UE, угол поля горизонтальный.
void wheelPlan(int Action,double Yaw,double Pitch,double Distance,double X,double Y,double Z,double Duration)
{
    if (Action==4) { WheelRig.Orbit(Yaw,Pitch,Distance); return; }
    PosadkaOrbit::View Plan{Yaw,Pitch,Distance,{X,Y,Z},Duration};
    if (!Action) WheelRig.Reset();
    if (Action==2)
    {
        Plan=PosadkaInspection::Close("rims",Plan,true);
        if (Yaw>0.) Plan.Yaw=-Plan.Yaw;
    }
    WheelRig.ShowCard(Action==1 || Action==2);
    WheelRig.Look(Plan);
    if (!Action) WheelRig.Tick(2.);
}
double* wheelShot(double Dt,double Aspect)
{
    const auto F=WheelRig.Tick(Dt,Aspect,true);
    WheelShot[0]=F.Eye.X; WheelShot[1]=F.Eye.Y; WheelShot[2]=F.Eye.Z;
    WheelShot[3]=F.Target.X; WheelShot[4]=F.Target.Y; WheelShot[5]=F.Target.Z;
    WheelShot[6]=F.Fov; WheelShot[7]=WheelRig.Progress();
    return WheelShot;
}

void* buffer(int I)
{
    if (I>=11 && I<11+Traffic.Capacity) return Others[I-11].Field.Texels.data();
    if (I>=20 && I<20+Traffic.Capacity) return Others[I-20].Wheels;
    switch(I){
        case 0:return Heights;
        case 1:return Walls;
        case 2:return Graph;
        case 3:return Hubs;
        case 5:return Geometry;
        case 6:return Posts;
        case 7:return GridData;
        case 8:return Effects;
        case 9:return Bodies.Grid.Texels.data();
        case 10:return CrashPcm;
        case 29:return Pieces;
        case 30:return Trails;
        default:return Out;
    }
}
int loadCity(int Size)
{
    if (Loaded || Size<12 || Size>int(sizeof(Graph))) return 0;
    for (int I=0;I<7;I++)
    {
        const auto& C=PosadkaFleet::Cabin(I);
        auto* G=Geometry[I];
        for (auto P:{C.Driver,C.Pivot,C.Light,C.Tail}) { *G++=P.X; *G++=P.Y; *G++=P.Z; }
        *G++=C.SteeringFirst;*G++=C.CameraArm;*G++=C.CameraZ;
    }
    for (int I=0;I<4;I++)
    {
        const auto& P=PosadkaSignal::Posts[I];
        auto* G=Posts[I];
        *G++=P.X;*G++=P.Y;*G++=P.Z;*G++=P.Yaw;*G++=P.Axis;
    }
    Loaded=true;
    Traffic.Obstructed=Obstructed;
    return Traffic.Load(Graph,Size);
}
int loadBody(int I)
{
    return Bodies.Load(I,GridData);
}
int choose(int Model)
{
    if (!Loaded || Traffic.Roads.empty() || !Bodies.Select(Model)) return 0;
    Index=Model;
    Drive={};
    PosadkaDrive::ConfigureStock(Drive,Index);
    X=CrossingStart.X;Y=CrossingStart.Y;Drive.Yaw=CrossingStart.Heading;
    PosadkaDrive::Contact Points[4]{};
    const auto R=Surface(Index,X,Y,Drive.Yaw,Points);
    Z=R.Height;Drive.Pitch=R.Pitch;Drive.Roll=R.Roll;
    for (int I=0;I<4;I++) Spin[I]=Travel[I]=0.;
    Cooldown=0.;
    SyncDamage();
    Traffic.Reset(Player());Sample(0);
    return 1;
}
void repair()
{
    Bodies.Repair();
    WritePanels(0,Bodies.Panels(),PlayerFrame());
    Cooldown=0.;
    SyncDamage();
}
int impact(int Scenario)
{
    if (Scenario<0 || Scenario>=int(std::size(PosadkaDamage::Bench)) || std::abs(Drive.Forward())>.1) return 0;
    repair();
    const auto& B=PosadkaDamage::Bench[Scenario];
    const auto P=B.Centre,N=B.Normal;
    Hit({P.X,P.Y,P.Z},{N.X,N.Y,N.Z},B.Speed,B.Radius,B.Slip);
    Effects[3]=Bodies.Shell().Active();
    return int(Effects[3]);
}
void drive(int Ticks,double Throttle,double Steering,int Brake)
{
    int Event=0;
    bool Redraw=false;
    for (int K=0;K<std::clamp(Ticks,0,24);K++)
    {
        using namespace PosadkaDrive;
        Cooldown=std::max(0.,Cooldown-StepTime);
        const double PrevYaw=Drive.Yaw;
        Contact Points[4]{};
        auto R=Surface(Index,X,Y,Drive.Yaw,Points);
        for (auto& P:Points) P.MountHeight=P.X*std::sin(Drive.Pitch)-P.Y*std::sin(Drive.Roll);
        Drive.Support(R,Points,1.,Z);
        Drive.Advance({Throttle,Steering,Brake!=0,false},R,Z);
        for (int I=0;I<4;I++)
        {
            const auto& P=Points[I];
            Travel[I]=Drive.RestStroke((P.Height-Z-P.MountHeight)*100.,0.,true);
            if (!Brake || I<2) Spin[I]+=Drive.HubSpeed(P,P.Y,0.)*StepTime;
        }
        Z+=.01*Drive.ResolveStrokes(Travel);
        Event=std::max(Event,Move(PrevYaw));
        if (Bodies.Shell().Active())
        {
            Bodies.Shell().Step(StepTime);
            Redraw=true;
        }
        Bodies.Panels().Step(StepTime,Bodies.Shell(),PlayerFrame());
        for (int I=0;I<Traffic.Capacity;++I)
        {
            auto& D=Others[I];
            if (!D.Loaded) continue;
            if(D.Shell.Active()) { D.Shell.Step(StepTime); D.Redraw=true; }
            const auto& P=Traffic.Slots[I].Car;
            if(D.Panels.Active()) D.Panels.Step(StepTime,D.Shell,
                {P.X,P.Y,Height(P.X,P.Y),P.Heading,P.SlideX,P.SlideY});
        }
        if (Event==2) break;
        Traffic.Advance(StepTime,Player(),nullptr,0.);
    }
    if (Redraw)
    {
        if (!Bodies.Refresh()) Bodies.Repair();
        SyncDamage();
    }
    Sample(Event);
}
}
