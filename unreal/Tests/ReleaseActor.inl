// Переносимая замена векторов и лучей UE. Положение колёс и расчёт подвески берём из PosadkaCar.cpp.
#include "BeadRig.h"
#include "PosadkaRide.h"
#include "PosadkaTyreSeat.h"
#include <iostream>
#include <iomanip>
#include <cassert>
#include <string_view>
#include <charconv>

using int32=int32_t;
using uint32=uint32_t;
#define SCENE_QUERY_STAT(NAME) 0
#define TEXT(x) x
constexpr int ECC_WorldStatic=0,INDEX_NONE=-1;
using FName=std::string;
struct FMaterialParameterInfo{FName Name;};
struct FMaterial {bool GetScalarParameterValue(const FMaterialParameterInfo&,float&)const{return false;}};
struct FPrimitive {FMaterial* GetMaterialFromCollisionFaceIndex(int,int&){return nullptr;}};
#include "PosadkaTyreSound.h"
constexpr double UE_DOUBLE_PI=std::numbers::pi;
struct FMath
{
    static double Max(double a,double b){return std::max(a,b);}
    static double Min(double a,double b){return std::min(a,b);}
    static double Abs(double a){return std::abs(a);}
    static double Sqrt(double a){return std::sqrt(a);}
    static double Sin(double a){return std::sin(a);}
    static double Cos(double a){return std::cos(a);}
    static double Square(double a){return a*a;}
    static double Lerp(double a,double b,double t){return std::lerp(a,b,t);}
    static double RadiansToDegrees(double a){return a*180./std::numbers::pi;}
};
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator-()const{return {-X,-Y,-Z};}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    static FVector CrossProduct(FVector a,FVector b){return {a.Y*b.Z-b.Y*a.Z,a.Z*b.X-b.Z*a.X,a.X*b.Y-b.X*a.Y};}
    FVector& operator+=(FVector v){return *this=*this+v;}
    bool IsNearlyZero()const{return SizeSquared()<1.e-12;}
    FVector GetSafeNormal2D()const
    {
        const double r=std::hypot(X,Y);
        return r>1.e-8 ? FVector{X/r,Y/r,0.}:FVector{};
    }
    static FVector VectorPlaneProject(FVector v,FVector n){return v-n*DotProduct(v,n);}
    double SizeSquared()const{return X*X+Y*Y+Z*Z;}
    static const FVector UpVector,RightVector,ForwardVector,ZeroVector;
};
const FVector FVector::UpVector{0.,0.,1.}, FVector::RightVector{0.,1.,0.}, FVector::ForwardVector{1.,0.,0.},FVector::ZeroVector{};
struct FQuat
{
    double X=0.,Y=0.,Z=0.,W=1.;
    FQuat()=default;
    FQuat(double x,double y,double z,double w):X(x),Y(y),Z(z),W(w){}
    FQuat(FVector axis,double angle)
    {
        assert(std::abs(axis.SizeSquared()-1.)<1.e-9);
        const FVector v=axis*std::sin(angle*.5);
        X=v.X;Y=v.Y;Z=v.Z;W=std::cos(angle*.5);
    }
    FQuat operator*(FQuat b)const
    {
        return {W*b.X+X*b.W+Y*b.Z-Z*b.Y,W*b.Y-X*b.Z+Y*b.W+Z*b.X,
                W*b.Z+X*b.Y-Y*b.X+Z*b.W,W*b.W-X*b.X-Y*b.Y-Z*b.Z};
    }
    FVector RotateVector(FVector v)const
    {
        const FVector q{X,Y,Z};
        const auto t=FVector::CrossProduct(q,v)*2.;
        return v+t*W+FVector::CrossProduct(q,t);
    }
    FQuat Inverse()const{return {-X,-Y,-Z,W};}
    FVector UnrotateVector(FVector v)const{return Inverse().RotateVector(v);}
    FVector GetUpVector()const{return RotateVector(FVector::UpVector);}
};
struct FRotator
{
    double P,A,R;
    FQuat Quaternion()const
    {
        constexpr double K=std::numbers::pi/180.;
        return FQuat(FVector::UpVector,K*A)*FQuat(FVector::RightVector,-K*P)*FQuat(FVector::ForwardVector,-K*R);
    }
};
struct FTransform
{
    FQuat rotation{};
    FVector position{};
    FVector TransformPosition(FVector p)const{return rotation.RotateVector(p)+position;}
    FVector InverseTransformPosition(FVector p)const{return rotation.UnrotateVector(p-position);}
    FVector InverseTransformVectorNoScale(FVector v)const{return rotation.UnrotateVector(v);}
    FQuat GetRotation()const{return rotation;}
    FVector GetLocation()const{return position;}
};
struct USceneComponent
{
    FTransform pose;
    std::array<USceneComponent*,2> Children{};
    std::array<float,2> Press{};
    const auto& GetAttachChildren()const{return Children;}
    void SetCustomPrimitiveDataFloat(int I,float Value){Press.at(I-30)=Value;}
    FTransform GetRelativeTransform()const{return pose;}
    void SetRelativeLocationAndRotation(FVector v,FQuat q){pose={q,v};}
};
using UPrimitiveComponent=USceneComponent;
template<class T> T* Cast(USceneComponent* Part){return static_cast<T*>(Part);}
struct FPlane : public FVector
{
    double W=0.;
    FPlane()=default;
    FPlane(FVector p,FVector n):FVector(n),W(DotProduct(p,n)){}
    double PlaneDot(const FVector& q)const{return DotProduct(*this,q)-W;}
};
struct FCollisionQueryParams{bool bReturnFaceIndex=false;FCollisionQueryParams(int,bool trace,const void*){assert(trace);}};
struct FCollisionObjectQueryParams{explicit FCollisionObjectQueryParams(int channel){assert(channel==ECC_WorldStatic);}};
struct FHitResult
{
    int FaceIndex=-1;
    FVector ImpactPoint{},ImpactNormal{};
    bool bStartPenetrating=false;
    FPrimitive* GetComponent(){return nullptr;}
};
struct World
{
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        const FCollisionObjectQueryParams&,const FCollisionQueryParams&) const
    {
        if(A.Z<0. || B.Z>=0.)return false;
        Hit.ImpactPoint=A+(B-A)*(A.Z/(A.Z-B.Z));
        Hit.ImpactNormal=FVector::UpVector;
        return true;
    }
};
struct APosadkaCar
{
    int32 Variant=PosadkaLineup::Torp,VehicleIndex=3;
    PosadkaDrive::State Drive;
    PosadkaStance::Motion Ride;
    PosadkaDamage::Wheelhouse Arches;
    World Map;
    USceneComponent root{},*Body=&root;
    const World* GetWorld() const{return &Map;}
    FVector Rest[4]{},Shift[4]{};
    double RoadZ[4]{},Travel[4]{},Spin[4]{};
    bool ContactPatch[4]{};
    FVector WheelBase(int32 I)const;
    FRotator RoadRotation()const;
    void Step(FVector&,const PosadkaDrive::Controls&);
    bool bRackFitted=false,bGrounded=false;
    double Toe[4]{};
    USceneComponent wheel[4]{},hub[4]{};
    USceneComponent* Wheels[4]{},*Hubs[4]{};
    struct Parts
    {
        Parts& Panels(){return *this;}
        void ScrapeRim(double,double,double,double,double,double){}
    } Bodies;
    struct Fragments{bool Moving()const{return false;}} Tread;
    void StepTread(FVector,uint32){}
    void Crash(FVector,FVector,double,double,double){throw std::runtime_error("rollover");}
    void FitTyre(int32,bool){}
    void MoveSwept(FVector& position,const FVector& delta){position=position+delta;}
    PosadkaSound::TyreNoise TyreAudio;
    FTransform ChassisMount(FQuat& Tip,FVector& ShiftOut)const;
    FQuat HubAngle(int32 I)const;
    void Present(const FVector&);
    // DECLARE
};
// STEP

// Подъём в сантиметрах от штатного профиля по Ride.Step для двух
// установок развала. При нулевом развале подъёма нет.
static void Setup(APosadkaCar& Car,int Id,int Camber)
{
    constexpr int Group[]={0,1,2,2,3,3,1,3,1,4,1,1,2,2,3,2,3,4,4,1,5,1,6,3};
    constexpr double Lift[][2]={
        {.4768857721196,.8266987146920},{.3995139507986,.6180963147667},
        {.3540233930224,.5076603014071},{.3877206667085,.5894653199698},
        {.3546299074323,.4312508918990},{.3309718743841,.4702406570331},
        {.2676054505434,.3242887176327}};
    Car.VehicleIndex=Car.Variant=Id;
    Car.Ride.Applied.Value[4]=Car.Ride.Applied.Value[5]=Camber;
    for(int I=0;I<4;++I)
    {
        Car.Hubs[I]=&Car.hub[I]; Car.Wheels[I]=&Car.wheel[I];
        const auto H=PosadkaDamage::StockHub(Id,I);
        Car.Rest[I]={H.X,H.Y,H.Z};
        Car.Ride.Lift[I]=Camber ? Lift[Group[Id]][Camber/10-1] : 0.;
    }
    Car.Ride.Pivot=Car.Rest[0].Z;
}

// Проверяем восстановление на копии. Независимая высота штатного
// колеса на асфальте Z=0, с текущим перекосом кузова и пределами хода.
template<class Actor>
double RepairError(const Actor& Car,int I,FVector Pos)
{
    const auto& D=Car.Drive;
    const auto Body=Car.RoadRotation().Quaternion();
    const auto Hub=Car.WheelBase(I);
    const double Up=Body.GetUpVector().Z;
    const double Base=(Pos+Body.RotateVector({Hub.X,Hub.Y,0.})).Z;
    const double Want=std::clamp(-Base/Up,-100.*D.Rebound(),100.*D.Compression());
    double Drop=-1.;
    if constexpr (requires {Car.SupportDrop[I];})
    {
        Drop=Car.SupportDrop[I];
        if(!(Drop>=0.)) throw std::runtime_error("missing contact");
    }
    else if(D.Tyres.Bare(I))
        Drop=Hub.Z-PosadkaTyres::MetalHeight(D.Tyres,Car.Variant,I,Car.Ride.Camber(I));
    const double Got=PosadkaTyres::RepairedTravel(D,D.Tyres,I,Car.Travel[I],false,true,Up,Drop);
    if(!std::isfinite(Got)) throw std::runtime_error("invalid repair");
    return 10.*std::abs(Got-Want);
}

// Удар 9 м/с в переднюю боковину, старт 65 км/ч. После манёвра держим
// скорость около 15 м/с до естественного отделения пояса.
static void Run(int Id,int Side,int Wet,int Camber,int Hz,int PoseStride=0)
{
    APosadkaCar Car;
    Setup(Car,Id,Camber);
    BeadTest::Rig Hit(Id,Side,Wet,BeadTest::Impact::Sidewall);
    const int I=Hit.I;
    auto& D=Car.Drive;
    D=Hit.D;
    D.Vx=65./3.6;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    Car.Arches=Hit.Arch;
    FVector Pos{};
    double Time=0.,Last=0.,Stroke=0.,Gap=0.,Draw=0.;
    double Start=0.,Share=0.,Jump=0.,Visible=0.,Travel=0.,Before=0.,After=0.;
    double Worst=0.,Peak=0.,MaxDraw=0.;
    int Tick=0,Wear=0,First=0,Lost=0;
    bool Supported=true;
    double Mid=0.,End=0.;
    int Samples=0;
    int PoseIndex=0;
    struct View { int Tick; double Wear,Height,Drop,Flange,Width,Scale; FVector Normal; };
    View Pending{};
    const auto Write=[&](const View& V)
    {
        std::cout<<Id<<','<<Side<<','<<Wet<<','<<Camber<<','<<V.Tick<<','<<V.Wear<<','<<V.Height
                 <<','<<V.Drop<<','<<V.Flange<<','<<V.Width<<','<<V.Scale<<','<<V.Normal.X
                 <<','<<V.Normal.Y<<','<<V.Normal.Z<<'\n';
    };
    for (int Frame=0;Frame<60*Hz && !Lost;++Frame)
    {
        Time+=float(1./Hz);
        while (Time>=PosadkaDrive::StepTime)
        {
            Time-=PosadkaDrive::StepTime;
            PosadkaDrive::Controls Input;
            if(Tick>=60 && Tick<270) Input.Steering=-Side;
            if(Tick>=72 && Tick<132) Input.Throttle=-1.;
            if(Tick>=270 && D.Forward()<15.) Input.Throttle=1.;
            Car.Step(Pos,Input);
            ++Tick;
            Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
            Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
            const auto Body=Car.RoadRotation().Quaternion();
            const auto Hub=Car.WheelBase(I)+Car.Shift[I]+FVector{0.,0.,Car.Travel[I]};
            const double H=10.*(Pos+Body.RotateVector(Hub)).Z;
            const double Axis=(Body*Car.HubAngle(I)).RotateVector(FVector::RightVector).Z;
            const double Edge=10.*PosadkaTyres::RimPlane::Reach(D.Tyres,Id,I,Axis);
            const double Rise=H-Last;
            if(!Wear && D.Tyres.Belt[I].Wear>0.) {Wear=Tick;Start=Rise;}
            if(!First && D.Tyres.RimShare(I)>0.) {First=Tick;Share=Rise;}
            if(Wear)
            {
                Worst=std::min(Worst,H-Edge);
                Supported=Supported && Car.ContactPatch[I];
            }
            if(First && !Lost)
            {
                const double Error=RepairError(Car,I,Pos);
                if(D.Tyres.Bare(I)) End=Error;
                else Mid=std::max(Mid,Error);
                ++Samples;
            }
            if(First && !Lost) Peak=std::max(Peak,std::abs(Rise));
            if(!Lost && D.Tyres.Bare(I))
            {
                Lost=Tick;Jump=Rise;Travel=10.*Car.Travel[I]-Stroke;
                Before=Gap;After=H-Edge;
            }
            if(Time<PosadkaDrive::StepTime)
            {
                Car.Present(Pos);
                const double Z=10.*(Pos+Body.RotateVector(Car.Wheels[I]->pose.position)).Z;
                if(PoseStride && !Lost && D.Tyres.Belt[I].Wear>=.82)
                {
                    // Сохраняем фазы с указанным интервалом и последний кадр перед отрывом.
                    const auto& T=D.Tyres;
                    assert(T.Air[I]==0. && T.Bead[I].Loss()>.999999 && T.Carcass[I].Tear==1.);
                    assert(T.Carcass[I].Angle==0. && T.DentCM(I)==0. && Car.ContactPatch[I]);
                    const auto Wheel=Body*Car.HubAngle(I)*FQuat(FVector::RightVector,Car.Spin[I]);
                    Pending={Tick,T.Belt[I].Wear,Z*.1,PosadkaTyres::MaterialDrop(T,I),T.Flange(I),
                        PosadkaLineup::WheelWidthScale(Id),T.RimScale,Wheel.UnrotateVector(FVector::UpVector)};
                    if(PoseIndex++%PoseStride==0) { Write(Pending); Pending.Tick=0; }
                }
                if(First) MaxDraw=std::max(MaxDraw,std::abs(Z-Draw));
                if(Lost) Visible=Z-Draw;
                Draw=Z;
            }
            Last=H;Gap=H-Edge;Stroke=10.*Car.Travel[I];
        }
    }
    if(PoseStride)
    {
        assert(Lost && PoseIndex>0);
        if(Pending.Tick) Write(Pending);
        return;
    }
    std::cout<<Id<<','<<Side<<','<<Wet<<','<<Camber<<','<<Hz<<','<<Wear<<','<<First<<','<<Lost<<','
             <<Supported<<','<<Start<<','<<Share<<','<<Jump<<','<<Travel<<','<<Visible<<','<<Before<<','
             <<After<<','<<Worst<<','<<Peak<<','<<MaxDraw<<','<<Mid<<','<<End<<','<<Samples<<'\n';
}

int main(int argc,char** argv)
{
    std::cout<<std::setprecision(13);
    if((argc==2 || argc==3) && std::string_view(argv[1])=="--poses")
    {
        int Dense=-1;
        if(argc==3)
        {
            const std::string_view Model=argv[2];
            const auto End=Model.data()+Model.size();
            const auto R=std::from_chars(Model.data(),End,Dense);
            if(R.ec!=std::errc{} || R.ptr!=End || Dense<0 || Dense>=24) return 2;
        }
        std::cout<<"id,side,wet,camber,tick,wear,height,drop,flange,width,scale,nx,axis,nz\n";
        const auto Capture=[](int Id,int Stride)
        {
            for(int Side:{-1,1})for(int Wet:{0,1})for(int Camber:{0,10,20})
                Run(Id,Side,Wet,Camber,120,Stride);
        };
        if(Dense>=0) Capture(Dense,1);
        else for(int Id:{0,1,3,5,9,16,17,20,22,23}) Capture(Id,17);
        return 0;
    }
    std::cout<<"id,side,wet,camber,hz,wear_tick,share_tick,release,supported,"
        "wear_step,share_step,hub_step,stroke_step,vis_step,gap_before,gap_after,worst_gap,peak,max_draw,mid_repair,end_repair,samples\n";
    for(int Id=0;Id<24;++Id)for(int Side:{1,-1})for(int Wet:{0,1})for(int Camber:{0,10,20})
        for(int Hz:{120,60,30})Run(Id,Side,Wet,Camber,Hz);
}
