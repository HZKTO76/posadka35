// Через Drive и настоящий Streams проверяем загрузку тела, нормалей,
// касательных и глаз. Координаты в см до смещения на сиденье.
void RimDrive(const TSharedPtr<FHeroData>& Data,bool Utug)
{
    using namespace PosadkaRig;
    constexpr int Torp=PosadkaLineup::Torp,Lanos=PosadkaLineup::Lanos;
    APosadkaCar Car;
    const auto Seat=[&](UPosadkaHero& Actor)
    {
        Actor.Probe.Vehicle=&Car;
        Actor.Pose=MakeShared<FPosadkaHeroPose>();
        Actor.Pose->Data=Data;
        Actor.Pose->bSeated=true;
        Actor.Pose->LastSteer=0.f;
        assert(Actor.RebuildAvatar(Utug));
    };
    UPosadkaHero Pilot;
    Seat(Pilot);
    const auto& S=*Pilot.Pose;
    const auto& Mesh=S.Garment ? *S.Garment:S.Avatar->Parts[Body];
    const auto Rest=Mesh.Rest;
    const auto& Hull=Pilot.Main.Parts[Body];
    const auto& Sight=Pilot.Top.Parts[Eyes-Lashes];
    const auto Vector=[](Vec P){return FVector{P.X,P.Y,P.Z};};
    const auto Verify=[&](bool Active,float Input,PosadkaFace::Cue Cue={})
    {
        const float Steer=std::clamp(Input,-1.f,1.f);
        assert(S.Previous==Cue && S.LastSteer==Steer && S.bRim==Active);
        float Bones[27*12]{};
        auto Look=PosadkaDuoPose::State{}.Frame(S.Seconds,Utug,true);
        PosadkaFace::SeatEyes(Look,Cue,Utug,S.Seconds);
        Look.Gaze(*S.Avatar,Bones,Steer);
        Data->Clips.Sample(S.Seconds,0,0,0,0,0,Steer,Bones,&Look.Posture);
        PosadkaFace::DriverLook(Cue,Bones);
        const auto Head=PosadkaPassenger::Get(Bones,4);
        assert(Pilot.Top.Forward==Vector(Head.Rotate({0,0,1}).UE()));
        Skin(S.Avatar->Parts[Eyes],Bones,0,[&](size_t I,Vec P,Vec,Vec)
        {
            assert(Sight.P.at(I)==Vector(P));
        });
        const PosadkaSteeringGrip::Grip Rim(Bones,3.2f*.62f*Input);
        int Changed[2]{};
        assert(Hull.P.size()==Rest.size());
        Skin(Mesh,Bones,0,[&](size_t I,Vec P,Vec N,Vec T)
        {
            const auto& V=Rest[I];
            const auto Raw=P;
            if (Active) Rim.Apply(V,P,&N,&T);
            if ((P+Raw*(-1)).Size2()>1.e-6f) ++Changed[V.P.X<0];
            assert(Hull.P[I]==Vector(P) && S.Dynamic[0].N[I]==Vector(N));
            assert(S.Dynamic[0].Tangents[I].V==Vector(T));
            assert(S.Dynamic[0].Tangents[I].Sign==(V.Sign>0));
        });
        for (int Count:Changed) assert(Active ? Count>100:Count==0);
    };

    // Нулевой шаг исключает смену угла и часов как причину обновления.
    const auto Bare=Hull.P;
    const auto Look0=Sight.P;
    const auto Parked=[&](bool Active)
    {
        const bool Switched=Hull.P!=Bare;
        const int Uploads=Hull.Updates;
        Pilot.Drive(0,0);
        assert(Hull.Updates==Uploads+int(Active!=Switched));
        assert((Hull.P!=Bare)==Active && Sight.P==Look0);
        Verify(Active,0);
        const int Sent=Hull.Updates;
        Pilot.Drive(0,0);
        assert(Hull.Updates==Sent);
    };
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        Car.Variant=Id;
        Parked(Id==Torp || Id==Lanos);
    }
    Car.Variant=Torp;
    Parked(true);
    Pilot.bMedic=true;
    Parked(false);
    Pilot.bMedic=false;
    Parked(true);
    Pilot.Probe.Vehicle=nullptr;
    Parked(false);
    Pilot.Probe.Vehicle=&Car;
    Parked(true);

    // Глаза и поворот головы срабатывают независимо от коррекции кистей.
    const auto Neutral=Hull.P;
    PosadkaFace::Cue Cue;
    Cue.Glance=.14f;
    const int Before=Hull.Updates;
    Pilot.Drive(0,0,&Cue);
    Verify(true,0,Cue);
    assert(Hull.Updates==Before && Sight.P!=Look0);
    Cue.DriverYaw=8.f;
    Cue.DriverPitch=-2.f;
    Pilot.Drive(0,0,&Cue);
    Verify(true,0,Cue);
    assert(Hull.Updates==Before+1);
    Pilot.Drive(0,0);
    assert(Hull.P==Neutral && Sight.P==Look0);

    // После ±0,62 рад больше нет ключей P35G. До ±0,74 рад меняется
    // контакт со спицами, при неизменной позе рук и направлении взгляда.
    int Changed[2]{};
    for (int Side:{0,1})
    {
        const float Limit=Side ? 1.f:-1.f;
        const float Full=Limit*.74f/.62f;
        Pilot.Drive(0,Limit);
        Verify(true,Limit);
        const auto Start=Hull.P;
        const auto EyesAtLimit=Sight.P;
        const int Uploaded=Hull.Updates,EyeUpdates=Sight.Updates;
        Pilot.Drive(0,Full);
        Verify(true,Full);
        assert(Hull.Updates==Uploaded+1 && Sight.P==EyesAtLimit && Sight.Updates==EyeUpdates);
        for (size_t I=0;I<Rest.size();++I)
        {
            const auto D=Hull.P[I]-Start[I];
            if (D.X*D.X+D.Y*D.Y+D.Z*D.Z>1.e-6) ++Changed[Side];
        }
        assert(Changed[Side]>0);
        Pilot.Drive(0,Full);
        assert(Hull.Updates==Uploaded+1 && Sight.Updates==EyeUpdates);
        Pilot.Drive(0,Limit);
        assert(Hull.P==Start && Hull.Updates==Uploaded+2);
    }
    assert(!Pilot.Probe.Calls && !std::memcmp(Rest.data(),Mesh.Rest.data(),Rest.size()*sizeof(Vertex)));

    // Одна и та же траектория на трёх независимых компонентах. Каждую
    // общую отметку сверяем по всем вершинам секций, включая обе кисти.
    Car.Variant=Lanos;
    UPosadkaHero Runs[3];
    for (auto& Actor:Runs)
    {
        Seat(Actor);
        assert(Actor.Main.Parts[Body].P==Neutral);
    }
    int Compared=0;
    for (int Tick=0;Tick<=48;++Tick)
    {
        const float Input=.74f/.62f*((Tick-24)/24.f);
        for (int J=0;J<3;++J)
        {
            const int Hz=30<<J;
            if (Tick%(120/Hz)) continue;
            Runs[J].Drive(Tick ? 1.f/Hz:0.f,Input,&Cue);
        }
        if (Tick%4) continue;
        for (int J:{1,2})
        {
            assert(Runs[J].Main.Parts[Body].P==Runs[0].Main.Parts[Body].P);
            assert(Runs[J].Top.Parts[Eyes-Lashes].P==Runs[0].Top.Parts[Eyes-Lashes].P);
            assert(Runs[J].Top.Forward==Runs[0].Top.Forward);
        }
        ++Compared;
    }
    std::fprintf(stderr,"rim_drive utug=%d variants=%d vertices=%zu end_left=%d end_right=%d common_30_60_120=%d\n",
        Utug,PosadkaLineup::Count,Rest.size(),Changed[0],Changed[1],Compared);
}
