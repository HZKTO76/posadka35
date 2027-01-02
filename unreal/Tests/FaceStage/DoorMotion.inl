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
        const int BaseSections=Actor.Head->GetNumSections();
        assert(S.BoardingGlasses==INDEX_NONE);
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
        // The walking avatar already owns a brow section. Its temporary
        // glasses must be distinct from that section and match the actual
        // driver's rigid mesh, including the final head transform.
        double HeadGap=0.,AxisGap=0.;
        const bool Wears=!Partner && Side<0;
        const int Cut=int(std::lround(Hz*PosadkaDoorway::Action::Interior));
        constexpr int DriverSlot=PosadkaRig::Glasses-PosadkaRig::Lashes;
        assert(Ref.BoardingGlasses==INDEX_NONE);
        const auto CheckGlasses=[&](bool Inside,bool Created)
        {
            assert(Actor.HasRole(Partner));
            const bool Added=Wears && Created;
            assert(Actor.Head->GetNumSections()==BaseSections+int(Added));
            assert(S.BoardingGlasses==(Added ? BaseSections:INDEX_NONE));
            if (!Added) return;
            assert(Actor.Head->IsMeshSectionVisible(BaseSections)==Inside);
            const auto& Original=Seated.Top.Parts[DriverSlot];
            const auto& Temporary=Actor.Top.Parts[BaseSections];
            assert(!Original.P.empty() && Original.P==Temporary.P);
            assert(Temporary.Material && Temporary.Material==Original.Material);
            assert(Temporary.Updates==0);
        };
        const auto Cross=[&](int I)
        {
            const float Time=float(I)/Hz;
            PosadkaSill::Frame Path{Time,Side>0,{1.485f*Side,-.02f,-.08f}};
            Path.Steer=Steer;
            Actor.DoorMotion(1.f,Mark,true,Dt,{double(Side),0.,0.},Path);
            Actor.Advance(Dt,0.f,false,{},2.f,-1.f,false);
        };
        // The straight run already covers the full exterior. Additional
        // lock angles start at the cut and measure every interior frame.
        for (int I=Steer==0. ? 1:EndTick-Hz;I<=EndTick;++I)
        {
            Cross(I);
            CheckGlasses(I>=Cut,I>=Cut);
            if (I>=Cut)
            {
                if (Wears && I>=EndTick-1)
                {
                    HeadGap=std::max(HeadGap,Distance(Actor.Top.Origin-Seated.Top.Origin-Anchor));
                    AxisGap=std::max({AxisGap,Distance(Actor.Top.Forward-Seated.Top.Forward),
                                      Distance(Actor.Top.Up-Seated.Top.Up)});
                    assert(HeadGap<.002 && AxisGap<.002);
                }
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
        if (Wears) std::fprintf(stderr,"glasses,%d,%.2f,%zu,%.8f,%.8f\n",
            Hz,Steer,Actor.Top.Parts[BaseSections].P.size(),HeadGap,AxisGap);
        assert(Foot(false)>110. && Foot(true)>81.);
        // Retrace through the cut, pause on each side, then re-enter.
        // Repeated reversals reuse one hidden section, including after abort.
        if (Steer==0.)
        {
            for (int I=EndTick-1;I>=Cut-1;--I)
            {
                Cross(I);
                CheckGlasses(I>=Cut,true);
            }
            for (int I:{Cut-1,Cut,Cut,Cut+1,Cut,Cut-1,Cut})
            {
                Cross(I);
                CheckGlasses(I>=Cut,true);
            }
        }
        for (int I=0;I<Hz/5;++I)
        {
            Tick(0.f);
            CheckGlasses(false,true);
        }
        assert(S.AtDoor.Gain==0 && S.AtDoor.Side==0 && Reach()<Start+6.);
        if (Wears && Steer==0.)
        {
            for (bool Next:{true,false})
            {
                assert(Actor.RebuildAvatar(Next) && Actor.HasRole(Next));
                assert(S.BoardingGlasses==INDEX_NONE);
                assert(Actor.Head->GetNumSections()==S.Layers-PosadkaRig::Lashes+int(!S.BrowHair.Rest.empty()));
            }
            Cross(Cut);
            CheckGlasses(true,true);
        }
    }
    if (Steer==0.) std::fprintf(stderr,"door_motion utug=%d hz=%d reached_cm=%.4f both_sides=1\n",Partner,Hz,Worst);
}
