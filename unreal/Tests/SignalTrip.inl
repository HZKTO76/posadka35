// Продолжение трёх историй через TickChapters. Положения стоянок задаёт стенд.
void ThroughSignal(APosadkaMode& M,int Path,const auto& Step,const auto& Stop,
                   const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    if (!M.SignalTrial)
    {
        APosadkaMode Trial;
        Trial.SignalTrial=Path+1;Trial.BeginChapters();
        assert(Trial.Chapters.Book.Encode()==B.Encode() && Trial.ChapterDisk.empty());
        assert(Trial.Story.Lead==M.Story.Lead && M.Story.Lead==Hero::Tsarev);
    }
    const int Cash=B.History().GarageDollars;
    const bool Father=Path==0,Mother=Path==1,Family=Path==2;
    const auto Next=[&](const auto& V,auto P){Wait([&]{return V.Now==P;});};
    const auto Catch=[&](const auto& V)
    {
        Wait([&]{return V.Window();});
        Step(K::E);
    };
    const auto Finish=[&](const auto& V)
    {
        Wait([&]{return V.Part()>=1;});
        Wait([&]{return V.Ready();});
        Together(K::E,K::Tab);
        Step(K::E);
    };
    M.WithOutput=true;
    {
        using P=PosadkaLot::Phase;
        const auto& V=M.Motel.Lot;
        Park(PosadkaLot::Venue);
        Step(K::E);
        assert(V.Now==P::Entry && M.Story.Lead==Hero::Tsarev);
        assert(std::string_view(V.Say().Id)==(Family ? "m77_number":"m77_hush"));
        Next(V,P::Buzz);
        Stop(77,"завибрировал телефон");
        if (!Mother) Catch(V);
        Next(V,P::Reveal);
        assert(V.Muted==!Mother);
        Next(V,P::Choice);
        Stop(77,"разговор Вики");
        Together(K::One,K::Two);
        Step(Father ? K::One:K::Two);
        if (Family)
        {
            Step(K::BackSpace);Stop(77,"у двери номера");Step(K::E);
            assert(V.Now==P::After && V.Pick==2 && V.Muted);
        }
        Finish(V);
        assert(B.Page==78 && B.First(77)==Father && B.LotTape==Family);
        Stop(78,Father ? "предупредили Антона":Family ? "признание на ленте":"услышали без записи");
    }
    {
        using P=PosadkaSpool::Phase;
        const auto& V=M.Motel.Spool;
        Park(PosadkaSpool::Venue);Step(K::Tab);Step(K::E);
        assert(V.Now==P::Entry && V.Recorded==Father && M.Story.Lead==Hero::Utyug);
        Next(V,P::Choice);
        const bool Engineer=Family && V.Engineer;
        Step(Engineer ? K::Three:Father ? K::One:K::Two);
        assert(V.Now==P::Source);
        Stop(78,Engineer ? "дорожка звукача":Father ? "кассета Антона":"звонок Дюше");
        Next(V,P::Listen);
        if (!Mother) Catch(V);
        Next(V,P::After);
        assert(V.Caught==!Mother);
        Stop(78,"между составами");Finish(V);
        assert(B.Page==79 && B.RailMark==!Mother);
        Stop(79,"к путевой будке");
    }
    {
        using P=PosadkaHalt::Phase;
        const auto& V=M.Motel.Halt;
        if (Father)
        {
            Step(K::Three);assert(V.Speaker.Active() && M.HaltOrder.Called);
            Stop(79,"врач на связи");
            M.Steady=false;Step(K::None);
            Wait([&]{return !V.Speaker.Active();});
        }
        if (Family) Step(K::Tab);
        Park(PosadkaHalt::Venue);Step(K::E);
        assert(V.Now==P::Entry && V.Partner==!Family && V.Called==Father);
        Next(V,P::Lift);
        if (!Mother) Catch(V);
        if (!Father)
        {
            Next(V,P::Choice);Step(Mother ? K::One:K::Two);
        }
        Next(V,P::Source);
        Stop(79,"подняли Антона");
        Next(V,P::Listen);Next(V,P::After);
        assert(V.Caught==!Mother);Finish(V);
        assert(B.Page==80 && B.CanReply()==Father && B.SteadyLift==!Mother);
        Stop(80,Mother ? "билет надорван":"целый корешок");
    }
    {
        using P=PosadkaReel::Phase;
        const auto& V=M.Motel.Reel;
        Park(PosadkaReel::Venue);
        if (M.Story.Lead!=Hero::Tsarev) Step(K::Tab);
        Step(K::E);Next(V,P::Search);
        if (!Mother) Catch(V);
        Next(V,P::Choice);
        Stop(80,"под креслом");
        Step(Family ? K::Three:Father ? K::One:K::Two);
        Next(V,P::Flash);
        if (Family) Catch(V);
        Next(V,P::After);
        assert(V.Shot==Family && V.Caught==!Mother);
        Finish(V);
        assert(B.Page==81 && B.LetterIntact==!Mother && B.ExitOrder==Family);
        assert(M.Story.Lead==Hero::Tsarev && B.History().GarageDollars==Cash);
        Stop(81,"после кинозала");
    }
    M.WithOutput=false;
}
