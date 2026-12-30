// Starts at the adapter boundary, after the workshop has handed over the
// outcome. Skip and rewind go through Encore::Advance just as in TickStory.
static void EncoreFailures()
{
    APosadkaMode A;
    assert(!A.StartEncore());
    A.Remix.Start(Hero::Utyug,Job::Kept,false);
    assert(!A.StartEncore() && !A.FirstRoom);
    A.Remix.Start(Hero::Tsarev,Job::Missed,false);
    assert(!A.StartEncore() && !A.FirstRoom);
    for (auto F:{Fault::Room,Fault::Author,Fault::Friend,Fault::Outfit,Fault::Seated,Fault::Prop,Fault::Camera,Fault::View})
    {
        APosadkaMode S(F);
        S.Remix.Start(Hero::Tsarev,Job::Kept,false);
        assert(!S.StartEncore());
        Stop(S,true,true);
        assert(!S.Lights && !S.Audio && !S.Stops && S.User.View==S.Car && !S.User.Cuts);
    }
    for (int Exit=0;Exit<3;++Exit)
    {
        APosadkaMode S;
        S.Player.Tick=false;
        S.Remix.Start(Hero::Tsarev,Job::Broken,false);
        assert(S.StartEncore() && !S.StartFirstTake());
        if (!Exit) assert(!S.Remix.Advance(.01,false,true,false));
        else
        {
            if (Exit==1) S.User.View=&S.External;
            else S.FirstDeck->Alive=false;
            assert(!S.UpdateEncore());
        }
        Stop(S,false,true);
        assert(S.User.View==(Exit==1 ? &S.External:S.Car) && S.User.Cuts==(Exit==1 ? 1:2));
        assert(S.Audio==1 && S.Lights==2 && S.Stops==1);
    }
    // Switch productions in one play session. The prop and outfit from one
    // scene must not leak to the next, even if creation failed halfway.
    APosadkaMode Session;
    for (bool Replay:{false,true,false})
    {
        if (Replay)
        {
            Session.Room.Root.Fail=Fault::Seated;
            Session.Remix.Start(Hero::Tsarev,Job::Broken,false);
            assert(!Session.StartEncore());
            Stop(Session,true,true);
            Session.Room.Root.Fail=Fault::None;
            Session.Remix.Start(Hero::Tsarev,Job::Kept,false);
            assert(Session.StartEncore() && !Session.UpdateFirstTake());
        }
        else
        {
            Session.Debut.Start(Hero::Tsarev,false);
            assert(Session.StartFirstTake() && !Session.UpdateEncore());
        }
        Frame(Session);
        Stop(Session,true,Replay);
    }
    assert(Session.User.View==Session.Car && Session.Audio==3 && Session.Lights==6 && Session.Stops==3);
}

// Test motion of the two actual reels, not a change in level meter colours.
// Mark the first vertex on each hub and sample its travel in the YZ plane.
static FVector Mark(const Mesh& Deck,int Side)
{
    for (const auto& V:Deck.Vertices)
    {
        const auto& P=V.Position;
        if (P[2]>57.5 && P[2]<60.5 && Side*P[1]>1. && Side*P[1]<3.3)
            return {P[0],P[1],P[2]};
    }
    assert(false);
    return {};
}

static void RunEncore(Job Result,int Hz,int Screen)
{
    // Key creation would fail. The encore must not need one, even on retry.
    APosadkaMode S(Fault::Key);
    S.User.Screen=Screen;
    auto& E=S.Remix;
    E.Start(Hero::Tsarev,Result,false);
    assert(S.StartEncore());
    Frame(S);
    const auto Match=[&](const Mesh& Deck)
    {
        const auto& A=S.Prop.Moving.Vertices;
        const auto& B=Deck.Vertices;
        return A.size()==B.size() && !std::memcmp(A.data(),B.data(),A.size()*sizeof(B[0]));
    };
    const auto Initial=PosadkaStory::FirstDeck::BuildEncore(0.);
    assert(Match(Initial));
    const double Dt=1./Hz;
    int Calls=1;
    const auto Step=[&]()
    {
        const int Before=S.Prop.Updates;
        assert(E.Open() && E.Mix==Result && S.UpdateEncore());
        ++Calls;
        Frame(S);
        assert(S.Prop.Updates==Before+1);
        assert(Match(PosadkaStory::FirstDeck::BuildEncore(E.Time)));
    };
    while (E.Time<9.) {assert(E.Advance(Dt,E.Window(),false,false)); Step();}
    assert(E.Sampled && S.FirstCut==3 && S.User.Cuts==4 && !S.Stops && !Match(Initial));
    assert(E.Advance(Dt,false,false,true));
    Step();
    assert(!E.Sampled && E.Time==0. && S.Stops==1 && S.FirstCut==0 && Match(Initial));
    const int Before=S.User.Cuts-1;
    while (E.Advance(Dt,Screen==3840 && E.Window(),false,false))
    {
        const FVector Last[]={Mark(S.Prop.Moving,-1),Mark(S.Prop.Moving,1)};
        Step();
        assert(S.User.Cuts-Before==1+S.FirstCut);
        if (E.Time>9.) assert(E.Sampled==(Screen==3840));
        for (int Side:{-1,1})
        {
            const double Radius=Side<0 ? 1.47:1.15;
            const double Travel=(Mark(S.Prop.Moving,Side)-Last[Side>0]).Size();
            assert(std::abs(Travel-1.67*std::sin(2.38*Dt/Radius))<.0001);
        }
    }
    assert(!E.Open() && S.FirstCut==6 && S.User.Cuts-Before==7 && S.Audio==Calls && S.Room.Count==2);
    Stop(S,true,true);
    assert(S.User.View==S.Car && S.User.Cuts==Before+8 && S.Stops==2 && S.Lights==2);
    std::printf("Encore-%s,%d,%d,%d,%d,%d,%d\n",Result==Job::Kept ? "kept":"broken",
                Hz,Screen,Calls,S.Prop.Updates,S.User.Cuts-Before-1,S.Stops);
}
