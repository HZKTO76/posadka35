// №69–76. За физику дороги и пеший подход отвечает стенд. Смена водителя,
// реакции на нажатия, таймеры, кабина и решения идут через TickChapters.
void ThroughAirfield(APosadkaMode& M,int Path,int StopPage,const auto& Step,const auto& Stop,
                     const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    const int Cash=B.History().GarageDollars;
    const bool Hall=Path==0,Free=Path==1;
    const auto Button=[](int N){assert(N>=1 && N<=3);return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    const auto Next=[&](const auto& V,auto Phase)
    {
        Wait([&]{return V.Now==Phase;});
    };
    const auto Cue=[&](const auto& V)
    {
        Wait([&]{return V.Window();});
        Step(K::E);
    };
    // В длинных ответах ждём отдельные такты. Предел ожидания стенда
    // ограничен двенадцатью секундами, некоторые ответы длятся дольше.
    const auto Finish=[&](const auto& V)
    {
        if (!V.Ready()) Wait([&]{return V.Ready() || V.T>5.;});
        Wait([&]{return V.Ready();});
        Together(K::E,K::Tab);
        Step(K::E);
    };
    M.WithOutput=true;
    {
        namespace X=PosadkaAirlift;
        using P=X::Phase;
        auto& V=M.Motel.Airlift;
        Park(X::Yard);
        assert(!M.ChapterRole());
        Step(K::Tab);Step(K::E);
        assert(V.Now==P::Board && V.Memory==(Hall ? 3:Free ? 1:0));
        Next(V,P::Idle);
        Stop(69,"Бпанчик сел в машину");
        Park(X::Yard,14.99);Step(K::None);assert(!V.Active());
        Park(X::Yard,15.01);Step(K::None);assert(V.Now==P::Ride);
        Step(K::M);assert(!V.Active() && !M.AirliftOrder.Heard);
        Stop(69,"прерванный разговор");
        Step(K::None);assert(V.Now==P::Ride);
        Next(V,P::Idle);
        assert(M.AirliftOrder.Heard);
        Stop(69,"перед проходной");
        Park(X::Field);Step(K::E);Next(V,P::Sweep);
        assert(V.Code==B.Choice[67]);
        if (Free) Step(K::Tab);
        else if (Hall) Cue(V);
        else
        {
            Step(K::E);assert(V.Now==P::Miss);
            Wait([&]{return V.T+1.e-6>=X::Seconds;});
            Step(K::Three);Next(V,P::Proof);assert(V.Assist);
        }
        assert(V.Copy==!Free);
        Stop(69,"талон на рейс");
        Next(V,P::Choose);
        Together(K::One,K::Two);
        Step(Hall ? K::One:K::Two);
        Stop(69,"ответ Бпанчику");
        Finish(V);
        assert(B.Page==70 && B.FlightStub==!Free && B.First(69)==Hall);
        Stop(70,"к гаражу");
    }
    {
        namespace X=PosadkaMidnight;
        using P=X::Phase;
        const auto& V=M.Motel.Midnight;
        Park(X::Venue);Step(K::E);
        assert(V.Now==P::Entry && V.Warned==Hall && V.Stub==!Free);
        Next(V,P::Desk);
        Step(Free ? K::Two:K::One);Next(V,P::Desk);
        Stop(70,"первый осмотр");
        Step(Free ? K::One:K::Two);Next(V,P::Switch);
        Together(K::Tab,K::E);
        assert(M.Story.Lead==Hero::Utyug);
        Step(K::Tab);assert(M.Story.Lead==Hero::Tsarev && V.Now==P::Debate);
        Stop(70,"ключи у Царёва");
        Next(V,P::Choose);
        Step(Hall ? K::One:K::Two);
        if (Free) Step(K::Tab);
        else Cue(V);
        assert(V.Now==P::Broadcast && V.Sent==(Free ? 3:1));
        Stop(70,"объявление");
        Finish(V);
        assert(B.Page==71 && B.ShowNotice==(Free ? 2:1) && B.First(70)==Hall);
        assert(B.History().GarageDollars==Cash);
        Stop(71,"к передатчику");
    }
    {
        using P=PosadkaRelay::Phase;
        const auto& V=M.Motel.Relay;
        Park(PosadkaRelay::Venue);Step(K::E);Next(V,P::Dial);
        assert(V.Code==(Hall ? 1:Free ? 3:2) && V.Notice==B.ShowNotice);
        if (Free)
        {
            Step(K::One);Step(K::E);Next(V,P::Miss);
            Wait([&]{return V.CanRetry();});
            Step(K::Tab);Next(V,P::Find);assert(V.Assisted);
        }
        else {Step(Button(V.Code));Cue(V);}
        Stop(71,"частота найдена");
        Next(V,P::Choose);Step(Free ? K::One:K::Two);
        Stop(71,"на связи с ангаром");
        Finish(V);
        assert(B.Page==72 && B.RadioMark==!Free && B.First(71)==Free);
        Stop(72,"сменить водителя");
    }
    {
        using P=PosadkaCargo::Phase;
        const auto& V=M.Motel.Cargo;
        Step(K::Tab);Step(K::E);Next(V,P::Choose);
        assert(V.Tuned==B.RadioMark && V.Stub==B.FlightStub && V.Tape==!Free);
        Step(Hall ? K::Two:K::One);Next(V,P::Locks);
        Step(K::Two);Next(V,P::Locks);
        Stop(72,"правый замок");
        Step(K::One);Next(V,P::Alarm);Next(V,P::Standby);
        Stop(72,"замки закрыты");
        Together(K::Tab,K::E);Step(K::E);assert(V.Now==P::Call);
        if (!Free) Cue(V);
        Next(V,P::After);assert(V.Pick==(Free ? 2:1));
        Stop(72,"оклик у ангара");
        Finish(V);
        assert(B.Page==73 && B.First(72)==!Free && B.TowStrap==(Hall ? 2:1));
        Stop(73,"к перрону");
    }
    {
        using P=PosadkaApron::Phase;
        const auto& V=M.Motel.Apron;
        Step(K::Tab);
        APosadkaMode Trial;
        Trial.ApronTrial=Path+1;Trial.BeginChapters();
        assert(B.Encode()==Trial.Chapters.Book.Encode() && Trial.ChapterDisk.empty());
        assert(M.Story.Lead==Hero::Tsarev && Trial.Story.Lead==M.Story.Lead);
        Step(K::E);Next(V,P::Standby);
        assert(V.Convoy()==!Hall && V.Mechanic==!Free && V.Notice==B.ShowNotice);
        Step(K::E);
        if (!Free) Cue(V);
        Next(V,P::Cut);
        Stop(73,"оборвалась музыка");
        Next(V,P::Guide);
        if (Free) {Step(Button(3-V.Exit()));Next(V,P::Guide);}
        Step(Button(V.Exit()));Next(V,P::Call);
        assert(V.WasWrong==Free);
        Stop(73,"указан выход");
        Next(V,P::Choose);
        Step(Hall ? K::E:Free ? K::Two:K::One);
        Stop(73,"после выстрелов");
        Finish(V);
        assert(B.Page==74 && B.LastCall==!Free && B.First(73)==!Free);
        assert(B.RopeAtPier()==!Free && B.History().GarageDollars==Cash);
        Stop(74,"вместо взлёта");
    }
    if (StopPage==74) {M.WithOutput=false;return;}
    {
        using P=PosadkaBackwater::Phase;
        const auto& V=M.Motel.Backwater;
        Step(K::Tab);Step(K::E);Next(V,P::Course);
        assert(V.LastCall==B.LastCall && V.Convoy==Free);
        Step(Button(V.SafeSide()));Next(V,P::Approach);
        Stop(74,"курс на затон");
        Next(V,P::Level);
        const auto Key=Button(3-V.SafeSide());
        for (int I=0;!V.Aligned();++I) {assert(I<240);Step(Key);}
        Step(K::E);Next(V,P::Brace);
        Stop(74,"выровнял крыло");
        if (!Free) Cue(V);
        Next(V,P::Splash);
        Stop(74,"удар о воду");
        Finish(V);
        assert(B.Page==75 && B.First(74)==!Free);
        Stop(75,"лодка у причала");
    }
    {
        using P=PosadkaPier::Phase;
        const auto& V=M.Motel.Pier;
        Step(K::Tab);Step(K::E);
        assert(V.Now==P::Entry && V.Hurt==Free && V.Rope==!Free);
        if (Free)
        {
            Next(V,P::Cast);
            Wait([&]{return V.Ring.InReach(V.Mechanic);});
            Step(K::E);Next(V,P::Grip);
            Stop(75,"круг у Утюга");
        }
        Next(V,P::Boat);
        Step(Free ? K::E:K::Two);
        Stop(75,"вытянуть лодку");
        Finish(V);
        assert(B.Page==76 && B.First(75)==Free);
        Stop(76,"назад в гараж");
    }
    {
        using P=PosadkaSilence::Phase;
        const auto& V=M.Motel.Silence;
        Park(PosadkaSilence::Venue);Step(K::E);Next(V,P::Listen);
        assert(V.Hurt==Free && V.Towed==!Free && B.BothTakes()==!Free);
        if (!Free)
        {
            Step(Button(3-V.Motor));Wait([&]{return V.MarkWindow();});
            Step(K::Three);assert(V.Marked);
            Stop(76,"третий стук");
        }
        Step(Button(V.Motor));M.User.HoldingE=true;
        Next(V,P::Quiet);M.User.HoldingE=false;
        Next(V,P::Choice);
        Together(K::E,K::Three);
        assert(!V.Pick && !V.PrivateWords);
        if (Hall)
        {
            Step(K::Three);assert(V.MixWithFather());
            Next(V,P::Review);Step(K::Tab);
            assert(V.Now==P::Choice && !V.Pick);
        }
        Step(Hall ? K::E:Free ? K::One:K::Three);
        assert(V.Now==P::After && V.PrivateWords==Hall);
        if (Hall)
        {
            Step(K::BackSpace);Stop(76,"пауза перед разговором");
            Step(K::E);
            assert(V.Now==P::After && V.PrivateWords && !V.MixWithFather());
        }
        Stop(76,Hall ? "слова отцу":Free ? "запись матери":"семейный трек");
        Finish(V);
        assert(B.Page==77 && B.SpokePrivately()==Hall && B.KeyEcho==!Free);
        assert(B.History().GarageDollars==Cash);
        Stop(77,"лот без цены");
        PosadkaLot::Take Lot;Lot.Begin(B,{});
        assert(Lot.Family==(!Hall && !Free));
        assert(std::string_view(Lot.Say(0).Id)==(Lot.Family ? "m77_number":"m77_hush"));
    }
    M.WithOutput=false;
}
