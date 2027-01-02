// Real mode, campaign, possession and boarding code. Host doubles for UE and disk.
void CheckSwitch()
{
    using namespace PosadkaStory;
    int runs=0;
    for (int model=0;model<PosadkaLineup::Count;++model)
        for (bool third:{false,true})
            for (bool story:{false,true})
                for (bool utug:{false,true})
                {
                    Pair p(model,third);
                    auto& mode=p.Mode;
                    auto& c=mode.Story;
                    mode.bStory=story;
                    mode.bFreeDuo=!story;
                    c.Lead=utug?Hero::Utyug:Hero::Tsarev;
                    if (story) c.Place=Stop::Station;
                    const auto start=c.Encode();
                    UPosadkaHero pilot;
                    p.Car.Pilot=&pilot;
                    p.A.Utug=utug;
                    p.B.Utug=!utug;
                    mode.RestoreLead();
                    const auto refused=[&]()
                    {
                        const auto view=p.PC.View;
                        auto* pawn=p.PC.Pawn;
                        const auto lead=c.Lead;
                        const int written=mode.Saves;
                        assert(!mode.TickDuo());
                        assert(p.PC.Pawn==pawn && c.Lead==lead && mode.Saves==written);
                        assert(p.PC.View.Pitch==view.Pitch && p.PC.View.Yaw==view.Yaw);
                        assert(pilot.HasRole(lead==Hero::Utyug));
                    };
                    for (const int k:{EKeys::F6,EKeys::PageDown,EKeys::R,EKeys::F})
                    {
                        p.PC.Keys=EKeys::Tab|k;
                        refused();
                    }
                    p.PC.Keys=0;
                    refused();
                    p.PC.Keys=EKeys::Tab;
                    p.PC.Reject=&p.Second;
                    refused();
                    assert(mode.Walker==&p.First && mode.Companion==&p.Second && p.First.HoldsCar(&p.Car));
                    p.PC.Reject=nullptr;
                    p.B.Utug=utug; refused(); p.B.Utug=!utug;
                    pilot.Missing=true; refused(); pilot.Missing=false;
                    for (const auto phase:{Phase::Choice,Phase::Scene,Phase::Brake})
                    {
                        c.Mode=phase; refused();
                    }
                    c.Mode=Phase::Travel;
                    p.First.Position.X=2100; // far from the door, within sight of the partner
                    assert(!mode.CanBoard() && mode.TickDuo());
                    assert(mode.Walker==&p.Second && p.PC.Pawn==&p.Second && pilot.HasRole(!utug));
                    assert(!mode.CanBoard() && mode.TickDuo());
                    assert(c.Encode()==start && mode.Walker==&p.First && pilot.HasRole(utug));
                    p.First.Position.X=0;
                    assert(mode.TickDuo());
                    p.Board();
                    assert(pilot.HasRole(!utug) && mode.Saves==3);
                    mode.bMap=true; refused(); mode.bMap=false;
                    mode.bGarage=true; refused(); mode.bGarage=false;
                    mode.Pursuit.Stars=1; refused(); mode.Pursuit.Stars=0;
                    p.Car.Tyre.Overturned=true; refused(); p.Car.Tyre.Overturned=false;
                    p.Car.bGrounded=false; refused(); p.Car.bGrounded=true;
                    p.Car.Drive.YawRate=.16; refused(); p.Car.Drive.YawRate=0;
                    p.Car.Up.Z=.84; refused(); p.Car.Up.Z=1;
                    p.Car.Velocity.Z=28; refused(); p.Car.Velocity.Z=0;
                    p.PC.Target=&p.First; refused(); p.PC.Target=&p.Car;
                    p.PC.Authority=false; refused(); p.PC.Authority=true;
                    assert(mode.TickDuo() && c.Encode()==start && pilot.HasRole(utug));
                    assert(mode.TickDuo() && pilot.HasRole(!utug));
                    assert(p.PC.Pawn==&p.Car && p.PC.Target==&p.Car && mode.Saves==5);
                    assert(!mode.ChapterSaves);
                    ++runs;
                }
    // At the pier, control changes once. An interrupted transfer must be
    // recoverable without changing either walker's identity or the car pilot.
    for (bool Third:{false,true})
    {
        Pair Pier(PosadkaLineup::Torp,Third);
        UPosadkaHero Seat;
        Pier.Car.Pilot=&Seat;
        Pier.A.Utug=false;
        Pier.B.Utug=true;
        auto& M=Pier.Mode;
        M.bChapters=M.bStoryRehearsal=true;
        M.Story.Lead=Hero::Tsarev;
        M.Chapters.Book.Page=18;
        M.RestoreLead();
        Pier.PC.Keys=EKeys::Tab|EKeys::E;
        assert(M.TickDuo() && M.Walker==&Pier.First && Seat.HasRole(false));
        Pier.PC.Keys=EKeys::Tab;
        Pier.PC.Reject=&Pier.Second;
        assert(!M.TickDuo() && M.Walker==&Pier.First && M.Story.Lead==Hero::Tsarev && Seat.HasRole(false));
        Pier.PC.Reject=nullptr;
        for (int Page=18;Page<=28;++Page)
        {
            M.Chapters.Book.Page=Page;
            assert(M.TickDuo() && M.TickDuo());
            assert(M.Walker==&Pier.Second && M.Companion==&Pier.First && Pier.PC.Pawn==M.Walker);
            assert(M.Story.Lead==Hero::Utyug && Seat.HasRole(true));
        }
        M.Chapters.Book.Page=29;
        assert(M.TickDuo() && M.Walker==&Pier.First && M.Story.Lead==Hero::Tsarev && Seat.HasRole(false));
    }
    // A rejected foot handover must leave both the pawn and the hut checkpoint alone.
    Pair hut;
    UPosadkaHero pilot;
    hut.Car.Pilot=&pilot;
    hut.A.Utug=false;
    hut.B.Utug=true;
    auto& mode=hut.Mode;
    mode.Story.Lead=Hero::Tsarev;
    mode.RestoreLead();
    mode.Chapters.Book.Page=79;
    mode.HaltOrder={true,false,false,3,false};
    for (int key:{EKeys::M,EKeys::I,EKeys::Three})
    {
        hut.PC.Keys=EKeys::Tab|key;
        assert(!mode.TickDuo() && !mode.ChapterSaves && !mode.HaltOrder.Partner);
    }
    hut.PC.Keys=EKeys::Tab;
    hut.PC.Reject=&hut.Second;
    assert(!mode.TickDuo() && !mode.ChapterSaves && mode.Walker==&hut.First);
    hut.PC.Reject=nullptr;
    assert(mode.TickDuo() && mode.ChapterSaves==1 && mode.HaltOrder.Partner);
    assert(mode.Walker==&hut.Second && mode.Story.Lead==Hero::Utyug && pilot.HasRole(true));
    std::printf("Duo: %d configurations, %d successful transfers, blocked input and rollback OK\n",runs,runs*5);
}
