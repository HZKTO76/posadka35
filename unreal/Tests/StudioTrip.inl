// В один профиль идут подписи, номер ведомости, оба канала и последствия для аванса.
// Ведём сцену через команды игрока. Положение машины выставляет дорожный стенд.
void ThroughStudio(APosadkaMode& M,int Path,const auto& Step,const auto& Stop,
                   const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    const bool Tow=Path==0,Solo=Path==1;
    if (Tow)
    {
        APosadkaMode Trial;
        Trial.bStudioTrial=true;
        Trial.BeginChapters();
        assert(Trial.Chapters.Book.Encode()==B.Encode() && Trial.Story.Lead==Hero::Utyug);
        assert(Trial.ChapterRole() && Trial.Car->Pilot->HasRole(true) && Trial.ChapterDisk.empty());
    }
    M.WithOutput=true;
    // Попадание точно в остановленный кадр 80-мс резерва на стыке.
    const auto DuringTail=[&](K Key)
    {
        Wait([&]{return M.VoiceTail.Held>0.;});
        // У 30 Гц округление float оставляет до двух наносекунд хода.
        const double T=M.Motel.T;
        Step(Key);
        assert(std::abs(M.Motel.T-T)<1.e-8 && M.VoiceTail.Held>0.);
    };
    const auto Resume=[&](const auto& Order)
    {
        const auto Saved=Order;
        Step(K::BackSpace);assert(!M.Motel.Active() && Saved.Active());
        for (K Key:{K::E,K::Tab,K::One,K::R,K::Enter})
        {
            Together(K::BackSpace,Key);
            assert(Order==Saved && !M.Motel.Active());
        }
        Step(K::E);assert(Order==Saved && M.Motel.Active());
    };
    const auto Answer=Tow ? K::Three:Solo ? K::Two:K::One;
    {
        using P=PosadkaContract::Phase;
        const auto& V=M.Motel.Contract;
        Park(PosadkaContract::Venue);
        Together(K::Tab,K::E);Together(K::E,K::R);
        assert(!V.Active() && M.Story.Lead==Hero::Utyug);
        Step(K::E);Wait([&]{return V.Now==P::Desk;});
        Step(K::One);Step(K::Two);assert(V.NextItem==P::Case && !V.Seen);
        Step(K::Two);assert(V.NextItem==P::Idle);
        DuringTail(K::Two);assert(V.NextItem==P::Case && !V.Seen);
        Wait([&]{return V.Now==P::Case;});
        assert(V.Seen==1 && !V.Papers());
        Stop(49,"подпись на договоре");
        if (Tow || Solo)
        {
            Step(K::Three);assert(V.NextItem==(Tow ? P::Tape:P::Idle));
        }
        Wait([&]{return V.Now==P::Desk;});
        assert(V.Papers() && V.Heard()==Tow);
        Step(K::E);
        if (!Tow)
        {
            Step(K::E);assert(V.Early);
            Wait([&]{return V.Now==P::Miss;});
            DuringTail(Solo ? K::One:K::E);assert(V.Now==P::Miss && !V.Stamped);
            Wait([&]{return V.Now!=P::Miss;});
        }
        if (!Solo)
        {
            Wait([&]{return V.Window();});Step(K::E);assert(V.Marked);
            Wait([&]{return V.Now==P::Choose;});
        }
        assert(V.Now==P::Choose && V.Stamped==!Solo);
        Together(K::One,K::Two);
        if (!Tow) {Step(K::Three);assert(!V.Pick);}
        Step(Answer);Wait([&]{return V.Now==P::Review;});
        Stop(49,Solo ? "без печати":"без штрафа");
        Wait([&]{return V.Ready();});
        Resume(M.ContractOrder);assert(V.Now==P::Answer && V.Pick==3-Path);
        Wait([&]{return V.Now==P::Review;});
        Wait([&]{return V.Ready();});
        Together(K::One,K::E);Step(K::E);
        assert(B.Page==50 && B.Choice[49]==3-Path && B.Waiver==!Solo && !M.ContractOrder.Active());
    }
    {
        using P=PosadkaWindow::Phase;
        const auto& V=M.Motel.Window;
        Park(PosadkaWindow::Venue);
        Step(K::Tab);assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
        Together(K::E,K::Tab);Together(K::E,K::R);assert(!V.Active());
        Step(K::E);Wait([&]{return V.Now==P::Ticket;});
        Wait([&]{return V.Now==P::Scan;});
        assert(V.Row==2 && V.Target()!=2);
        Step(K::E);Step(K::Three);assert(V.Now==P::Wrong && V.ShowTicket && !V.Checked);
        Step(K::Three);assert(!V.ShowTicket);DuringTail(K::Three);assert(V.ShowTicket);
        Wait([&]{return V.Now==P::Ticket;});assert(V.Assisted);
        Wait([&]{return V.Now==P::Scan;});
        while (V.Row!=V.Target())
        {
            Step(V.Row<V.Target() ? K::Two:K::One);
            assert(V.Moving());
            Step(K::E);assert(V.VerifyRow && !V.Checked && V.Now==P::Scan);
            if (V.Row!=V.Target()) {Step(K::One);assert(!V.VerifyRow);}
            Wait([&]{return !V.Moving();});
        }
        assert(V.Now==P::Proof && !V.Checked);
        Wait([&]{return V.Now==P::Choose;});assert(V.Checked);
        Stop(50,"номер на корешке");
        Resume(M.WindowOrder);assert(V.Now==P::Choose && V.Checked);
        Together(K::One,K::Two);Step(Answer);
        Wait([&]{return V.Now==P::Review;});Wait([&]{return V.Ready();});
        Together(K::One,K::E);Step(K::E);
        assert(B.Page==51 && B.Choice[50]==3-Path && !M.WindowOrder.Active());
    }
    {
        using P=PosadkaStudio::Phase;
        const auto& V=M.Motel.Studio;
        Park(PosadkaStudio::Venue);
        if (Solo) Step(K::Tab);
        const auto Lead=M.Story.Lead;
        assert((Lead==Hero::Utyug)==Solo && M.ChapterRole());
        Together(K::E,K::Tab);Together(K::E,K::R);assert(!V.Active());
        Step(K::E);Wait([&]{return V.Now==P::Desk;});
        Together(K::E,K::Tab);assert(V.Friend==Solo && V.Now==P::Desk);
        const int First=V.Bit();
        Step(K::E);Step(K::Tab);assert(V.PassPhones && !V.Heard && V.Friend==Solo);
        Step(K::Tab);assert(!V.PassPhones);DuringTail(K::Tab);assert(V.PassPhones);
        Wait([&]{return V.Now==P::Desk;});
        assert(V.Heard==First && V.Friend!=Solo && M.Story.Lead==Lead);
        assert(V.Passing());
        Wait([&]{return V.T>=1.25;});
        assert(!M.StudioCues.empty() && M.StudioCues.back()==P::Desk && !M.VoiceTail.End);
        const auto Playing=M.StudioOrder;
        Step(K::E);
        assert(V.Now==P::Desk && V.NextChannel==P::Listen && Playing==M.StudioOrder);
        Stop(51,"передача наушников");
        Wait([&]{return V.Now==P::Listen;});
        assert(!V.Passing() && !V.T && V.Heard==First && M.Story.Lead==Lead);
        Wait([&]{return V.Now==P::Desk;});
        assert(V.Heard==3 && !V.Mixed);
        Step(K::One);
        if (!Tow)
        {
            Step(K::E);assert(V.Now==P::Miss);
            DuringTail(Solo ? K::One:K::Two);assert(V.Now==P::Miss && V.Assisted);
            Wait([&]{return V.Now!=P::Miss;});
        }
        if (Tow || Solo)
        {
            Wait([&]{return V.InRange(V.T);});Step(K::E);
        }
        assert(V.Now==P::Mix);
        Wait([&]{return V.Now==P::Choose;});assert(V.Mixed && V.Apology()==Solo);
        if (Tow)
        {
            Step(K::Tab);assert(V.Now==P::Desk && V.Heard==3 && !V.Mixed);
            Wait([&]{return V.T>=1.25;});
            Step(K::One);assert(V.Passing() && V.NextChannel==P::Cue);
            Stop(51,"вернулись к пульту");
            Resume(M.StudioOrder);
            assert(!V.Passing() && V.NextChannel==P::Idle);
            assert(V.Now==P::Desk && V.Heard==3 && !V.Mixed);
            Step(K::E);Wait([&]{return V.Now==P::Desk;});
            Step(K::One);Wait([&]{return V.InRange(V.T);});Step(K::E);
            Wait([&]{return V.Now==P::Choose;});
        }
        Together(K::One,K::Two);
        if (Solo)
        {
            Step(K::Two);Wait([&]{return V.Now==P::Review;});DuringTail(K::One);
            assert(V.Reconsider && V.Pick==2 && M.StudioOrder.Pick==2);
            Wait([&]{return V.Now==P::Choose;});assert(!V.Pick && !M.StudioOrder.Pick);
        }
        else {Step(K::Three);assert(!V.Pick);}
        Step(Tow ? K::One:Solo ? K::Three:K::Two);
        Wait([&]{return V.Now==P::Review;});Wait([&]{return V.Ready();});
        assert(Lead==M.Story.Lead);
        Stop(51,Tow ? "весь БПАН":Solo ? "публичное извинение":"один в титрах");
        Together(K::E,K::One);Step(K::E);
        assert(B.Page==52 && !M.StudioOrder.Active() && B.Choice[51]==(Tow ? 1:Solo ? 3:2));
        assert(B.CrewCredit()==(Tow || Solo) && B.Waiver==!Solo);
        assert(B.OptionsNow().Count()==(Tow ? 3:2));
        Stop(52,Tow ? "эфир на аванс":"продажа или залог");
        M.WithOutput=false;
    }
}
