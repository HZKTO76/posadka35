namespace
{
using Hero=PosadkaStory::Hero;

struct Ride : APosadkaMode
{
    APosadkaCar First;
    explicit Ride(bool Utug)
    {
        PC.Pawn=Car=&First;
        Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        First.Lead.Utug=Utug;
    }
    void Show(bool Fresh=false) const
    {
        assert(IsValid(Passenger) && IsValid(HandsetMesh));
        assert(Passenger->IsVisible() && HandsetMesh->IsVisible());
        assert(Passenger->Parent==Car->Body && HandsetMesh->Parent==Car->Body);
        assert(Passenger->GetOwner()==Car && HandsetMesh->GetOwner()==Car);
        const bool Utug=Story.Partner()==Hero::Utyug;
        assert(Passenger->HasRole(Utug) && Car->Pilot->HasRole(!Utug));
        const auto& F=Passenger->Hands;
        const auto P=HandsetMesh->Pos;
        const auto R=HandsetMesh->Rot;
        assert(F.Utug==Utug && F.X==P.X && F.Y==P.Y && F.Z==P.Z);
        assert(F.Pitch==R.Pitch && F.Yaw==R.Yaw && F.Roll==R.Roll);
        if (Fresh)
        {
            assert(Passenger->Time==0.f);
            assert(F==PosadkaPassenger::At(Utug,0,0,0,0));
        }
    }
    void Hidden() const
    {
        assert(!IsValid(Passenger) || !Passenger->IsVisible());
        assert(!IsValid(HandsetMesh) || !HandsetMesh->IsVisible());
    }
};

void Trip(int Hz,bool Utug)
{
    const float Dt=1.f/Hz;
    Ride M(Utug);
    M.Tick(Dt);
    M.Show(true);
    for (int I=1;I<=8*Hz;++I)
    {
        M.Tick(Dt);
        M.Show();
        const auto& F=M.Passenger->Hands;
        if (I==5*Hz) assert(F.Glance==1.f && F.HeadYaw<-25.f);
        if (I==8*Hz) assert(F.Glance==0.f);
    }
    const int Updates=M.Passenger->Photos-1;
    assert(Updates>=191 && Updates<=192);
    const auto Time=M.FreeRiderSeconds;
    assert(std::abs(Time-8.)<.0001);
    M.bMap=true;
    for (int I=0;I<Hz;++I) M.Tick(Dt);
    assert(M.FreeRiderSeconds==Time && M.Passenger->Photos==Updates+1);
    M.bMap=false;
    for (const float Bad:{-1.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()})
    {
        M.Tick(Bad);
        assert(M.FreeRiderSeconds==Time);
    }
    M.Tick(10.f);
    assert(std::abs(M.FreeRiderSeconds-Time-.1)<1.e-7);
    // Use the actual fixed-step face response. Brake hard, then simulate
    // a loss of speed in one step and measure the passenger's delayed blink.
    PosadkaDrive::State State;
    State.Vx=20.;
    const auto Road=[&]()
    {
        for (int J=0;J<120/Hz;++J) M.Car->RoadFace.Step(State);
        M.Tick(Dt);
        M.Show();
    };
    Road();
    assert(!M.Passenger->Face.Tension);
    State.Braking=true;
    State.AxleAcceleration=-9.;
    for (int I=0;I<Hz/2;++I) Road();
    const float Brace=M.Passenger->Face.Tension;
    assert(Brace>.25f && Brace<.31f && M.Passenger->Face.Brow<0.f);
    State.Braking=false;
    State.AxleAcceleration=0.;
    State.Vx-=7.;
    const int Before=M.Passenger->Photos;
    float Blink=0.f;
    for (int I=0;I<Hz/4;++I)
    {
        Road();
        if (!I) assert(M.Passenger->Face.Squint<.1f);
        Blink=std::max(Blink,M.Passenger->Face.Squint);
    }
    assert(Blink>.94f && M.Passenger->Face.Tension>.8f);
    assert(M.Passenger->Photos==Before+Hz/4);
    // The brow rises after the blink, including the 55/72 ms passenger
    // delay. At 30 fps seven frames cover only 233 ms of this response.
    for (int I=Hz/4;I<2*Hz/5;++I) Road();
    assert(M.Passenger->Face.Brow>.55f);
    for (int I=0;I<2*Hz;++I) Road();
    assert(!M.Passenger->Face.Squint && !M.Passenger->Face.Tension && !M.Passenger->Face.Brow);
    std::printf("road,%d,%d,%.4f,%.4f\n",int(Utug),Hz,Brace,Blink);
    M.Next=M.Refuse;
    M.Tick(Dt);
    assert(M.Car->Pilot->HasRole(Utug));
    M.Show();
    M.Next=M.Swap;
    M.Tick(Dt);
    M.Show(true);
    assert(M.Car->Pilot->HasRole(!Utug));
    M.Next=M.Leave;
    M.Tick(Dt);
    M.Hidden();
    M.Next=M.Return;
    M.Tick(Dt);
    M.Show(true);
    M.bGarage=true;
    M.Tick(Dt);
    M.Hidden();
    M.bGarage=false;
    M.Tick(Dt);
    M.Show(true);
    assert(M.First.People==1 && M.First.Devices==1);
    std::printf("lead=%s hz=%d updates_in_8s=%d\n",Utug ? "utug":"tsarev",Hz,Updates);
}

void Failure(int Hz,bool Utug)
{
    const float Dt=1.f/Hz;
    Ride M(Utug);
    M.First.FailPhone=true;
    M.Tick(Dt);
    M.Hidden();
    M.First.FailPhone=false;
    for (int I=0;I<Hz/2;++I) M.Tick(Dt);
    M.Hidden();
    assert(M.First.Requests==1);
    for (int I=0;I<=Hz/2;++I) M.Tick(Dt);
    M.Show();
    assert(M.First.Requests==2);

    M.Passenger->Fail=true;
    M.Next=M.Swap;
    M.Tick(Dt);
    M.Hidden();
    M.Passenger->Fail=false;
    const int Attempts=M.Passenger->Photos;
    for (int I=0;I<Hz/2;++I) M.Tick(Dt);
    assert(M.Passenger->Photos==Attempts);
    M.Next=M.Swap;
    M.Tick(Dt);
    M.Show(true);
    M.HandsetMesh->DestroyComponent();
    M.Tick(Dt);
    M.Show();
    M.Passenger->DestroyComponent();
    M.Tick(Dt);
    M.Show();
    assert(M.First.People==2 && M.First.Devices==2);
    auto* Old=M.Passenger;
    auto* Phone=M.HandsetMesh;
    APosadkaCar New;
    New.Lead.Utug=Utug;
    M.PC.Pawn=M.Car=&New;
    M.Tick(Dt);
    M.Show(true);
    assert(!Old->IsVisible() && !Phone->IsVisible());
}

void Glances(int Hz,bool Utug)
{
    using namespace PosadkaPassenger;
    float Previous=0.f;
    int Starts=0;
    bool Leading=false,Returning=false;
    assert(Cruise(Utug,0)==At(Utug,0,0,0,0));
    for (int I=0;I<=Hz*48;++I)
    {
        const float T=float(I)/Hz;
        const auto F=Cruise(Utug,T);
        if (!Previous && F.Glance>0.f) ++Starts;
        if (F.EyeLead>0.f && F.Glance==0.f) Leading=true;
        if (F.EyeLead<0.f) Returning=true;
        assert(std::abs(F.Glance-Previous)*Hz<2.65f);
        assert(F.Glance>=0.f && F.Glance<=1.f && F.Utug==Utug);
        Previous=F.Glance;
    }
    assert(Starts==3 && Leading && Returning && !Previous);
}

void Modes()
{
    Ride M(false);
    M.Tick(0.f);
    M.Show(true);
    // An existing scripted passenger and phone must not be hidden, animated
    // or replaced by the free ride update, even if its normal guards fail.
    M.bGarage=true;
    for (int I=0;I<3;++I)
    {
        M.bStory=I==0;
        M.bChapters=I==1;
        M.bFreeDuo=I!=2;
        M.Tick(.1f);
        M.Show(true);
        assert(M.Passenger->Photos==1 && M.First.Requests==1);
    }
    M.bFreeDuo=true;
    M.bGarage=false;
    for (bool* Guard:{&M.bTakingShots,&M.bLeadPending,&M.Car->Parked,&M.Car->Pilot->Utug})
    {
        *Guard=true;
        M.Tick(.01f);
        M.Hidden();
        *Guard=false;
        M.Tick(.01f);
        M.Show(true);
    }
    for (bool* Ready:{&M.Error.Empty,&M.Car->Alive,&M.Car->Body->Alive,&M.Car->Pilot->Alive,&M.PC.Alive})
    {
        *Ready=false;
        M.Tick(.01f);
        M.Hidden();
        *Ready=true;
        M.Tick(.01f);
        M.Show(true);
    }
    M.PC.Pawn=nullptr;
    M.Tick(.01f);
    M.Hidden();
    M.PC.Pawn=M.Car;
    M.Tick(.01f);
    M.Show(true);
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        M.Variant=I;
        M.Tick(.01f);
        if (I==PosadkaLineup::Torp) M.Show(); else M.Hidden();
    }
}
}

int main()
{
    for (int Hz:{30,60,120}) for (bool Utug:{false,true})
    {
        Glances(Hz,Utug);
        Trip(Hz,Utug);
        Failure(Hz,Utug);
    }
    Modes();
    std::puts("FreeRider mock: pairs, swaps, F, map, garage, reactions, recovery and mode isolation OK");
}
