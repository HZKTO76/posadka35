// Compiled after the PlaneProbe actor fixture, including its original SetTornContact.
int main()
{
    using namespace PosadkaTyres;
    const auto Check=[](bool Passed,const char* Name)
    {
        if (!Passed) throw std::runtime_error(Name);
    };
    std::cout<<"corner,case,rebound,rays\n";
    for (int I=0; I<4; ++I)
    {
        Trial T(I);
        auto& Car=T.Car;
        auto& Part=T.Surface;
        auto& Rubber=Car.Drive.Tyres;
        Car.TornState[I].bHeel=true;
        const auto Frame=[&](const char* Name,bool OnRoad,bool Free)
        {
            const int Writes=Part.ReboundWrites,Queries=Car.Map.Rays;
            Car.SetTornContact(I,OnRoad);
            Check(Part.ReboundWrites==Writes+1 && std::isfinite(Part.Rebound),Name);
            Check(Free ? (Part.Rebound>0.f && Part.Rebound<=1.f && Part.CPD[4]==0.f &&
                          Car.Map.Rays==Queries) : Part.Rebound==0.f,Name);
            std::cout<<I<<','<<Name<<','<<Part.Rebound<<','<<Car.Map.Rays-Queries<<'\n';
        };
        Frame("loaded",true,false);
        Car.ContactPatch[I]=false;
        Car.SupportDrop[I]=-1.;
        Part.Pose.Location.Z+=20.;
        Frame("start",true,false);
        Car.FreeTime[I]=.04;
        Frame("free",true,true);
        const float Early=Part.Rebound;
        Car.FreeTime[I]=.2;
        Frame("later",true,true);
        Check(Early<Part.Rebound && Part.Rebound>.99f,"spring did not return");
        Car.RimFloor[I].Z=0.;
        Frame("invalid_plane",true,false);
        Car.MissedFloor[I]=true;
        Frame("beyond_trace",true,true);
        Car.MissedFloor[I]=false;
        T.Confirm();
        Frame("refit",false,false);
        Frame("again",true,true);
        Car.bParked=true;
        Frame("garage",true,false);
        Car.bParked=false;
        Rubber.Angle=.2;
        Frame("rolling",true,false);
        Rubber.Angle=0.;
        Rubber.Overturned=true;
        Frame("overturned",true,false);
        Rubber.Overturned=false;
        Car.TornState[I].bHeel=false;
        Frame("legacy",true,false);
        Car.TornState[I].bHeel=true;
        Car.TornState[I].bStamped=false;
        Frame("modular",true,false);
        Car.TornState[I].bStamped=true;
        Rubber.Carcass[I].Tear=.6;
        Frame("partial",true,true);
        Rubber.Carcass[I].Tear=1.;
        Frame("reopened",true,true);
        Part.Pose.Location.Z-=20.;
        Frame("touchdown",true,false);
        Check(Part.CPD[4]>0.f,"missed touchdown");
        Part.Pose.Location.Z+=20.;
        Frame("second_flight",true,true);
        Rubber.Belt[I].Wear=1.;
        Frame("bare",true,false);
        Rubber.Restore();
        Frame("repair",true,false);
        Check(Rubber.Pierce(I),"pierce");
        Frame("spike_only",true,false);
    }

    // Independent trigonometric support of the relaxed chord including
    // longitudinal slope, camber and a non-uniform wheel scale.
    unsigned Cases=0;
    for (double Slope:{-.20,-.10,-.02,0.,.03,.10,.20})
    for (double Lateral:{-.14,0.,.11})
    for (double RadiusScale:{.85,1.,1.22})
    for (double Spin:{-UE_DOUBLE_PI,0.,.38,1.98,5.2})
    for (double Pressure:{0.,.3,.72,1.})
    for (float D:{.04f,1.8f,4.3f,8.63f})
    {
        const double Phi=std::atan(Slope),X=RadiusScale*std::sin(Spin+Phi),Z=RadiusScale*std::cos(Spin+Phi);
        const auto Limit=[&](double Drop)
        {
            const double Theta=std::acos(1.-Drop/28.48);
            return 10.23*std::abs(Lateral)+RadiusScale*28.48*std::cos(std::max(0.,Theta-std::abs(Phi)));
        };
        float Last=0.f;
        for (double Gap:{-.02,0.,.001,.1,.101,.5,2.,4.,8.,12.,25.})
        {
            const double Height=Limit(D)+Gap;
            const double Space=FreeClearance(D,X,Lateral,Z,std::sin(Spin),std::cos(Spin),Height);
            const float Alpha=ReboundFraction(D,.15,Pressure,Space);
            Check(Alpha>=Last && Alpha<=1.f,"nonmonotone recovery");
            if(Gap<=.1) Check(Alpha<1.e-6f,"rebound in contact band");
            if(Alpha>0.f) Check(Limit(D*(1.-Alpha))<=Height-.09999,"new penetration");
            Last=Alpha;
            ++Cases;
        }
    }
    std::cerr<<Cases<<" swept clearance samples OK\n";
}
