// №41–48. Все решения через игровой ввод. В «Проверке звука» подаём
// только измерения Читырки, маршрут и скорость фургона считает игра.
case 41:
{
    using P=PosadkaDuet::Phase;
    const auto& V=M.Motel.Showcase;
    Park(PosadkaDuet::Road::DK);
    Key(K::E);
    Until([&]{return V.Now==P::Choose;});
    Key(K::One);
    Until([&]{return V.Now==P::Call;});
    Wait(32*Hz/10);
    Key(K::One);
    Until([&]{return V.Ready();});
    Key(K::E);
    assert(B.JointCall);
    break;
}
case 42:
{
    using P=PosadkaMothersYard::Phase;
    const auto& V=M.Motel.Visit;
    Park(PosadkaMothersYard::Road::Yard);
    Key(K::E);
    for (auto Fix:{P::Lift,P::Pin})
    {
        Until([&]{return V.Now==Fix;});
        Wait((Fix==P::Lift ? 15:21)*Hz/10);
        assert(V.Window());
        Key(K::E);
        assert(V.Hit && !V.Assist);
    }
    Until([&]{return V.Now==P::Choose;});
    assert(V.Done==2 && V.Joint);
    Key(K::One);
    Until([&]{return V.Ready();});
    Key(K::E);
    break;
}
case 43:
{
    using P=PosadkaWall::Phase;
    const auto& V=M.Motel.Dub;
    Park(PosadkaWall::Road::Yard);
    Key(K::E);
    for (auto Channel:{K::One,K::Two,K::Three})
    {
        Until([&]{return V.Now==P::Select;});
        Key(Channel);
        Wait((Channel==K::Three ? 31:21)*Hz/10);
        assert(V.Window());
        Key(K::E);
        assert(V.Hit && !V.Assist);
    }
    Until([&]{return V.Now==P::Choose;});
    assert(V.Mask==7);
    Key(K::One);
    Until([&]{return V.Ready();});
    Key(K::E);
    assert(!B.ShortCut);
    break;
}
case 44:
{
    using P=PosadkaLatch::Phase;
    const auto& V=M.Motel.Knock;
    Park(PosadkaLatch::Road::Yard);
    Key(K::E);
    Until([&]{return V.Now==P::Choose;});
    // Слушаем полную копию №43 до конца и повторяем условные два удара.
    Key(K::E);
    assert(V.Now==P::Replay && !V.Edited);
    Until([&]{return V.Now==P::Choose;});
    Key(K::One);
    Key(K::E);
    Wait(Hz/2);
    assert(V.Window());
    Key(K::E);
    assert(V.Called && !V.Assist);
    Until([&]{return V.Ready();});
    Key(K::E);
    break;
}
case 45:
{
    using P=PosadkaSpare::Phase;
    const auto& V=M.Motel.Change;
    Park(PosadkaSpare::Road::Yard);
    Key(K::E);
    Until([&]{return V.Now==P::Table;});
    Key(K::Two);
    Until([&]{return V.Now==P::Table;});
    assert(V.Item==2);
    Key(K::E);
    Until([&]{return V.Now==P::Offer;});
    Key(K::One);
    Wait(Hz);
    assert(V.Window());
    Key(K::E);
    Until([&]{return V.Now==P::Choose;});
    assert(V.Recorded() && !V.Assist);
    Key(K::One);
    Until([&]{return V.Ready();});
    Key(K::E);
    assert(B.CoinTake);
    break;
}
case 46:
{
    using P=PosadkaSiding::Phase;
    const auto& V=M.Siding;
    Park(PosadkaSiding::Road::Stop);
    Key(K::E);
    Until([&]{return V.Now==P::Choose;});
    assert(V.Trusted && !V.Edited && !V.Fight);
    Key(K::One);
    assert(V.Now==P::Play);
    Wait(2*Hz);
    assert(V.Now==P::Play && !V.Muted() && std::string_view(V.Who())=="ДЮША");
    Until([&]{return V.Ready();});
    Key(K::E);
    break;
}
case 47:
{
    namespace C=PosadkaConvoy;
    using L=C::Leg;
    using Cue=C::Cue;
    const auto& VanTrip=M.Convoy;
    const auto InitialDriver=M.Story.Lead;
    const double Origin=-C::Distance(C::Road::Ready,C::Mark(0.));
    double Metres=Origin,Speed=0.;
    const auto Move=[&](double Request,bool Pass)
    {
        // Продольное движение с теми же пределами, что в ConvoyMode.
        const double Next=Speed+std::clamp(Request-Speed,(Speed<0. ? -1.65:-3.2)/Hz,(Speed<0. ? 3.2:1.65)/Hz);
        Metres+=.5*(Speed+Next)/Hz;
        Speed=Next;
        const auto Axles=C::Place(std::max(0.,Metres));
        const double X=std::cos(Axles.Yaw),Y=std::sin(Axles.Yaw);
        const double Back=std::clamp(Metres/Origin,0.,1.);
        const double Wide=Pass ? 3.6*std::clamp((10.-std::abs(Metres-C::Road::Failure))/5.,0.,1.):0.;
        M.Auto.At={100.*(Axles.X+Back*(C::Road::Ready.X-Axles.X)-Wide*Y),
                   100.*(Axles.Y+Back*(C::Road::Ready.Y-Axles.Y)+Wide*X),100.*Axles.Z};
        M.Auto.Forward={X,Y};M.Auto.Speed={100.*X*Speed,100.*Y*Speed};
        M.Steady=std::abs(Speed)<.25;
    };
    const auto Follow=[&](L Section)
    {
        Until([&]{
            if (VanTrip.Phase!=Section && Speed<.001) return true;
            Move(VanTrip.Phase==Section ? std::clamp(VanTrip.Speed+.9*(VanTrip.At-Metres-10.),0.,11.):0.,false);
            return false;
        });
        assert(std::abs(VanTrip.At-Metres-10.)<1.5 && M.Steady);
    };
    const auto StopAt=[&](double Goal,double Limit)
    {
        Until([&]{
            const double Gap=Goal-Metres;
            if (std::abs(Gap)<=.004 && std::abs(Speed)<=.012) return true;
            const double Aim=std::min({Limit,std::sqrt(2.9*std::abs(Gap)),3.*std::abs(Gap)});
            Move(std::copysign(Aim,Gap),true);
            return false;
        });
        Move(0.,true);
        assert(M.Steady);
    };
    Move(0.,false);
    Key(K::E);
    assert(VanTrip.Playing==Cue::Start);
    Until([&]{return !VanTrip.Busy();});
    Follow(L::First);
    assert(VanTrip.Phase==L::Change && VanTrip.Called);
    Key(K::Tab);
    assert(M.Story.Lead!=InitialDriver && VanTrip.Playing==Cue::Swap);
    Until([&]{return !VanTrip.Busy();});
    Follow(L::Second);
    assert(VanTrip.Phase==L::Pass && VanTrip.Playing==Cue::Breakdown);
    Until([&]{return !VanTrip.Busy();});
    StopAt(C::Road::Failure+32.,8.);
    assert(VanTrip.Phase==L::Decide);
    Key(K::One);
    assert(VanTrip.Phase==L::Return);
    StopAt(C::Road::Failure-9.,3.5);
    Key(K::E);
    assert(VanTrip.Playing==Cue::Rescue);
    Until([&]{return !VanTrip.Busy();});
    StopAt(C::End(),9.);
    Until([&]{return VanTrip.Phase==L::Review && !VanTrip.Busy();});
    Key(K::E);
    assert(!M.ConvoyOrder.Active() && M.Story.Lead!=InitialDriver);
    break;
}
case 48:
{
    using P=PosadkaOpenAir::Phase;
    const auto& V=M.Motel.Concert;
    Park(PosadkaOpenAir::Venue);
    Key(K::E);
    Until([&]{return V.Now==P::Choose;});
    assert(V.Coin && !V.Tow && !V.Single);
    Key(K::One);
    Until([&]{return V.Now==P::Answer;});
    for (int I=0;I<3;++I)
    {
        Wait(I ? 2*Hz-1:Hz);
        assert(V.Window() && V.Hits==I);
        Key(K::E);
    }
    Until([&]{return V.Decision();});
    assert(V.Hits==3 && !V.Assist);
    Key(K::One);
    Until([&]{return V.Ready();});
    Key(K::E);
    assert(B.BothNamed);
    break;
}
