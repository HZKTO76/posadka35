// Продолжение того же профиля от кофейни. Только состояние машины и место
// остановки задаёт стенд. Журнал, актёры, QTE и нажатия ведёт игровой режим.
void ThroughWarm(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                 const auto& Park,const auto& Wait,const auto& Together)
{
    using Warm=PosadkaWarm::Phase;
    using Market=PosadkaMarket::Phase;
    using Shop=PosadkaAppraisal::Phase;
    const auto& B=M.Chapters.Book;
    const auto& V=M.Motel.Warm;
    const auto& S=M.Motel.Market;
    const auto& A=M.Motel.Appraisal;
    const bool Tea=Path==0,Refund=Path==1,Team=Path==2;
    const int Pick=Path+1;
    const K Select=Tea ? K::One:Refund ? K::Two:K::Three;
    const auto Window=[&](const auto& State)
    {
        Wait([&]{return State.Window();});
        const double Before=State.T;
        Together(K::E,K::R);
        assert(State.Window() && State.T>Before);
        Step(K::E);
    };
    assert(B.Page==37 && B.Choice[36]==(Refund ? 2:1));
    Park(PosadkaWarm::Road::Bay);
    Step(K::E);
    assert(!V.Active() && M.Story.Lead==Hero::Utyug);
    Together(K::E,K::Tab);
    Step(K::Tab);
    Together(K::R,K::E);
    Step(K::E);
    assert(V.Now==Warm::Arrival && V.Poster==(Refund ? 2:1));
    Wait([&]{return V.Now==Warm::Debt;});
    assert(V.KasperSpeaks() && V.Past==B.Choice[2]);
    Wait([&]{return V.Now==Warm::Choose;});
    Together(K::One,K::Two);
    Together(K::Three,K::E);
    assert(V.Now==Warm::Choose && !M.WarmOrder.Active());
    if (Team)
    {
        assert(V.CanJoin());
        Step(K::E);
        assert(V.Now==Warm::Greeting);
        Wait([&]{return V.Now==Warm::Ponder;});
        Wait([&]{return V.Now==Warm::Call;});
        assert(V.Filming() && !V.Draft && !M.WarmOrder.Active());
        Wait([&]{return V.Now==Warm::Edit;});
        Together(K::One,K::Three);
        assert(!V.Draft && V.Now==Warm::Edit);
        Step(K::Three);
        Wait([&]{return V.Now==Warm::Watch;});
        assert(V.Draft==3 && !M.WarmOrder.Active());
        Stop(37,"просмотр до решения");
        Wait([&]{return V.Now==Warm::Wait;});
    }
    else
    {
        if (Refund)
        {
            assert(!V.CanJoin());
            Step(K::Three);
            assert(!V.Pick && V.Now==Warm::Choose);
        }
        Step(Select);
    }
    assert(M.WarmOrder.Pick==Pick && V.Pick==Pick);
    Stop(37,Tea ? "чай":Refund ? "отмена":"запись");
    Step(K::BackSpace);
    assert(!V.Active());
    Step(K::E);
    assert(V.Now==Warm::Wait && V.T==0. && !V.Hits);
    Step(K::E);
    Together(K::One,K::Two);
    assert(V.Now==Warm::Miss);
    Step(Tea ? K::Two:K::E);
    assert(V.Assist==Tea);
    for (int I=0;I<(Team ? 2:1);++I) Window(V);
    assert(V.Now==Warm::Reply && V.KasperSpeaks());
    Wait([&]{return V.Ready();});
    assert((std::string_view(V.Line()).find("чай")!=std::string_view::npos)==Tea);
    Together(K::E,K::One);
    Step(K::E);
    assert(B.Page==38 && B.Choice[37]==Pick && !M.WarmOrder.Active());
    Stop(38,"за рисунком");
    Park(PosadkaMarket::Road::Bay);
    if (!Refund) Step(K::Tab);
    Together(K::E,K::R);
    Step(K::E);
    assert(S.Now==Market::Arrival && S.Clue==Pick && S.Partner==!Refund);
    Wait([&]{return S.Now==Market::Search;});
    Together(K::One,K::Three);
    assert(!S.Focus && !S.Seen);
    if (Team)
    {
        Step(K::One);
        Wait([&]{return S.Inspected();});
        Stop(38,"рыба");
        Step(K::BackSpace);
        // Продолжить другим героем со вторым способом поиска.
        Step(K::Tab);Step(K::E);
        assert(S.Now==Market::Search && S.Seen==1 && !S.Partner);
        Step(K::Three);
        Wait([&]{return S.Inspected();});
        assert(S.Seen==5);
    }
    Step(K::Two);
    assert(S.Focus==2);
    Wait([&]{return S.CanReplaySign();});
    const auto Seen=S.Seen;
    const auto Sounds=M.MarketCues.size();
    Together(K::E,K::Two);
    assert(!S.ReplaySign && S.Now==Market::Inspect);
    Step(K::Two);
    assert(S.ReplaySign && S.Inspected() && S.Seen==Seen && M.MarketCues.size()==Sounds+1);
    Step(K::E);
    assert(S.Now==Market::Choose && S.Trio()==Team);
    Together(K::One,K::Two);
    Step(Select);
    assert(S.Now==Market::Buzzer && M.MarketOrder.Pick==Pick);
    Stop(38,Tea ? "до закрытия":Refund ? "копия":"джингл");
    Step(K::E);Step(K::One);
    assert(S.Now==Market::Choose && M.MarketCues.empty());
    Step(Select);
    Window(S);
    Wait([&]{return S.Now==Market::Request;});
    assert(S.Speaker()==PosadkaMarket::Voice::Utug);
    Wait([&]{return S.Ready();});
    Together(K::E,K::One);
    Step(K::E);
    assert(B.Page==39 && B.Choice[38]==Pick && !M.MarketOrder.Active());
    Stop(39,"у лавки");
    if (M.Story.Lead==Hero::Utyug)
    {
        Step(K::E);assert(!A.Active());
        Step(K::Tab);
    }
    Park(PosadkaAppraisal::Road::Bay);
    Together(K::E,K::R);
    Step(K::E);
    assert(A.Now==Shop::Shop && A.Tea==Tea && A.Refund==Refund && A.Offer==Pick);
    Wait([&]{return A.Now==Shop::Weigh;});
    if (Refund)
    {
        Step(K::E);
        assert(A.Now==Shop::Miss);
        Step(K::Two);
        assert(A.Assist);
    }
    Window(A);
    assert(A.Now==Shop::Check && M.AppraisalOrder.Step==1);
    Stop(39,"под чашей");
    Together(K::One,K::Two);
    assert(A.Now==Shop::Check && A.Step==1);
    if (!Refund)
    {
        Step(K::One);
        for (int I=0;I<2*Hz;++I) Step(K::None);
        assert(A.Now==Shop::Stamp && M.AppraisalOrder.Step==1);
        Step(K::BackSpace);Step(K::E);
        assert(A.Now==Shop::Check && !B.ScaleMark);
        Step(K::One);
    }
    else Step(K::Two);
    Wait([&]{return A.Now==Shop::Choose;});
    assert(A.Step==(Refund ? 3:2));
    Stop(39,Refund ? "без оттиска":"оттиск");
    Together(K::Two,K::Three);
    if (!Tea)
    {
        Step(K::Three);
        assert(A.Now==Shop::Choose && !A.Pick);
    }
    Step(Tea ? K::Three:Refund ? K::Two:K::One);
    assert(A.Now==Shop::Answer && M.AppraisalOrder.Pick==4-Pick);
    Step(K::BackSpace);Step(K::E);
    assert(A.Now==Shop::Answer && !A.T && !A.Support());
    Wait([&]{return A.Now==Shop::Reply;});
    assert((A.Speaker()==PosadkaAppraisal::Voice::Kasper)==Tea);
    assert((M.AppraisalCues.back()==PosadkaAppraisal::Event::Reply)==Tea);
    Stop(39,Tea ? "звонок Касперу":Refund ? "за другом":"хозяйка");
    Wait([&]{return A.Ready();});
    Together(K::One,K::E);
    Step(K::E);
    assert(B.Page==40 && B.Choice[39]==4-Pick && B.ScaleMark==!Refund);
    assert(!M.AppraisalOrder.Active() && M.Story.Lead==Hero::Tsarev && !M.ChapterRole());
    assert(B.OptionsNow().Count()==(Team ? 3:2));
    Step(K::Tab);
    assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
    Stop(40,"к вокзалу");
}
