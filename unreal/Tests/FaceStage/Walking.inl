// Run through the component and inspect the uploaded P35H geometry.
void Walking(const TSharedPtr<FHeroData>& Data,bool Partner,int Hz)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(Partner));
    auto& W=Actor.Probe;
    const auto Root=Actor.FootOrigin();
    assert(Root.X==344 && Root.Y==-209 && Root.Z==82 && Root.Yaw==90);
    S.FloorGapCm=2;
    W.Raised=true;
    const auto Upper=Actor.GroundAt(17,-10),Lower=Actor.GroundAt(17,10);
    assert(W.Calls==2 && W.Last[0].X==354 && W.Last[0].Y==-192 && W.Last[1].X==334);
    assert(std::abs(Upper.Height-.08f)<1.e-6f && Lower.Height==0 && Lower.Normal.Y==1);
    assert(std::abs(Upper.Normal.X+1./std::sqrt(65.))<1.e-6 &&
           std::abs(Upper.Normal.Y-8./std::sqrt(65.))<1.e-6 && std::abs(Upper.Normal.Z)<1.e-6);
    for (auto* Flag:{&W.Miss,&W.Inside,&W.Steep})
    {
        *Flag=true;
        const auto Rejected=Actor.GroundAt(17,-10);
        assert(Rejected.Height==0 && Rejected.Normal.Y==1);
        *Flag=false;
    }
    W.Calls=0;
    const float Dt=1.f/Hz;
    const auto Tick=[&](int Expected,bool Air=false,float Latch=-1.f)
    {
        const int Before=W.Calls;
        Actor.Advance(Dt,Air ? 250.f:0.f,Air,{},2.f,Latch,false);
        assert(W.Calls==Before+Expected);
    };
    auto& Mesh=Actor.Main.Parts[PosadkaRig::Body];
    Tick(0); // First sample after placement.
    for (int I=0;I<Hz/2;++I) Tick(2);
    assert(W.Last[0].X>344 && W.Last[1].X<344);
    double Low[2]{999,999};
    const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
    for (size_t I=0;I<Rest.size();++I)
    {
        if (Rest[I].P.Y>.125f) continue;
        const int Side=Rest[I].P.X<0;
        Low[Side]=std::min(Low[Side],Mesh.P[I].Z+2.);
    }
    const double Rise=Low[0]-Low[1];
    std::fprintf(stderr,"sole actor=%s hz=%d raised_cm=%.3f flat_cm=%.3f\n",
        Partner ? "Utug":"Tsarev",Hz,Low[0],Low[1]);
    assert(Rise>5 && Rise<11 && std::abs(Low[1])<1.);
    W.Raised=false;
    for (int I=0;I<Hz/3;++I)
    {
        Actor.Transform.Location.Y+=100./Hz;
        Tick(2);
    }
    assert(S.Walk.Speed>99 && S.Walk.Speed<101);
    const auto Phase=S.Walk.Phase;
    const int OldUpdates=Mesh.Updates;
    Actor.Visible=false;
    for (int I=0;I<Hz/2;++I)
    {
        Actor.Transform.Location.Y+=100./Hz;
        Tick(0);
    }
    assert(S.Walk.Phase!=Phase && Mesh.Updates==OldUpdates);
    Actor.Visible=true;
    Actor.Transform.Location.Y+=100./Hz;
    Tick(2);
    assert(!S.Walk.Cut && std::abs(S.Walk.Distance-100.f/Hz)<.001f);
    const auto Revealed=Mesh.P;
    Actor.Transform.Location.Y+=100./Hz;
    Tick(2);
    double Peak=0;
    for (size_t I=0;I<Revealed.size();++I)
    {
        const auto Delta=Mesh.P[I]-Revealed[I];
        Peak=std::max(Peak,std::hypot(Delta.X,Delta.Y,Delta.Z)*Hz);
    }
    std::fprintf(stderr,"walk actor=%s hz=%d probes=%d reveal_peak_cm_s=%.2f\n",
        Partner ? "Utug":"Tsarev",Hz,W.Calls,Peak);
    assert(Peak<650);
    Tick(0,false,.42f); // Grip takes precedence over walking.
    Tick(2);
    const int TickCount=Mesh.Updates;
    const auto Before=W.Calls;
    Actor.TakeOutfit=0;
    Actor.SpotterTake({});
    assert(W.Calls==Before && Mesh.Updates==TickCount+1);
    for (int I=0;I<Hz/5;++I) Tick(0,true);
    assert(S.Walk.Current==PosadkaLocomotion::Mode::Flight);
}
