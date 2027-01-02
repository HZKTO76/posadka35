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
        float Original[27*12];
        std::memcpy(Original,Bones,sizeof(Bones));
        std::optional<PosadkaTransfer::Pose> Hold;
        if (Active) Hold.emplace(Bones,Utug,3.2f*.62f*Input,Car.Variant==Torp ? Cue.DriverBrake:0.f,S.LastLift,S.LastHands);
        // Compare with the same dressed pilot before the steering layer.
        // Bone() alone misses the seated hem and rigid buttons of the suit.
        std::vector<Vec> Before(Rest.size());
        Skin(Mesh,Original,0,[&](size_t I,Vec P,Vec,Vec){Before[I]=P;});
        int Changed[2]{};
        assert(Hull.P.size()==Rest.size());
        Skin(Mesh,Bones,0,[&](size_t I,Vec P,Vec N,Vec T)
        {
            const auto& V=Rest[I];
            const auto Raw=Before[I];
            if (Hold) Hold->Apply(V,P,&N,&T);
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
    // Шаг времени и руль неизменны. Меняется только вес переноса кисти.
    for (float Brake:{.15f,.33f,.59f,.78f,1.f,.53f,0.f})
    {
        Cue.DriverBrake=Brake;
        const int Count=Hull.Updates;
        Pilot.Drive(0,0,&Cue);
        Verify(true,0,Cue);
        assert(S.LastBrake==Brake && Hull.Updates==Count+1 && Sight.P==Look0);
        for (size_t I=0;I<Rest.size();++I)
            if (Rest[I].P.X>.09f) assert(Hull.P[I]==Neutral[I]);
        assert((Hull.P==Neutral)==(Brake==0.f));
        Pilot.Drive(0,0,&Cue);
        assert(Hull.Updates==Count+1);
        if (Brake==1.f)
        {
            const auto BrakeHull=Hull.P;
            for (float Tilt:{.04f,.12f,.165f,.14f})
            {
                Cue.DriverLift=Tilt;
                const auto Previous=Hull.P;
                Pilot.Drive(0,0,&Cue);
                Verify(true,0,Cue);
                assert(Previous!=Hull.P && Car.Lever==Tilt && S.LastLift==Tilt);
            }
            // Смена плана без тика машины.
            Pilot.Drive(0,0);
            assert(Hull.P==Neutral && Car.Lever==0.f);
            Cue.DriverLift=0;
            Pilot.Drive(0,0,&Cue);
            assert(Hull.P==BrakeHull);
            Car.Variant=Lanos;
            Pilot.Drive(0,0,&Cue);
            Verify(true,0,Cue);
            assert(S.LastBrake==0.f && Hull.P==Neutral);
            Car.Variant=Torp;
            Pilot.Drive(0,0,&Cue);
            assert(Hull.P==BrakeHull && S.LastBrake==Brake);
        }
    }
    // Участок шеи в Face привязан к плечу. При изменении только
    // взгляда он должен сохранить ту же позу с ручником и без него.
    for (float Brake:{0.f,.46f,1.f})
    {
        Cue.DriverBrake=Brake;
        Pilot.Drive(0,1.f,&Cue);
        const auto Neck=Pilot.Main.Parts[Face].P;
        const int Uploaded=Hull.Updates;
        Cue.Glance=.09f;
        Pilot.Drive(0,1.f,&Cue);
        assert(Hull.Updates==Uploaded && Pilot.Main.Parts[Face].P==Neck);
        Cue.Glance=0;
    }
    Cue={};
    Pilot.Drive(0,0,&Cue);
    assert(Hull.P==Neutral);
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
    // хват и поза рук. Направление взгляда остаётся прежним.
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
    PosadkaTransfer::Feed Sim[3];
    int Compared=0;
    for (int Tick=0;Tick<=48;++Tick)
    {
        const float Input=.74f/.62f*((Tick-24)/24.f);
        for (int J=0;J<3;++J)
        {
            const int Hz=30<<J;
            Sim[J].Step(3.2f*.62f*Input,Utug);
            if (Tick%(120/Hz)) continue;
            Runs[J].Drive(Tick ? 1.f/Hz:0.f,Input,&Cue,&Sim[J].Current);
            assert(Runs[J].Pose->LastHands==Sim[J].Current);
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
    // Рука уходит с обода при повороте вправо и возвращается при
    // контррулении. Общие моменты должны дать ту же сетку на всех частотах.
    Car.Variant=Torp;
    const double Out=Utug ? .43:.40,Back=Utug ? .59:.53;
    float Columns[4]{};
    int Braking=0;
    double EyeDelta2=0.;
    for (int Tick=0;Tick<=168;++Tick)
    {
        const double Seconds=Tick/120.;
        const PosadkaBrakePose::Movement Pull(float(std::clamp(std::min(Seconds/Out,1.-(Seconds-Out-.25)/Back),0.,1.)),true);
        Cue.DriverBrake=Pull.Hand;
        Cue.DriverLift=Pull.Angle;
        const float Input=.56f/.62f*std::sin(float(Seconds)*4.5f);
        if (Tick) Columns[(Tick-1)%4]=3.2f*.62f*Input;
        for (int J=0;J<3;++J)
        {
            const int Frames=4>>J;
            if (Tick%Frames) continue;
            if (Tick) Sim[J].Batch(Columns+(Tick-1)%4+1-Frames,Frames,Utug,Cue.DriverBrake);
            else Sim[J].Step(0,Utug,0);
            Runs[J].Drive(Tick ? 1.f/(30<<J):0.f,Input,&Cue,&Sim[J].Current);
            assert(Runs[J].Pose->LastHands==Sim[J].Current);
        }
        if (Tick%4) continue;
        for (int J:{1,2})
        {
            assert(Runs[J].Main.Parts[Body].P==Runs[0].Main.Parts[Body].P);
            // Часы взгляда накапливают DeltaSeconds в float. Измеряем
            // погрешность движения глаз отдельно от равенства сетки тела.
            const auto& Positions=Runs[0].Top.Parts[Eyes-Lashes].P;
            const auto& Current=Runs[J].Top.Parts[Eyes-Lashes].P;
            assert(Current.size()==Positions.size());
            for (size_t K=0;K<Positions.size();++K)
            {
                const auto D=Current[K]-Positions[K];
                EyeDelta2=std::max(EyeDelta2,double(D.X*D.X+D.Y*D.Y+D.Z*D.Z));
            }
            assert(Runs[J].Pose->LastBrake==Cue.DriverBrake && Runs[J].Pose->LastLift==Cue.DriverLift);
        }
        ++Braking;
    }
    std::fprintf(stderr,"brake_drive utug=%d common_30_60_120=%d eye_mm=%.8f\n",Utug,Braking,10.*std::sqrt(EyeDelta2));
    assert(EyeDelta2<1.e-6);
    // Tab между подшагами. Старая рука ещё у рычага, у нового водителя
    // уже на первом кадре свой хват. Следующий тик не должен дёрнуть кисти.
    for (int Variant:{Torp,Lanos}) for (float Input:{-.74f/.62f,-.47f,.47f,.74f/.62f})
    {
        Car.Variant=Variant;
        UPosadkaHero Next;
        Seat(Next);
        PosadkaTransfer::Feed Feed;
        const float Column=3.2f*.62f*Input;
        PosadkaFace::Cue Old;
        if (Variant==Torp) Old.DriverBrake=1.f;
        Feed.Step(Column,Utug,Old.DriverBrake);
        Next.Drive(0,Input,&Old,&Feed.Current);
        const auto Prior=Feed.Current;
        Feed.Batch(nullptr,0,Utug,0.f);
        assert(Feed.Current==Prior && Feed.LastBrake==Old.DriverBrake);
        assert(Next.RebuildAvatar(Utug));
        assert(Next.Pose->LastHands==Prior); // смена одежды не меняет хват

        PosadkaTransfer::Frame Expected(Column,!Utug);
        for (auto& Hand:Expected.Hands) Hand.Slide=0;
        assert(Expected!=Prior && Next.RebuildAvatar(!Utug));
        const auto& Pose=*Next.Pose;
        assert(Pose.LastHands==Expected && Pose.LastColumn==Column && Pose.LastBrake==0);
        const auto& BodyMesh=Next.Main.Parts[Body];
        const auto Initial=BodyMesh.P;
        const int Sent=BodyMesh.Updates;
        for (int N:{0,0,1,4})
        {
            const float Fixed[4]={Column,Column,Column,Column};
            Feed.Batch(N ? Fixed:nullptr,N,!Utug,0.f);
            assert(Feed.Partner==!Utug && !Feed.Single && !Feed.Returning && Feed.LastBrake==0);
            assert(Feed.Last==Column && Feed.Current==Expected);
            Next.Drive(N/120.f,Input,nullptr,&Feed.Current);
            assert(Pose.LastHands==Expected && BodyMesh.P==Initial && BodyMesh.Updates==Sent);
        }
    }
    Car.Variant=Torp;
    // Колонка уже замерла, рука ещё заканчивает замыкание пальцев.
    PosadkaTransfer::Feed Stop;
    constexpr float Park=.36f;
    int Updates=0;
    for (int I=0;I<60;++I)
    {
        Stop.Step(3.2f*.62f*Park,Utug);
        const auto Last=S.LastHands;
        const int Count=Hull.Updates;
        Pilot.Drive(0,Park,nullptr,&Stop.Current);
        assert(S.LastHands==Stop.Current);
        if (I)
        {
            assert(Hull.Updates-Count==int(Last!=Stop.Current));
            Updates+=Hull.Updates-Count;
        }
        if (I==3 || I==59) Verify(true,Park);
    }
    assert(Updates>4 && Updates<55);
    for (const auto& H:Stop.Current.Hands) assert(H.Slide==0);
    std::fprintf(stderr,"feed_hold utug=%d moving_steps=%d\n",Utug,Updates);
    std::fprintf(stderr,"rim_drive utug=%d variants=%d vertices=%zu end_left=%d end_right=%d common_30_60_120=%d\n",
        Utug,PosadkaLineup::Count,Rest.size(),Changed[0],Changed[1],Compared);
}
