// Продолжаем тот же профиль, на котором игрок вышел из «Старлета».
// Положение стоянок, скорость и состояние погони задаёт стенд. Выбор,
// передача руля, работа с ремнём и помощь на показе идут через TickChapters.
void ThroughSpot(APosadkaMode& M,int Hz,int Path,int& Reloads,std::ofstream& Stops,const auto& Step,int StopPage)
{
    using Home=PosadkaHome::Phase;
    using Job=PosadkaDelivery::Phase;
    using Show=PosadkaSpot::Phase;
    const auto& B=M.Chapters.Book;
    const auto& Start=M.ReturnRide;
    const auto& H=M.Motel.Home;
    const auto& D=M.Delivery;
    const auto& S=M.Motel.Spot;
    const bool Tape=Path==0,Help=Path==1,Loan=Path==2;
    const auto Stop=[&](int Page,const char* Label)
    {
        APosadkaMode Cold;
        Cold.BeginChapters();
        const auto& Saved=Cold.Chapters.Book;
        assert(B.Page==Page && B.Encode()==Saved.Encode() && M.ChapterDisk==Cold.ChapterDisk);
        assert(Cold.ChapterWarning.IsEmpty() && !Cold.Motel.Active() && !Cold.Chapters.Open);
        assert(Saved.Relay32==B.Relay32 && Saved.FairKey==B.FairKey);
        assert(Cold.ReturnRide.Fired==Start.Fired && !Cold.ReturnRide.Turning && !Cold.ReturnRide.Stalled);
        assert(Cold.Delivery.Now==D.Now && Cold.Delivery.Plan==D.Plan && Cold.Delivery.Second==D.Second);
        assert(Cold.Delivery.Loose==D.Loose && !Cold.Delivery.WarnWhenSafe);
        assert(Cold.SpotOrder.Pick==M.SpotOrder.Pick && !Cold.Motel.Spot.Hits);
        assert(Cold.WarmOrder.Pick==M.WarmOrder.Pick && Cold.MarketOrder.Seen==M.MarketOrder.Seen);
        assert(Cold.MarketOrder.Pick==M.MarketOrder.Pick && Saved.ScaleMark==B.ScaleMark);
        assert(Cold.AppraisalOrder.Pick==M.AppraisalOrder.Pick && Cold.AppraisalOrder.Step==M.AppraisalOrder.Step);
        assert(Cold.ProofOrder==M.ProofOrder && Cold.DuetOrder==M.DuetOrder && Cold.LetterOrder==M.LetterOrder);
        assert(Saved.MaskedVoices==B.MaskedVoices && Saved.JointCall==B.JointCall);
        assert(Cold.WallOrder==M.WallOrder && Cold.LatchOrder==M.LatchOrder && Cold.SpareOrder==M.SpareOrder);
        assert(Cold.SidingOrder==M.SidingOrder && Cold.ConvoyOrder==M.ConvoyOrder);
        assert(Cold.ConcertOrder==M.ConcertOrder && Saved.BothNamed==B.BothNamed);
        assert(Cold.ContractOrder==M.ContractOrder && Cold.WindowOrder==M.WindowOrder);
        assert(Cold.StudioOrder==M.StudioOrder && Saved.Waiver==B.Waiver);
        assert(Saved.ShortCut==B.ShortCut && Saved.CoinTake==B.CoinTake);
        assert(Cold.AdvanceOrder==M.AdvanceOrder && Cold.YardOrder.Step==M.YardOrder.Step);
        assert(Cold.BusStopOrder==M.BusStopOrder);
        assert(Cold.CourtesyOrder==M.CourtesyOrder && Cold.BraceOrder==M.BraceOrder);
        assert(Cold.EightOrder==M.EightOrder && Cold.FundOrder==M.FundOrder);
        assert(Cold.SuiteOrder==M.SuiteOrder && Cold.CylinderOrder==M.CylinderOrder);
        assert(Cold.TourOrder==M.TourOrder && Cold.SoloOrder==M.SoloOrder);
        assert(Saved.SuiteKnock==B.SuiteKnock && Saved.FullReel==B.FullReel);
        assert(Saved.TicketStub==B.TicketStub && Saved.SharedMic==B.SharedMic);
        assert(Cold.CinemaOrder==M.CinemaOrder && Cold.HeirOrder==M.HeirOrder);
        assert(Cold.ScoreOrder==M.ScoreOrder && Cold.MeetOrder==M.MeetOrder && Cold.LeftOrder==M.LeftOrder);
        assert(Cold.AirliftOrder==M.AirliftOrder && Cold.MidnightOrder==M.MidnightOrder);
        assert(Cold.RelayOrder==M.RelayOrder && Cold.CargoOrder==M.CargoOrder && Cold.ApronOrder==M.ApronOrder);
        assert(Cold.BackwaterOrder==M.BackwaterOrder && Cold.PierOrder==M.PierOrder && Cold.SilenceOrder==M.SilenceOrder);
        assert(Cold.LotOrder==M.LotOrder && Cold.SpoolOrder==M.SpoolOrder && Cold.HaltOrder==M.HaltOrder);
        assert(Cold.ReelOrder==M.ReelOrder && Saved.LotTape==B.LotTape && Saved.RailMark==B.RailMark);
        assert(Saved.SteadyLift==B.SteadyLift && Saved.LetterIntact==B.LetterIntact && Saved.ExitOrder==B.ExitOrder);
        assert(Cold.LineOrder==M.LineOrder && Cold.GiftOrder==M.GiftOrder && Cold.WharfOrder==M.WharfOrder);
        assert(Cold.PriceOrder==M.PriceOrder && Saved.Road81==B.Road81 && Saved.GiftBeat==B.GiftBeat);
        assert(Saved.WharfSignal==B.WharfSignal && Saved.PortWitness==B.PortWitness);
        assert(Saved.PrivateWords==B.PrivateWords && Saved.KeyEcho==B.KeyEcho);
        assert(Saved.ShowNotice==B.ShowNotice && Saved.FlightStub==B.FlightStub && Saved.RadioMark==B.RadioMark);
        assert(Saved.LastCall==B.LastCall && Saved.TowStrap==B.TowStrap);
        assert(Saved.CinemaCopy==B.CinemaCopy && Saved.DoorMix==B.DoorMix);
        assert(Cold.EscapeOrder.Route==M.EscapeOrder.Route && Cold.EscapeOrder.Stars==M.EscapeOrder.Stars);
        assert(Cold.EscapeOrder.Swapped==M.EscapeOrder.Swapped);
        assert(Saved.ExitedFirst==B.ExitedFirst && Saved.ExchangeYard==B.ExchangeYard);
        assert(Saved.History().GarageDollars==B.History().GarageDollars);
        ++Reloads;
        Stops<<Path<<','<<Hz<<','<<Page<<','<<Label<<','<<(M.Story.Lead==Hero::Utyug ? "Утюг":"Царёв")<<','
             <<M.Car->At.X*.01<<','<<M.Car->At.Y*.01<<",,0,"<<M.ChapterDisk<<'\n';
    };
    const auto Park=[&](auto Point,double Shift=0.)
    {
        M.Car->At={100.*(Point.X+Shift),100.*Point.Y,0.};
        M.Steady=true;
        M.Auto.Speed={};
    };
    const auto Wait=[&](const auto& Ready)
    {
        for (int I=0;I<12*Hz && !Ready();++I) Step(K::None);
        assert(Ready());
    };
    const auto Together=[&](K L,K R)
    {
        const auto Lead=M.Story.Lead;
        const auto Disk=M.ChapterDisk;
        M.User.Key=L;M.User.Chord=R;
        // Кадр нельзя отдавать глобальному R или переключению героя.
        assert(M.TickChapters(1.f/Hz));
        M.User.Key=M.User.Chord=K::None;
        assert(M.Story.Lead==Lead && M.ChapterDisk==Disk && !M.Chapters.Open);
        assert(M.Car->Pilot->HasRole(Lead==Hero::Utyug));
    };
    assert(B.Page==34 && M.Story.Lead==Hero::Tsarev && B.FireLead()==Tape);
    assert((B.Relay32 && B.Extra(33))==!Help && !Start.Active());
    Park(Start.Target(B));
    Together(K::E,K::R);
    assert(!Start.Active());
    Step(K::E);
    assert(Start.Turning);
    Step(K::E);
    assert(Start.Stalled);
    Together(K::Tab,K::E);
    assert(Start.Stalled);
    if (Help) Step(K::Tab);
    else
    {
        Step(K::E);
        Wait([&]{return PosadkaHome::Lit(Start.T,PosadkaHome::Event::Start);});
        Together(K::E,K::R);
        assert(Start.Turning);
        Step(K::E);
    }
    assert(Start.Fired==(Help ? 2:1) && (M.Story.Lead==Hero::Utyug)==Help);
    Stop(34,Help ? "выручил Утюг":"запуск");
    Park(Start.Target(B));
    Step(K::E);
    assert(H.Now==Home::Arrival && H.Help==Help && H.Pair==!Help);
    Wait([&]{return H.Now==Home::Keys;});
    assert(H.Speaker()==PosadkaHome::Role::Tsarev);
    Wait([&]{return H.Now==Home::Plan;});
    Together(K::One,K::Two);
    assert(!H.Choice && H.Now==Home::Plan);
    Step(K::One);Step(K::E);
    assert(H.Now==Home::Miss);
    Step(K::One);
    assert(H.Rethink && M.HomeCues.empty() && H.Now==Home::Plan);
    Step(Tape ? K::Three:Help ? K::Two:K::One);
    Wait([&]{return H.Window();});
    const double T=H.T;
    Together(K::E,K::One);
    assert(H.Window() && H.T>T);
    Step(K::E);
    if (Tape)
    {
        assert(H.Now==Home::Match);
        Together(K::One,K::Two);
        assert(H.Now==Home::Match && !H.Wrong);
        Step(K::Two);
    }
    assert(H.Now==Home::Report);
    Wait([&]{return H.Confirm();});
    Together(K::One,K::E);
    assert(H.Confirm());
    Step(K::E);
    assert(B.Choice[34]==(Tape ? 3:Help ? 2:1) && B.OptionsNow().Count()==(Help ? 2:3));
    Stop(35,Tape ? "номер фургона":Help ? "соседка":"демка");

    Park(D.Target());
    if (Help)
    {
        Step(K::E);
        assert(!D.Active() && !M.ChapterRole());
        Step(K::Tab);
    }
    assert(M.Story.Lead==Hero::Tsarev);
    Together(K::E,K::R);
    Step(K::E);
    Together(K::Two,K::One);
    assert(D.Now==Job::Offer);
    if (Help) {Step(K::Three);assert(D.Now==Job::Offer);}
    Step(Tape ? K::One:Help ? K::Two:K::Three);
    assert(D.Plan==Path+1 && D.Now==Job::Strap);
    for (int Click=0;Click<2;++Click)
    {
        Wait([&]{return D.Lit();});
        const double Stamp=D.T;
        Together(K::Tab,K::E);
        Step(K::Tab);
        assert(D.T>Stamp+1.5/Hz && D.Clicks==Click && D.Lit());
        Step(K::E);
    }
    assert(D.Now==Job::Drive);
    Stop(35,"закреплено");
    if (!Tape) Step(K::Tab);
    // Тот же конечный вектор скорости. Плавное изменение и короткий рывок при розыске.
    M.Steady=false;
    M.Pursuit.Stars=2;
    Together(K::E,K::R);
    for (int I=1;I<=2*Hz;++I)
    {
        const double Peak=Help ? 12.:3.;
        M.Auto.Speed.Y=100.*std::min(3.,Peak*std::min(I,2*Hz-I)/Hz);
        Step(K::None);
    }
    assert(D.Loose==Help && D.WarnWhenSafe==Help);
    M.Steady=true;
    M.Pursuit.Stars=0;
    Step(K::None);
    if (Help)
    {
        Stop(35,"ремень ослаб");
        assert(!D.WarnWhenSafe && M.DeliveryCues.size()==1);
        Step(K::E);
        assert(D.Now==Job::Repair);
        Wait([&]{return D.Lit();});
        Step(K::E);
        assert(!D.Loose && D.Now==Job::Drive);
        Stop(35,"ремень затянут");
    }
    Park(D.Target());
    if (!Tape)
    {
        Step(K::E);
        assert(D.Now==Job::Drive && M.Story.Lead==Hero::Utyug);
        Step(K::Tab);
    }
    for (int Leg=0;Leg<1+int(Loan);++Leg)
    {
        Park(D.Target());
        Together(K::E,K::Tab);
        Step(K::E);
        Wait([&]{return D.Ready();});
        Together(K::E,K::R);
        assert(D.Ready());
        Step(K::E);
        if (!Leg && Loan)
        {
            assert(D.Second && D.Now==Job::Drive && D.Garage());
            Stop(35,"стойки Данка");
        }
    }
    assert(B.Page==36 && !D.Active() && B.Choice[35]==Path+1);
    Stop(36,Help ? "магазин":"гараж");

    Park(PosadkaSpot::Road::DK);
    Step(K::E);
    assert(!S.Active() && !M.ChapterRole());
    Together(K::Tab,K::E);
    Step(K::Tab);
    assert(M.Story.Lead==Hero::Utyug);
    Together(K::E,K::R);
    Step(K::E);
    assert(S.Now==Show::Opening && S.Kit==!Help && S.Loan==Loan);
    Wait([&]{return S.Now==Show::Choose;});
    Together(K::One,K::Two);
    assert(S.Now==Show::Choose && !M.SpotOrder.Active());
    Step(K::One);Step(K::E);
    assert(S.Now==Show::Miss);
    Step(K::One);
    assert(S.Now==Show::Choose && M.SpotCues.empty() && !M.SpotOrder.Active());
    const int Pick=Help ? 2:1;
    Step(Help ? K::Two:K::One);
    assert(S.Now==Show::Run && M.SpotOrder.Pick==Pick);
    Stop(36,Help ? "Читырка":"Бпанчик");
    Step(K::BackSpace);
    assert(!S.Active() && M.SpotOrder.Pick==Pick);
    Step(K::E);
    assert(S.Now==Show::Run && !S.Hits && !S.T);
    if (Loan)
    {
        Step(K::E);
        Together(K::Two,K::E);
        assert(S.Now==Show::Miss && !S.Assist);
        Step(K::Two);
        assert(S.Now==Show::Run && S.Assist);
    }
    for (int Hit=0;Hit<3;++Hit)
    {
        if (Loan && Hit==1) Wait([&]{return S.Hits==2;});
        else
        {
            Wait([&]{return S.Window();});
            const double Stamp=S.T;
            Together(K::E,K::R);
            assert(S.T>Stamp && S.Window());
            Step(K::E);
        }
        assert(S.Hits==Hit+1);
    }
    Wait([&]{return S.Now==Show::Last;});
    assert(std::string_view(S.Who())=="ЦАРЁВ");
    Wait([&]{return S.Ready();});
    Together(K::One,K::E);
    assert(S.Ready() && S.Pick==Pick);
    Step(K::E);
    assert(B.Page==37 && B.Choice[36]==Pick && M.Story.Lead==Hero::Utyug && !M.SpotOrder.Active());
    Stop(37,"к Касперу");
    if (StopPage>=40) ThroughWarm(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=43) ThroughLetter(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=46) ThroughLatch(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=49) ThroughOpenAir(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=52) ThroughStudio(M,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=55) ThroughAdvance(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=60) ThroughBank(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=64) ThroughHotel(M,Hz,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=69) ThroughCinema(M,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=74) ThroughAirfield(M,Path,StopPage,Step,Stop,Park,Wait,Together);
    if (StopPage>=81) ThroughSignal(M,Path,Step,Stop,Park,Wait,Together);
    if (StopPage>=85) ThroughWharf(M,Hz,Path,Step,Stop,Park,Together);
}
