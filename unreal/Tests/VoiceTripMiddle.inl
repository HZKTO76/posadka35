case 49:
{
    using P=PosadkaContract::Phase;
    const auto& V=M.Motel.Contract;
    Park(PosadkaContract::Venue);
    Key(K::E);
    Until([&](){return V.Now==P::Desk;});
    Key(K::One);
    Until([&](){return V.Now==P::Desk && V.Seen==1;});
    Key(K::Two);
    Until([&](){return V.Now==P::Desk && V.Papers();});
    Key(K::E);
    Until([&](){return V.Window();});
    Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    assert(V.Stamped);
    Key(K::One);
    Until([&](){return V.Ready();});
    Key(K::E);
    assert(B.Waiver && B.First(49) && M.ContractCues.empty());
    break;
}
case 50:
{
    using P=PosadkaWindow::Phase;
    const auto& V=M.Motel.Window;
    Park(PosadkaWindow::Venue);
    Key(K::E);
    Until([&](){return V.Now==P::Scan;});
    assert(V.Stamped && V.TicketNo()==14);
    while (V.Row!=V.Target())
    {
        Key(V.Row>V.Target() ? K::One:K::Two);
        Until([&](){return !V.Moving();});
    }
    Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    assert(V.Checked && !V.Assisted);
    Key(K::One);
    Until([&](){return V.Ready();});
    Key(K::E);
    assert(B.First(50) && M.WindowCues.empty());
    break;
}
case 51:
{
    using P=PosadkaStudio::Phase;
    const auto& V=M.Motel.Studio;
    Park(PosadkaStudio::Venue);
    Key(K::E);
    Until([&](){return V.Now==P::Desk;});
    Key(K::E);
    Until([&](){return V.Now==P::Desk && V.Heard==V.Bit();});
    // Tab за пультом меняет дорожку, водитель остаётся прежним.
    Key(K::Tab);
    assert(V.Friend && M.Story.Lead==Hero::Tsarev);
    Key(K::E);
    Until([&](){return V.Now==P::Desk && V.Heard==3;});
    Key(K::One);
    Wait(2*Hz);
    assert(V.InRange(V.T));
    Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    assert(V.Mixed && !V.Assisted);
    Key(K::One);
    Until([&](){return V.Ready();});
    Key(K::E);
    assert(B.First(51) && M.StudioCues.empty());
    break;
}
case 52:
{
    using P=PosadkaAdvance::Phase;
    const auto& V=M.Motel.Fund;
    Park(PosadkaAdvance::Venue);
    Key(K::E);
    Until([&](){return V.Now==P::Bench;});
    Key(K::E);
    Until([&](){return V.Now==P::Bench && V.Seen==1;});
    Key(K::E);
    Until([&](){return V.Now==P::Choose && V.Seen==3;});
    Key(K::One);
    Until([&](){return V.Ready();});
    Key(K::E);
    assert(B.First(52) && M.AdvanceCues.empty());
    break;
}
case 53:
{
    namespace Y=PosadkaBankYard;
    namespace Road=Y::Road;
    const auto& V=M.BankYard;
    const auto Listen=[&](Y::Event Cue)
    {
        assert(V.Playing==Cue && !M.YardRadio.empty() && M.YardRadio.back()==Cue);
        Until([&](){return V.Playing!=Cue;});
    };
    Park(Road::Start);
    Key(K::E);
    Listen(Y::Event::Start);
    Listen(Y::Event::MissingSub);
    Park(Road::Fork);
    Key(K::None);
    Listen(Y::Event::Fork);
    Key(K::One);
    Listen(Y::Event::Raise);
    assert(M.YardOrder.Lift());

    // Машина проходит створ целиком на 10,8 км/ч, по одному шагу за кадр.
    M.Auto.Forward={std::cos(Road::RepairYaw),std::sin(Road::RepairYaw)};
    M.Auto.Speed={300.*M.Auto.Forward.X,300.*M.Auto.Forward.Y};
    M.Steady=false;
    for (int I=-2*Hz;I<=2*Hz;++I)
    {
        Park(Y::Offset(Road::Repair,Road::RepairYaw,3.*I/Hz));
        Key(K::None);
        if (!I) assert(V.Gate.Entered && M.YardOrder.Lift());
    }
    assert(M.YardOrder.Result()==1 && !M.YardOrder.Lift());
    Listen(Y::Event::Pass);
    M.Auto.Speed={};
    M.Steady=true;
    Park(Road::Finish);
    Key(K::E);
    Listen(Y::Event::Arrive);
    Key(K::E);
    assert(B.First(53) && M.YardRadio.empty() && !M.YardOrder.Active());
    break;
}
case 54:
{
    using P=PosadkaBusStop::Phase;
    const auto& V=M.Motel.BusStop;
    Park(PosadkaBusStop::Venue);
    Key(K::E);
    Until([&](){return V.Now==P::Observe;});
    assert(V.Seal && !V.Detour && V.Third());
    Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    Key(K::One);
    Until([&](){return V.Ready();});
    assert(!V.Paid() && V.Departure()==8.);
    Key(K::E);
    assert(B.First(54) && M.BusStopCues.empty());
    break;
}
case 55:
{
    using P=PosadkaCourtesy::Phase;
    const auto& V=M.Motel.Courtesy;
    Park(PosadkaCourtesy::Venue);
    Key(K::E);
    Until([&](){return V.Now==P::Switch;});
    assert(M.Story.Lead==Hero::Tsarev && !M.Auto.DriverSeat.Partner && !V.Whole);
    Key(K::Tab);
    assert(M.Story.Lead==Hero::Utyug && M.Auto.DriverSeat.Partner && V.Now==P::Listen);
    Until([&](){return V.Now==P::Choose;});
    Key(K::One);
    Until([&](){return V.Focus();});
    Key(K::E);
    assert(V.Now==P::Help);
    Until([&](){return V.Ready();});
    Key(K::E);
    assert(B.First(55) && M.CourtesyCues.empty() && M.ChapterRole());
    break;
}
