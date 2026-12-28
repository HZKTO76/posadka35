#include "PosadkaNorthRoad.h"

// Coordinates are UE X,Y in metres, the actor is in cm. Station grows
// from node 205 to 206. The steering target is independent of mesh heights.
namespace
{
using PosadkaNorthRoad::Road;
using PosadkaNorthRoad::Sample;
constexpr double Deg=180./std::numbers::pi;
double Station(double X,double Y,double S)
{
    for (int K=0;K<8;++K)
    {
        const Sample P=Road.At(S);
        S+=(X-P.X)*P.DX+(Y-P.Y)*P.DY;
    }
    return S;
}

double Across(double X,double Y,double S)
{
    const auto P=Road.At(Station(X,Y,S));
    return (Y-P.Y)*P.DX-(X-P.X)*P.DY;
}

struct Reading
{
    double Speed,Yaw,Steer,Span,X,Y,Z,Z0,Z1,Z2,Z3,Heading;
    int M0,M1,M2,M3,Support;
    bool operator==(const Reading&)const=default;
};

static std::vector<Reading> Run(int Stage,int Id,int Dir,int Wet,double Lane,int Hz,
                              std::ofstream& Results,std::ofstream& Trace)
{
    BeadTest::Rig Stock(Id,-1,Wet,BeadTest::Impact::Stock);
    APosadkaCar Car;
    Setup(Car,Id,0);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    Car.Map.Site=Stage;
    Car.Arches=Stock.Arch;
    auto& D=Car.Drive;
    D=Stock.D;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    D.Gear=1;
    constexpr double Target=4.5;
    double S=Dir==1 ? -7. : Road.Length+7.;
    const auto Start=Road.At(S);
    D.Yaw=std::atan2(Dir*Start.DY,Dir*Start.DX);
    D.Vx=Target*Dir*Start.DX;
    D.Vy=Target*Dir*Start.DY;
    FVector Pos{100.*(Start.X-Lane*Dir*Start.DY),100.*(Start.Y+Lane*Dir*Start.DX),120.};
    const FQuat Level(FVector::UpVector,D.Yaw);
    PosadkaDrive::Contact Mounts[4];
    for (int I=0;I<4;++I)
    {
        auto& P=Mounts[I];
        const auto Base=Car.WheelBase(I);
        P.X=Base.X*.01; P.Y=Base.Y*.01;
        P.Height=Car.Map.Probe(Pos+Level.RotateVector(Base)).ImpactPoint.Z*.01;
        P.Hit=true;
        Car.Arches.Wheel[I].WasDown=false;
        Car.Arches.RoadHit(D,I,P.Height,true,Car.Spin[I]);
    }
    const PosadkaDrive::Road Initial(Mounts,0.,0.);
    Pos.Z=100.*Initial.Height;
    D.Pitch=Initial.Pitch; D.Roll=Initial.Roll;
    D.Vz=Target*std::tan(D.Pitch);
    std::vector<Reading> Replay;
    double Fast=0.,Slow=100.,Error=0.,MaxSteer=0.,MaxAccel=0.,Reach=0.,Box=0.,Jump=0.;
    double Low=1.e9,High=-1.e9,Ground[4]{},Inside=10.,Gap=10.,GroundPath[4]{};
    int Lost[4]{},Off[4]{};
    const auto Bounds=PosadkaLineup::Layout(Id);
    while (Dir==1 ? S<Road.Length+7. : S>-7.)
    {
        const int Tick=int(Replay.size())+1;
        if (Tick>3600) throw std::runtime_error("stalled");
        const double C=std::cos(D.Yaw),T=std::sin(D.Yaw);
        const double X=.01*Pos.X,Y=.01*Pos.Y;
        // Rear-axle pure pursuit. No snapping, position resets or scripted yaw.
        const double Tail=-.01*Car.WheelBase(2).X;
        const double A=X-C*Tail,B=Y-T*Tail;
        constexpr double Look=4.3;
        const auto Goal=Road.At(Station(A,B,S)+Dir*Look);
        const double U=Goal.X-Goal.DY*Lane*Dir-A,V=Goal.Y+Goal.DX*Lane*Dir-B;
        PosadkaDrive::Controls Input;
        Input.Steering=std::clamp(std::atan2(2.*D.Spec.Base*(C*V-T*U),U*U+V*V)/.62,-1.,1.);
        Input.Throttle=std::clamp(.06+.8*(Target-D.Forward()),0.,1.);
        const auto Q=Car.RoadRotation().Quaternion();
        const double E=Dir*Across(X,Y,S)-Lane;
        Error=std::max(Error,std::abs(E));
        for (double I:{-1.,1.}) for (double J:{-1.,1.})
        {
            const double L=.01*Bounds.Extent.X*I,R=.01*Bounds.Extent.Y*J;
            const double Side=Across(X+C*L-T*R,Y+T*L+C*R,S);
            Box=std::max(Box,std::abs(Side));
            Inside=std::min(Inside,Dir*Side);
        }
        World::Calls=0;
        Car.Step(Pos,Input);
        if (World::Calls<4) throw std::runtime_error("missing wheel ray");
        int Mask=0;
        const auto& MI=World::MI;
        for (int I=0;I<4;++I)
        {
            if (Car.ContactPatch[I]) Mask|=1<<I;
            else ++Lost[I];
            if (MI[I]!=63 && MI[I]!=78)
                throw std::runtime_error("wheel outside surveyed surface");
            if (MI[I]!=63)
            {
                ++Off[I];
                GroundPath[I]+=std::hypot(.01*Pos.X-X,.01*Pos.Y-Y);
            }
            const auto Base=Car.WheelBase(I);
            const auto R=Q.RotateVector({Base.X,Base.Y,0.});
            const double Lateral=Across(X+R.X*.01,Y+R.Y*.01,S);
            Reach=std::max(Reach,std::abs(Lateral));
            // Nominal allowance only. Use the narrowest assumed half-widths
            // throughout, less a 5 cm reserve and the tyre envelope at scale.
            // The actual supporting material and height come from the ray.
            Gap=std::min(Gap,(Lateral<0. ? 2.42 : 2.70)-std::abs(Lateral)
                         -.1023*PosadkaLineup::WheelWidthScale(Id));
            if (Tick>1) Jump=std::max(Jump,std::abs(Car.RoadZ[I]-Ground[I])*10.);
            Ground[I]=Car.RoadZ[I];
            Low=std::min(Low,Ground[I]); High=std::max(High,Ground[I]);
        }
        Fast=std::max(Fast,D.Forward());
        Slow=std::min(Slow,D.Forward());
        MaxSteer=std::max(MaxSteer,std::abs(D.Steer));
        MaxAccel=std::max(MaxAccel,std::abs(D.YawRate*D.Forward()));
        Replay.push_back({D.Forward(),D.Yaw,D.Steer,S,X,Y,Pos.Z,
            Ground[0],Ground[1],Ground[2],Ground[3],std::atan2(T,C),MI[0],MI[1],MI[2],MI[3],Mask});
        if (Hz==120 && (Tick-1)%12==0)
        {
            Trace<<Stage<<','<<Id<<','<<Dir<<','<<Wet<<','<<Lane<<','<<Tick<<','<<S<<','<<X<<','<<Y<<','
                 <<E<<','<<std::atan2(T,C)*Deg<<','<<D.Forward()*3.6<<','<<D.Steer*Deg<<','<<D.YawRate*Deg<<','<<Mask;
            for(int I=0;I<4;++I) Trace<<','<<MI[I]<<','<<Ground[I];
            Trace<<'\n';
        }
        if (Tick%(120/Hz)==0)
        {
            Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
            Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
            Car.Present(Pos);
        }
        const double Next=Station(.01*Pos.X,.01*Pos.Y,S);
        if (!(Dir*(Next-S)>0. && Dir*(Next-S)<.10)) throw std::runtime_error("bad route progression");
        S=Next;
    }
    Results<<Stage<<','<<Id<<','<<Dir<<','<<Wet<<','<<Lane<<','<<Hz<<','<<Replay.size()<<','
           <<Slow*3.6<<','<<Fast*3.6<<','<<Error<<','<<Reach<<','<<Box<<','<<MaxSteer*Deg<<','
           <<MaxAccel<<','<<Jump<<','<<Low<<','<<High<<','<<int(D.Tyres.Mask)<<','<<Inside<<','<<Gap;
    for(int I=0;I<4;++I) Results<<','<<Off[I]<<','<<Lost[I]<<','<<GroundPath[I];
    Results<<'\n'<<std::flush;
    if (D.Tyres.Mask || Slow<3.8 || Fast>5.1 || MaxAccel>4. || Error>.35 ||
        Low<75. || High>155. || Box>2.75 || Gap<.01 || MaxSteer>.4)
        throw std::runtime_error("unexpected vehicle pose");
    if (Stage ? Jump>2. : Jump<40.) throw std::runtime_error("surface discontinuity mismatch");
    for(int I=0;I<4;++I)
        if (Lost[I] || (Stage ? Off[I]!=0 : GroundPath[I]<52.))
            throw std::runtime_error("support regression");
    return Replay;
}
// Lower bound on planar separation of the two UE layout rectangles.
// Consider all possible passing times, including mismatched start times.
static void Passing(int Stage,int Wet,int A,int B,const std::vector<Reading>& Fwd,
                    const std::vector<Reading>& Rev,std::ofstream& Summary)
{
    const auto SizeA=PosadkaLineup::Layout(A).Extent;
    const auto SizeB=PosadkaLineup::Layout(B).Extent;
    double Best=10.,SA=0.,SB=0.;
    for (const auto& P:Fwd) for (const auto& Q:Rev)
    {
        const double X=Q.X-P.X,Y=Q.Y-P.Y;
        if (std::abs(X)>6. || std::abs(Y)>6.) continue;
        const double C=std::abs(std::cos(Q.Heading-P.Heading)),T=std::abs(std::sin(Q.Heading-P.Heading));
        const auto Gap=[&](double H,auto Same,auto Other)
        {
            const double L=std::cos(H),R=std::sin(H);
            return std::max(std::abs(X*L+Y*R)-.01*(Same.X+C*Other.X+T*Other.Y),
                            std::abs(Y*L-X*R)-.01*(Same.Y+T*Other.X+C*Other.Y));
        };
        const double Separation=std::max(Gap(P.Heading,SizeA,SizeB),
                                         Gap(Q.Heading,SizeB,SizeA));
        if (Separation<Best) { Best=Separation; SA=P.Span; SB=Q.Span; }
    }
    Summary<<Stage<<','<<Wet<<','<<A<<','<<B<<','<<Fwd.size()*Rev.size()<<','<<Best<<','<<SA<<','<<SB<<'\n';
    if (!(Best>.30 && Best<1.)) throw std::runtime_error("oncoming overlap");
}

}

int main(int Argc,char** Argv)
{
    if (Argc!=3) return 1;
    World::Load(Argv[1]);
    std::ofstream Results(std::string(Argv[2])+"/Drive.csv"),Trace(std::string(Argv[2])+"/Trace.csv");
    Results<<std::setprecision(10)<<"after,id,direction,wet,lane_m,hz,ticks,min_kmh,max_kmh,error_m,"
        "max_wheel_m,max_box_m,steer_deg,yaw_v_ms2,max_step_mm,min_z_cm,max_z_cm,damage,inside_m,min_tyre_allowance_m";
    Trace<<std::setprecision(10)<<"after,id,direction,wet,lane_m,tick,s_m,x_m,y_m,error_m,heading_deg,kmh,"
        "steer_deg,yaw_deg_s,contact_mask";
    for (const auto Name:{"fl","fr","rl","rr"})
    {
        Results<<",off_"<<Name<<",lost_"<<Name<<",off_path_m_"<<Name;
        Trace<<",mi_"<<Name<<",cm_"<<Name;
    }
    Results<<'\n'; Trace<<'\n';
    std::ofstream Pairs(std::string(Argv[2])+"/Passing.csv");
    Pairs<<std::setprecision(10)<<"after,wet,car_205_to_206,car_206_to_205,pose_pairs,min_gap_m,s_a_m,s_b_m\n";
    for (int Stage:{0,1}) for (int Wet:{0,1})
    {
        std::vector<Reading> Routes[2][2];
        for (int Id:{3,17}) for(int Dir:{-1,1}) for(double Lane:{0.,1.375})
        {
            const auto Reference=Run(Stage,Id,Dir,Wet,Lane,120,Results,Trace);
            for (int Hz:{60,30})
                if (Run(Stage,Id,Dir,Wet,Lane,Hz,Results,Trace)!=Reference)
                    throw std::runtime_error("chassis changed at lower display rate");
            if (Lane>0.) Routes[Id==17][Dir>0]=Reference;
        }
        for (int A:{3,17}) for(int B:{3,17})
            Passing(Stage,Wet,A,B,Routes[A==17][1],Routes[B==17][0],Pairs);
    }
    return (!Results || !Trace || !Pairs) ? 1 : 0;
}
