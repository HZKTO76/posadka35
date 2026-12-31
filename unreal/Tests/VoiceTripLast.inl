// Банк, отель и концерт. Решения от 56 до 63 подтверждаем только игровым вводом.
case 56:
{
    using P=PosadkaBrace::Phase;
    const auto& V=M.Motel.Brace;
    Park(PosadkaBrace::Venue);Key(K::E);
    Until([&](){return V.Now==P::Ready;});
    Key(K::E);Wait(Hz);
    assert(V.Focus());Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    assert(V.Pick==1 && !V.Lost());
    Key(K::One);
    Until([&](){return V.Now==P::Next;});
    Key(K::E);
    Until([&](){return V.Ready();});
    Key(K::E);assert(B.ExitedFirst==1);
    break;
}
case 57:
{
    using P=PosadkaEight::Phase;
    const auto& V=M.Motel.Eight;
    Park(PosadkaEight::Venue);Key(K::E);
    Until([&](){return V.Now==P::Ready;});
    Key(K::E);
    for (int Tap=0;Tap<8;++Tap)
    {
        Until([&](){return V.Focus() && V.T>=V.Centre();});
        assert(V.Total()==Tap);Key(K::E);
    }
    Until([&](){return V.Now==P::Choose;});
    assert(!V.Misses && V.Total()==8);
    Key(K::One);
    Until([&](){return V.Ready();});
    Key(K::E);
    break;
}
case 58:
{
    namespace X=PosadkaEscape;
    const auto& V=M.EscapeRun;
    const auto& O=M.EscapeOrder;
    Park(X::Road::Start);Key(K::E);
    assert(V.Live && M.Pursuit.Stars==3);
    Until([&](){return !V.Speaking();});
    // Пустая дорожная сеть задаёт отрыв. Звёзды снимает сам Chase,
    // в режиме игры передачу руля разрешает только остановка во дворе.
    const PosadkaPursuit::Flow Roads{};
    const auto Yard=X::Road::Yard(1);
    Park(Yard);
    const auto Drive=[&]()
    {
        M.Pursuit.Advance(1./Hz,Roads,{Yard.X,Yard.Y,0.,0.,0.},nullptr,false,0.);
        Key(K::None);
    };
    for (int F=0;F<6*Hz;++F) Drive();
    assert(X::Hidden(M.Pursuit.Stars,M.Pursuit.InSight,M.Pursuit.Lost));
    Key(K::Tab);
    assert(O.Swapped && M.Story.Lead==Hero::Utyug);
    for (int F=0;F<40*Hz && M.Pursuit.Stars;++F) Drive();
    assert(!M.Pursuit.Stars);
    Park(X::Road::Finish);
    Until([&](){return V.Arrived && !V.Speaking();});
    Key(K::E);assert(B.ExchangeYard==1);
    break;
}
case 59:
{
    using P=PosadkaFund::Phase;
    const auto& V=M.Motel.Pool;
    Park(PosadkaFund::Venue);Key(K::E);
    Until([&](){return V.Now==P::Bench;});
    Key(K::One);Key(K::E);
    Until([&](){return V.Now==P::Bench && V.Seen==1;});
    Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    assert(V.Seen==3);
    Key(K::One);
    Until([&](){return V.Ready();});
    Key(K::E);
    break;
}
case 60:
{
    using P=PosadkaSuite::Phase;
    const auto& V=M.Motel.Suite;
    Park(PosadkaSuite::Venue);Key(K::E);
    Until([&](){return V.Now==P::Desk;});
    for (int Card=0;Card<2;++Card)
    {
        Key(V.Utug ? K::Two:K::One);
        Until([&](){return V.Now==(Card ? P::Choose:P::Desk);});
    }
    Key(K::One);
    Until([&](){return V.Now==P::Signal;});
    Key(K::E);Wait(4*Hz/5-1);assert(V.OnBeat());Key(K::E);
    Until([&](){return V.Ready();});
    Key(K::E);assert(B.SuiteKnock);
    break;
}
case 61:
{
    namespace X=PosadkaCylinder;
    const auto& V=M.CylinderRun;
    Park(X::Home);Key(K::E);
    Until([&](){return V.Desk && V.Left==0. && V.Playing==X::Event::Song;});
    // Два круга по оси маршрута со скоростью 36 км/ч. Второй на прокатной машине.
    for (K CarKey:{K::One,K::Two})
    {
        Key(CarKey);assert(V.Running());
        M.Steady=false;M.Car->Forward={1.,0.};M.Car->Speed={1000.,0.};
        const int End=int(std::ceil(X::Arc().back()*Hz/10.));
        for (int F=1;F<=End;++F)
        {
            const auto P=X::Along(10.*F/Hz);
            M.Car->At={P.X*100.,P.Y*100.};
            Key(V.Framed() ? K::E:K::None);
        }
        assert(V.Good==7 && V.Finish());
        M.Car->Speed={};M.Steady=true;Key(K::E);
        Until([&](){return V.Desk && !V.Running() && V.Left==0.;});
    }
    Key(K::Three);assert(V.Compare);Key(K::One);
    Until([&](){return V.Shot==1 && V.Left==0.;});
    Key(K::E);assert(B.FullReel && M.Car==&M.Auto);
    break;
}
case 62:
{
    using P=PosadkaTour::Phase;
    const auto& V=M.Motel.Tour;
    Park(PosadkaSuite::Venue);Key(K::E);
    Until([&](){return V.Now==P::Desk;});
    for (K Clue:{K::One,K::Two})
    {
        Key(Clue);
        Until([&](){return V.Now==P::Desk;});
    }
    Key(K::E);Key(K::Two);
    Until([&](){return V.Now==P::Decide;});
    Key(K::One);
    Until([&](){return V.Now==P::Stamp;});
    Wait(9*Hz/10-1);Key(K::E);assert(V.Hit);
    Until([&](){return V.Ready();});
    Key(K::E);assert(B.TicketStub);
    break;
}
case 63:
{
    using P=PosadkaSolo::Phase;
    const auto& V=M.Motel.Solo;
    Park(PosadkaSolo::Venue);Key(K::E);
    Until([&](){return V.Now==P::Choose;});
    Key(K::One);
    Until([&](){return V.Now==P::Live;});
    for (int I=0;I<3;++I)
    {
        Wait(I ? 24*Hz/10-1:9*Hz/10-1);
        Key(I==1 ? K::Tab:K::E);
        assert(V.Hits==I+1 && M.Story.Lead==Hero::Tsarev);
    }
    Until([&](){return V.Ready();});
    Key(K::E);assert(B.SharedMic);
    break;
}
