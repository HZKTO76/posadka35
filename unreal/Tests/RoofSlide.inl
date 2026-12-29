// Переносимая подмена только запросов UE. Материал виден при запросе индекса грани.
struct FMaterial
{
    float Dirt=0.f;
    bool GetScalarParameterValue(const FMaterialParameterInfo& Parameter,float& Out) const
    {
        if (Parameter.Name!="DirtRoad") return false;
        Out=Dirt;
        return true;
    }
};
struct FPrimitive
{
    FMaterial Road;
    FMaterial* GetMaterialFromCollisionFaceIndex(int Face,int& Section)
    {
        Section=0;
        return Face==0 ? &Road : nullptr;
    }
};
struct FHitResult
{
    int FaceIndex=-1;
    FVector ImpactPoint{},ImpactNormal{};
    bool bStartPenetrating=false;
    FPrimitive* Component=nullptr;
    FPrimitive* GetComponent() const {return Component;}
};
struct World final: PosadkaPanels::Scene
{
    bool Missing=false;
    mutable FPrimitive Surface;
    mutable int Rays=0,Traces=0;
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        const FCollisionObjectQueryParams&,const FCollisionQueryParams& Params) const
    {
        ++Rays;
        if (Missing || A.Z<0. || B.Z>=0.) return false;
        Hit.ImpactPoint=A+(B-A)*(A.Z/(A.Z-B.Z));
        Hit.ImpactNormal=FVector::UpVector;
        Hit.FaceIndex=Params.bReturnFaceIndex ? 0 : -1;
        Hit.Component=&Surface;
        return true;
    }
    bool Trace(PosadkaSoft::Vec A,PosadkaSoft::Vec B,PosadkaPanels::Plane& Hit) const override
    {
        ++Traces;
        if (Missing || A.Y<0. || B.Y>=0.) return false;
        Hit={A+(B-A)*(A.Y/(A.Y-B.Y)),{0.,1.,0.}};
        return true;
    }
};

// REPLAY
#include "ImpactMesh.h"
#include <cstdlib>
#ifdef TRACK_MIRRORS
#include "MirrorRoll.h"
#endif
static std::ofstream Particles,WheelPoses;
static void Run(std::string_view Trial,int Side,int Hz,int Shot=0,const char* Input="",const char* Output="")
{
    constexpr int Id=PosadkaNiva::Model;
    constexpr int Base=PosadkaLineup::Cars[Id].Base;
    constexpr double Dt=PosadkaDrive::StepTime;
    auto Instance=std::make_unique<APosadkaCar>();
    auto& Car=*Instance;
    Setup(Car,Id,0);
    Car.VehicleIndex=Base;
    Car.bRackFitted=Trial=="rack";
    Car.Map.Surface.Road.Dirt=Trial=="dirt" ? 1.f : 0.f;
    const auto Damage=Trial=="normal" ? BeadTest::Impact::Stock : BeadTest::Impact::Spike;
    BeadTest::Rig Stock(Id,Side,Trial=="wet",Damage);
    auto& D=Car.Drive;
    D=Stock.D;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    Car.Arches=Stock.Arch;
    auto& Body=Car.Bodies;
    std::ifstream File(std::string("Content/PosadkaData/runtime/")+Body.File(Base)+".soft",std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    if (!Body.Load(Base,Bytes) || !Body.Select(Base,Id)) throw std::runtime_error("invalid Niva shell");
    auto& Shell=Body.Shell();
    auto& Parts=Body.Panels();
    FVector Pos{};
    const auto& T=D.Tyres;
    double Time=0.;
    int Tick=0,TipTick=0,SideTick=0,RoofTick=0,Stop=0;
    for (int FrameId=0;FrameId<540*Hz/120;++FrameId)
    {
        bool Redraw=false;
        Time+=float(1./Hz);
        while (Time>=Dt)
        {
            Time-=Dt;
            // Пол пропадает только после удара бортом при выходе на крышу.
            if (Trial=="void" && T.Overturned && std::abs(T.Angle)>=2.6) Car.Map.Missing=true;
            Car.Step(Pos,Stock.Input(Tick,-2*Side));
            ++Tick;
            if (T.Overturned && !TipTick) TipTick=Tick;
            if (T.Impact>0.) (std::abs(T.Angle)>2.6 ? RoofTick:SideTick)=Tick;
            const double Speed=std::hypot(D.Vx,D.Vy);
            if (RoofTick && !Stop && Speed<.01) Stop=Tick;
            const auto Before=Parts.Sparks;
            Car.Map.Rays=0;
            Car.ScrapeBody(Pos);
            int Born=0;
            for (size_t K=0;K<Before.size();++K)
            {
                const auto& A=Before[K];
                const auto& B=Parts.Sparks[K];
                Born+=B.Life>0. && (A.Life!=B.Life || A.X!=B.X || A.Y!=B.Y || A.Z!=B.Z);
            }
            const bool Changed=Shell.Active();
            if (Changed) {Shell.Step(Dt); Redraw=true;}
            FQuat Tip;
            FVector Pivot;
            const auto Mount=Car.ChassisMount(Tip,Pivot);
            const auto Road=Car.RoadRotation().Quaternion();
            const auto Bank=FQuat(FVector::UpVector,-D.Yaw)*Road;
            const auto PoseNow=Basis(Bank*Mount.GetRotation(),Bank.RotateVector(Mount.GetLocation()));
            if (Parts.Active() || Parts.HasDebris())
                Parts.Step(Dt,Shell,{Pos.X*.01,Pos.Y*.01,Pos.Z*.01,D.Yaw,D.Vx,D.Vy,
                    PoseNow,D.Vz,D.YawRate,T.Rate},&Car.Map);
            int Live=0;
#ifdef TRACK_MIRRORS
            const auto CarPose=Basis(Road*Mount.GetRotation(),Pos+Road.RotateVector(Mount.GetLocation()));
            Car.Map.Traces=0;
            Car.StepMirrors(Pos,Car.Map);
            TrackMirrors(Car.MirrorRig,CarPose,Parts,Body.Grid,Trial,Side,Hz,Tick,Car.Map.Traces);
#endif
            double Energy=0.;
            for (size_t K=0;K<Parts.Sparks.size();++K)
            {
                const auto& S=Parts.Sparks[K];
                if (S.Life<=0.) continue;
                if (!std::isfinite(S.X+S.Y+S.Z+S.Vx+S.Vy+S.Vz+S.Life+S.Heat))
                    throw std::runtime_error("invalid spark");
                if (Trial=="asphalt" && std::abs(T.Angle)>3.14)
                {
                    const auto InRoad=Road.UnrotateVector(FVector(S.X,S.Y,S.Z)*100.-Pos);
                    const auto P=Mount.GetRotation().UnrotateVector(InRoad-Mount.GetLocation());
                    if (P.X>-150. && P.X<21. && std::abs(P.Y)<63. && P.Z<160.)
                        throw std::runtime_error("spark entered cabin under roof");
                }
                ++Live;
                Energy+=S.Heat;
                if (Particles.is_open() && Hz==120 && (Trial=="asphalt" || Trial=="rack"))
                    Particles<<Trial<<','<<Side<<','<<Tick<<','<<K<<','<<S.X<<','<<S.Y<<','<<S.Z<<','
                             <<S.Vx<<','<<S.Vy<<','<<S.Vz<<','<<S.Life<<','<<S.Heat<<'\n';
            }
            const auto Origin=(Pos+Road.RotateVector(Mount.GetLocation()))*.01;
            const auto Q=Road*Mount.GetRotation();
            const char* Ground=Car.Map.Missing ? "void" : Trial=="dirt" ? "dirt" : "asphalt";
            if (!Shot) std::cout<<Trial<<','<<Side<<','<<Hz<<','<<Tick<<','<<Tick*Dt<<','<<Ground<<','
                     <<Pos.X*.01<<','<<Pos.Y*.01<<','<<Pos.Z*.01<<','<<D.Vx<<','<<D.Vy<<','<<D.Vz<<','
                     <<Speed<<','<<D.Yaw<<','<<D.YawRate<<','<<T.Angle<<','<<T.Rate<<','<<T.Overturned<<','
                     <<T.Impact<<','<<Car.ImpactAudio.Hits<<','<<Shell.BrokenBeams()<<','<<T.Mask<<','
                     <<T.Air[0]<<','<<T.Air[1]<<','<<Origin.X<<','<<Origin.Y<<','<<Origin.Z<<','
                     <<Q.X<<','<<Q.Y<<','<<Q.Z<<','<<Q.W<<','<<Car.Map.Rays<<','<<Born<<','<<Live<<','<<Energy<<'\n';
            if (Changed && Time>=Dt) Car.AlignMounts(true);
        }
        if (Redraw && !Body.Refresh()) throw std::runtime_error("invalid damage field");
        if (Body.Damaged()) Car.AlignMounts();
        if (Tick==Shot)
        {
            // Та же локальная поза, что в телеметрии корпуса и в рендере.
            FQuat Tip;
            FVector Pivot;
            const auto Mount=Car.ChassisMount(Tip,Pivot);
            const auto Bank=FQuat(FVector::UpVector,-D.Yaw)*Car.RoadRotation().Quaternion();
            const auto PoseNow=Basis(Bank*Mount.GetRotation(),Bank.RotateVector(Mount.GetLocation()));
            ImpactMesh::Export(Parts,Body.Grid,"klassik",Input,Output,
                {Pos.X*.01,Pos.Y*.01,Pos.Z*.01,D.Yaw,D.Vx,D.Vy,PoseNow,D.Vz,D.YawRate,T.Rate});
            return;
        }
        Car.Present(Pos);
        if (WheelPoses.is_open() && Hz==120 && (Trial=="asphalt" || Trial=="rack"))
        {
            const auto Road=Car.RoadRotation().Quaternion();
            for (int I=0;I<4;++I)
            {
                const auto& Wheel=Car.Wheels[I]->pose;
                const auto Centre=(Pos+Road.RotateVector(Wheel.GetLocation()))*.01;
                const auto Q=Road*Wheel.GetRotation();
                WheelPoses<<Trial<<','<<Side<<','<<Tick<<','<<I<<','<<T.Air[I]<<','<<T.Bare(I)<<','
                          <<Centre.X<<','<<Centre.Y<<','<<Centre.Z<<','<<Q.X<<','<<Q.Y<<','<<Q.Z<<','<<Q.W<<'\n';
            }
        }
    }
    const bool Expected=Trial!="wet" && Trial!="normal";
    if (Tick!=540 || (Expected ? !(TipTick>0 && TipTick<SideTick && SideTick<RoofTick &&
            Car.ImpactAudio.Hits==2) : TipTick!=0)) throw std::runtime_error("invalid rollover fixture");
    if (Trial=="asphalt") std::cerr<<Trial<<" side="<<Side<<" hz="<<Hz<<" tip="<<TipTick
        <<" side_hit="<<SideTick<<" roof="<<RoofTick<<" stop="<<Stop<<'\n';
}

int main(int Argc,char** Argv)
{
#ifdef TRACK_MIRRORS
    if (Argc!=5 || std::string_view(Argv[3])!="--mirrors") return 2;
    MirrorTrack.exceptions(std::ios::badbit|std::ios::failbit);
    MirrorTrack.open(Argv[4]);
    MirrorTrack<<std::setprecision(12)<<"trial,side,hz,tick,door,mode,angle,x,y,z,rx,ry,rz,ux,uy,uz,fx,fy,fz,pair_rays\n";
#endif
    if (Argc==4)
    {
        Run("asphalt",-1,120,std::atoi(Argv[3]),Argv[1],Argv[2]);
        return 0;
    }
    if (Argc>=2 && *Argv[1])
    {
        Particles.exceptions(std::ios::badbit|std::ios::failbit);
        Particles.open(Argv[1]);
        Particles<<std::setprecision(9)<<"trial,side,tick,slot,x,y,z,vx,vy,vz,life,heat\n";
    }
    if (Argc>=3 && *Argv[2])
    {
        WheelPoses.exceptions(std::ios::badbit|std::ios::failbit);
        WheelPoses.open(Argv[2]);
        WheelPoses<<std::setprecision(10)<<"trial,side,tick,wheel,air,bare,x,y,z,qx,qy,qz,qw\n";
    }
    std::cout<<std::setprecision(12)<<"trial,side,hz,tick,time,ground,x,y,z,vx,vy,vz,speed,yaw,yaw_rate,"
        "angle,roll_rate,overturned,impact,hits,broken,mask,air0,air1,body_x,body_y,body_z,qx,qy,qz,qw,rays,new,live,heat\n";
    for (int Side:{-1,1})
        for (int Hz:{120,60,30})
            for (auto Trial:{"asphalt","rack","wet","dirt","void","normal"}) Run(Trial,Side,Hz);
}
