static void Require(bool ok,const char* message)
{
    if(!ok) throw std::runtime_error(message);
}
static FVector Plane(double slope,double bank,double z=0.)
{
    const auto point=[&](double x,double y){return FVector{x,y,z+x*slope+y*bank};};
    const auto n=FVector{-slope,-bank,1.}*(1./std::sqrt(1.+slope*slope+bank*bank));
    const double r=1.e4;
    const auto a=point(-r,-r),b=point(r,-r),c=point(r,r),d=point(-r,r);
    World::All={{a,b,c,n,0,0,0,0},{a,c,d,n,0,0,0,1}};
    return n;
}

static void Geometry(int Id,int Side,int Wet)
{
    APosadkaCar Car;
    Setup(Car,Id,0);
    BeadTest::Rig Hit(Id,Side,Wet,BeadTest::Impact::Sidewall,9.);
    auto& D=Car.Drive;
    D=Hit.D; D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    D.Roll=D.Pitch=D.Yaw=D.BodyRoll=D.BodyPitch=0.;
    const int I=Hit.I;
    const auto M=Car.WheelBase(I);
    const auto Q=Car.HubAngle(I);
    const auto at=[&](double x,double y){return FVector{x-M.X,y-M.Y,0.};};
    const double held=-2.;
    const auto check=[&](double x,double y,double expected,int traces,const char* message){
        World::Calls=0;
        const double value=Car.DrawRimStroke(I,at(x,y),M,Q);
        Require(std::abs(value-expected)<1.e-8 && World::Calls==traces,message);
        Require(Car.Travel[I]==held,"visual stroke entered physics");
    };
    Car.ContactPatch[I]=true; Car.SupportDrop[I]=-held; Car.Travel[I]=held;
    const auto road=[&](double g,double b){Car.RimFloor[I]=FPlane({},Plane(g,b));};
    road(0.,0.);
    check(15.,12.,held,0,"level road");
    road(.03,-.02);
    check(15.,0.,held+.45,1,"uphill");
    check(15.,-6.,held+.57,1,"bank and slope");
    check(-15.,6.,held-.57,1,"downhill");
    check(10.,15.,held,1,"constant elevation");
    check(0.,0.,held,1,"static");
    check(500.,0.,held,1,"bump stop");
    check(-500.,0.,held,1,"droop stop");
    Car.ContactPatch[I]=false; check(15.,0.,held,0,"airborne"); Car.ContactPatch[I]=true;
    Car.SupportDrop[I]=-1.; check(15.,0.,held,0,"no load"); Car.SupportDrop[I]=-held;
    D.Tyres.Overturned=true; check(15.,0.,held,0,"overturned"); D.Tyres.Overturned=false;
    D.Tyres.Angle=.1; check(15.,0.,held,0,"rolling"); D.Tyres.Angle=0.;
    Car.RimFloor[I].Z=0.; check(15.,0.,held,0,"missing floor"); road(.03,-.02);
    World::All.clear(); check(15.,0.,held,1,"ray miss");
    World::Penetrating=true; Plane(.03,-.02); check(15.,0.,held,1,"start penetrating"); World::Penetrating=false;
    Plane(.03,-.02,1.); check(15.,0.,held,1,"step");
    Plane(.03,.2); check(15.,0.,held,1,"crossfall step");
    Plane(.03,-.02);
    World::Calls=0;
    Car.Present(at(15.,0.));
    const auto Hub=Car.hub[I].pose.position;
    Require(World::Calls==1 && (Car.wheel[I].pose.position-Hub).SizeSquared()<1.e-16 &&
            std::abs(Hub.Z-M.Z-held-.45)<1.e-8,"hub alignment");
    Require(Car.Travel[I]==held && Car.SupportDrop[I]==-held,"presentation changed support");
    D.Tyres.Restore();
    World::Calls=0;
    Car.Present(at(15.,0.));
    Require(World::Calls==0 && std::abs(Car.hub[I].pose.position.Z-M.Z-held)<1.e-8,"restored tyre corrected");
    Require(D.Tyres.Pierce(I),"puncture");
    Car.Present(at(15.,0.));
    Require(World::Calls==0 && std::abs(Car.hub[I].pose.position.Z-M.Z-held)<1.e-8,"pierced tyre corrected");
}

static void Air(int Id,int Side,int Wet,int Hz,double grade,double cross)
{
    APosadkaCar Car;
    Setup(Car,Id,0);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    Car.bRackFitted=Id==PosadkaNiva::Model;
    const auto n=Plane(grade,cross);
    BeadTest::Rig Hit(Id,Side,Wet,BeadTest::Impact::Sidewall,9.);
    auto& D=Car.Drive; const int I=Hit.I;
    D=Hit.D; D.Tyres.RimScale=PosadkaLineup::WheelScale(Id); D.Vx=10.;
    Car.Arches=Hit.Arch;
    UProceduralMeshComponent Surface;
    Car.TornWheel[I]=&Surface; Car.TornState[I].bStamped=true; Car.TornState[I].bHeel=true;
    const int Site=0;
    // GROUND
    bool Loaded=false,Lost=false,Regained=false;
    int N=0,Missing=0,Resume=0;
    for(int Step=1;Step<=56;++Step)
    {
        if(Step==9){Pos.Z+=26.; D.Vz=0.;}
        Car.Step(Pos,{});
        Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
        Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
        if(Step%(120/Hz)) continue;
        World::Calls=0;
        Car.Present(Pos);
        const int Rays=World::Calls;
        auto& P=Surface.Pose;
        const auto Body=Car.RoadRotation().Quaternion();
        const auto& Hub=Car.wheel[I].pose;
        P.Rotation=Body*Hub.GetRotation();
        P.Location=Pos+Body.RotateVector(Hub.GetLocation());
        P.Scale={D.Tyres.RimScale,PosadkaLineup::WheelWidthScale(Id),D.Tyres.RimScale};
        const int PreviousWrites=Surface.ReboundWrites;
        Car.SetTornContact(I,true);
        Require(Surface.ReboundWrites==PreviousWrites+1,"missing or duplicate CPD27");
        const int Probes=World::Calls-Rays;
        const float w=Surface.CPD[4];
        const auto& tyre=D.Tyres;
        const auto& bead=tyre.Bead[I];
        Require(tyre.Carcass[I].Tear==1. && tyre.Carcass[I].Angle==0. &&
                !tyre.Bare(I) && !tyre.DentCM(I),"different mesh required for landing");
        const auto Up=P.Rotation.UnrotateVector(FVector::UpVector);
        const auto Raw=P.Rotation.UnrotateVector(n)*P.Scale;
        const auto& v=Surface.CPD;
        if(w) Require(std::abs(Raw.X-v[0])+std::abs(Raw.Y-v[1])+std::abs(Raw.Z-v[2])<1.e-6,
            "wrong normal on landing");
        const bool Active=Car.ContactPatch[I] && Car.SupportDrop[I]>=0.;
        const double d=FVector::DotProduct(P.Location,n);
        const double rim=PosadkaTyres::RimPlane::AlongNormal(tyre,Id,I,
                           (Body*Car.HubAngle(I)).UnrotateVector(n),Car.Spin[I]);
        const double lift=Hub.GetLocation().Z-(Car.WheelBase(I)+Car.Shift[I]).Z-Car.Travel[I];
        const double depth=(28.48-PosadkaTyres::MaterialDrop(tyre,I))*std::hypot(Raw.X,Raw.Z)
                           +10.23*std::abs(Raw.Y)-d;
        Require(d>=rim-1.e-8,"flange below road");
        Require((Car.hub[I].pose.position-Hub.GetLocation()).SizeSquared()<1.e-16,"separated hub");
        if(!Active)
        {
            Require(!Car.ContactPatch[I] && Car.SupportDrop[I]<0.,"inconsistent suspension");
            Require(lift>=-1.e-8 && (lift<1.e-8 || (Rays==1 && std::abs(d-rim)<1.e-8)),
                    "unsupported pull or extra stroke");
            // Независимое построение угла к рабочей хорде через atan2/acos.
            // Опора есть, когда до плоскости уже достаёт хотя бы один конец.
            const double tilt=std::abs(std::atan2(Up.X*Raw.Z-Up.Z*Raw.X,Up.X*Raw.X+Up.Z*Raw.Z));
            const double arc=std::acos(1.-PosadkaTyres::MaterialDrop(tyre,I)/28.48);
            const double span=28.48*std::hypot(Raw.X,Raw.Z)*
                              (std::cos(std::max(0.,arc-tilt))-std::cos(arc));
            const bool Present=depth+span>0.;
            if (Present && depth<0.)
                Require(std::abs(.25*(1.+depth/span)-w)<1.e-6,"incorrect approach weight");
            Require(bool(w)==Present && Car.TornState[I].bProjected==Present && Probes==int(Present),
                    "unconfirmed footprint or missed touchdown");
            if(Present) Require(std::abs(d-v[3])<3.e-6,"stale plane at touchdown");
            else Require(Rays==0,"unneeded flight ray");
            Lost=true; ++Missing;
        }
        else
        {
            Require((grade||cross) ? Rays==1 : Rays==0,"ground ray budget");
            Require(w>0.f && std::abs(d-Surface.CPD[3])<3.e-6,"lost contact");
            if(Lost && !Regained){Regained=true; Resume=Step;}
            if(!Lost)Loaded=true;
            ++N;
        }
        std::cout<<Id<<','<<Side<<','<<Wet<<','<<Hz<<','<<grade<<','<<cross<<','<<Step<<','
                 <<d<<','<<w<<','<<Rays<<','<<Car.Travel[I]<<','<<Car.SupportDrop[I]<<','
                 <<P.Location.X<<','<<P.Location.Y<<','<<P.Location.Z<<','
                 <<Up.X<<','<<Up.Y<<','<<Up.Z<<','<<Raw.X<<','<<Raw.Y<<','<<Raw.Z<<','
                 <<P.Scale.X<<','<<P.Scale.Y<<','<<PosadkaTyres::MaterialDrop(tyre,I)<<','<<tyre.Flange(I)<<','
                 <<bead.Shift<<','<<bead.Angle<<','<<bead.Arc<<','
                 <<v[0]<<','<<v[1]<<','<<v[2]<<','<<v[3]<<','<<rim<<','<<lift<<','<<depth<<','<<Probes<<','
                 <<(1.f-Surface.Rebound)*PosadkaTyres::MaterialDrop(tyre,I)<<','<<Surface.Rebound<<'\n';
    }
    Require(N && Missing && Resume && Loaded && Lost && Regained,"incomplete launch");
    D.Tyres.Restore();
    Car.SetTornContact(I,true);
    Require(!Surface.CPD[4] && !Car.TornState[I].bProjected,"stale repair CPD");
}
int main()
{
    std::cout<<std::setprecision(17);
    std::cout<<"id,side,wet,hz,grade,cross,tick,height,weight,rays,travel,support,x,y,z,ux,uy,uz,nx,ny,nz,scale,width,drop,flange,shift,angle,arc,c20,c21,c22,c23,reach,lift,depth,probes,visual_drop,rebound\n";
    for(int id:{3,17})for(int side:{-1,1})for(int wet:{0,1})
    {
        Geometry(id,side,wet);
        for(int hz:{120,60,30})
        {
            Air(id,side,wet,hz,0.,0.);
            Air(id,side,wet,hz,.03,-.02);
            Air(id,side,wet,hz,-.027,.031);
        }
    }
}
