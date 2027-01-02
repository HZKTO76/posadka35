// The real DoorMotion, Advance, IK, foot placement and skin upload run
// together. Ground.inl puts the origin 2 cm above a level floor.
void AtDoor(const TSharedPtr<FHeroData>& Data,bool Partner,int Hz,double Steer=0.)
{
    float Worst=0.f;
    double Other=0.;
    for (int Side:{-1,1})
    {
        if (Side>0 && Steer!=0.) continue;
        UPosadkaHero Actor;
        Actor.Pose=MakeShared<FPosadkaHeroPose>();
        auto& S=*Actor.Pose;
        S.Data=Data;
        assert(Actor.RebuildAvatar(Partner));
        const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
        const auto& Points=Actor.Main.Parts[PosadkaRig::Body].P;
        const auto Mark=Actor.Transform.TransformPosition({-8.3,-Side*66.34,77.5});
        const float Dt=1.f/Hz;
        const auto Tick=[&](float T)
        {
            const auto Dip=Actor.DoorMotion(T,Mark,true,Dt,{double(Side),0.,0.},{});
            Actor.Advance(Dt,0.f,false,{},2.f,-1.f,false);
            return Dip;
        };
        for (int I=0;I<Hz/3;++I) assert(Tick(0.f)==0.f);
        const auto Reach=[&]()
        {
            double Far=0.;
            for (size_t I=0;I<Rest.size();++I)
            {
                const int J=Rest[I].Joint[0];
                if (J==(Side>0 ? 7:11) || J==(Side>0 ? 8:12) || J==(Side>0 ? 21:22))
                    Far=std::max(Far,-Side*Points[I].Y);
            }
            return Far;
        };
        const auto Start=Reach();
        for (int I=1;I<=3*Hz/5;++I) Tick(float(I)/(3*Hz/5));
        assert(S.AtDoor.Side==Side && S.AtDoor.Bend()>.999f && S.AtDoor.AtPanel);
        const auto End=Reach();
        assert(End-Start>24 && End>65 && End<66.35);
        if (Side<0) Other=End;
        else assert(std::abs(Other-End)<.01);
        Worst=std::max(Worst,float(End));
        // Live component with its own idle clock, footwear alignment and
        // floor queries. The driver and passenger enter from opposite sides.
        const auto Foot=[&](bool Outer)
        {
            const int Ankle=(Outer==(Side<0)) ? 15:19;
            double Sum=0.;
            int Count=0;
            for (size_t I=0;I<Rest.size();++I)
            {
                const int Joint=Rest[I].Joint[0];
                if (Joint==Ankle || Joint==Ankle+1)
                {
                    Sum+=-Side*Points[I].Y;
                    ++Count;
                }
            }
            assert(Count>0);
            return Sum/Count;
        };
        const int EndTick=int(std::lround(Hz*PosadkaDoorway::Action::Crossing));
        // Reference is a real seated component, including its normal and
        // tangent corrections. Compare *before* the final possession tick.
        APosadkaCar Car;
        Car.Variant=PosadkaLineup::Torp;
        UPosadkaHero Seated;
        Seated.Probe.Vehicle=&Car;
        Seated.Pose=MakeShared<FPosadkaHeroPose>();
        auto& Ref=*Seated.Pose;
        Ref.Data=Data;
        Ref.bSeated=true;
        Ref.LastSteer=0.f;
        Seated.bPassenger=Side>0;
        if (Seated.bPassenger) Ref.Grip=PosadkaPassenger::At(Partner,0,0,0,0);
        assert(Seated.RebuildAvatar(Partner));
        PosadkaTransfer::Feed Feed;
        Feed.TakeWheel(Steer,Partner);
        if (!Seated.bPassenger)
        {
            const auto Expected=PosadkaTransfer::Frame::AtRest(float(3.2*Steer),Partner);
            const float Fixed[4]={Feed.Last,Feed.Last,Feed.Last,Feed.Last};
            Feed.Batch(nullptr,0,Partner,0.f);
            assert(Feed.Current==Expected);
            Feed.Batch(Fixed,120/Hz,Partner,0.f);
            assert(Feed.Current==Expected);
            Seated.Drive(0,float(Steer/.62),nullptr,&Feed.Current);
        }
        const auto& Target=Seated.Main.Parts[PosadkaRig::Body].P;
        assert(Target.size()==Points.size());
        const auto Distance=[](FVector V){return std::sqrt(V.X*V.X+V.Y*V.Y+V.Z*V.Z);};
        const FVector Anchor{-38.,-Side*112.5,22.5};
        double Jump=0.,BasisGap=0.,Travel=0.,Peak=0.;
        auto Previous=Points;
        // The straight run already covers the full exterior. Additional
        // lock angles start at the cut and measure every interior frame.
        for (int I=Steer==0. ? 1:EndTick-Hz;I<=EndTick;++I)
        {
            const float Time=float(I)/Hz;
            PosadkaSill::Frame Path{Time,Side>0,{1.485f*Side,-.02f,-.08f}};
            Path.Steer=Steer;
            Actor.DoorMotion(1.f,Mark,true,Dt,{double(Side),0.,0.},Path);
            Actor.Advance(Dt,0.f,false,{},2.f,-1.f,false);
            if (Time>=float(PosadkaDoorway::Action::Interior))
            {
                for (size_t K=0;K<Target.size();++K)
                {
                    if (I>EndTick-Hz)
                        Peak=std::max(Peak,Distance(Points[K]-Previous[K])*Hz);
                    if (I==EndTick-Hz) Travel=std::max(Travel,Distance(Points[K]-Target[K]-Anchor));
                    if (I<EndTick-1) continue;
                    Jump=std::max(Jump,Distance(Points[K]-Target[K]-Anchor));
                    BasisGap=std::max({BasisGap,Distance(S.Dynamic[0].N[K]-Ref.Dynamic[0].N[K]),
                        Distance(S.Dynamic[0].Tangents[K].V-Ref.Dynamic[0].Tangents[K].V)});
                }
                Previous=Points;
            }
            if (I==Hz*3/2)
            {
                std::fprintf(stderr,"sill side=%d utug=%d hz=%d inner_cm=%.2f outer_cm=%.2f\n",Side,Partner,Hz,Foot(false),Foot(true));
                assert(Foot(false)>60. && Foot(true)<10.);
            }
        }
        if (Side<0) std::fprintf(stderr,"parked,%d,%d,%.2f,%.7f,%.7f,%.3f,%.3f\n",
            Partner,Hz,Steer,Jump,BasisGap,Travel,Peak);
        if (Steer==0.) std::fprintf(stderr,"cabin,%d,%d,%d,%zu,%.7f,%.7f,%.3f,%.3f\n",
            Side,Partner,Hz,Target.size(),Jump,BasisGap,Travel,Peak);
        assert(Jump<.002 && BasisGap<.002 && Travel>4. && Peak<250.);
        assert(Foot(false)>110. && Foot(true)>81.);
        for (int I=0;I<Hz/5;++I) Tick(0.f);
        assert(S.AtDoor.Gain==0 && S.AtDoor.Side==0 && Reach()<Start+6.);
    }
    if (Steer==0.) std::fprintf(stderr,"door_motion utug=%d hz=%d reached_cm=%.4f both_sides=1\n",Partner,Hz,Worst);
}
