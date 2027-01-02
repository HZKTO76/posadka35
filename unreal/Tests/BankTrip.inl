// Банк на том же профиле. В этой проверке стенд задаёт стоянки и отсутствие
// свидетелей во дворе. Дороги, препятствия и патрули отдельно в EscapeChase.
void ThroughBank(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                 const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    const bool Stay=Path!=1;
    const int YardNo=Stay ? 1:2;
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    if (!Path)
    {
        APosadkaMode Trial;
        Trial.bBankTrial=true;
        Trial.BeginChapters();
        assert(Trial.Chapters.Book.Encode()==B.Encode() && Trial.Story.Lead==Hero::Tsarev);
        assert(Trial.ChapterRole() && Trial.Car->Pilot->HasRole(false) && Trial.ChapterDisk.empty());
    }
    M.WithOutput=true;
    {
        using P=PosadkaCourtesy::Phase;
        const auto& V=M.Motel.Courtesy;
        Park(PosadkaCourtesy::Venue);
        assert(B.Page==55 && M.Story.Lead==Hero::Tsarev && B.FareCovered()==Stay);
        Step(K::E);
        Wait([&]{return V.Now==P::Switch;});
        Together(K::E,K::Tab);
        assert(V.Whole==Stay && V.Now==P::Switch);
        Step(K::Tab);
        assert(M.Story.Lead==Hero::Utyug && M.Auto.DriverSeat.Partner);
        Stop(55,"Утюг у сторожа");
        Wait([&]{return V.Now==P::Choose;});
        Together(K::One,K::Two);
        Step(Digit(YardNo));
        if (Stay)
        {
            if (Path==2)
            {
                Step(K::E);
                assert(V.Now==P::Slip && V.Misses==1);
                Wait([&]{return V.Now==P::Grip;});
                Stop(55,"повтор захвата");
            }
            Wait([&]{return V.Focus();});
            Step(K::E);
            assert(V.Now==P::Help);
        }
        Wait([&]{return V.Ready();});
        Together(K::R,K::E);
        Step(K::E);
        assert(B.GuardStatement()==Stay && !M.CourtesyOrder.Active());
        Stop(56,Stay ? "свидетель у перил":"мимо сторожа");
    }
    bool Lost=false;
    {
        using P=PosadkaBrace::Phase;
        const auto& V=M.Motel.Brace;
        Park(PosadkaBrace::Venue);
        assert(M.Story.Lead==Hero::Utyug);
        Step(K::E);
        Wait([&]{return V.Now==P::Ready;});
        Together(K::Tab,K::E);
        Step(K::E);
        if (!Path) Wait([&]{return V.Focus();});
        Step(K::E);
        Lost=Path && !B.First(36);
        assert(V.Pick==(Path ? 2:1) && V.Lost()==Lost && V.GuardHelp==Stay);
        if (Lost)
        {
            Wait([&]{return V.Now==P::Lift;});
            M.User.HoldingE=true;
            Wait([&]{return V.Detent()==2;});
            Stop(56,"створка наполовину");
            Wait([&]{return V.Now==P::Choose;});
            M.User.HoldingE=false;
        }
        else Wait([&]{return V.Now==P::Choose;});
        Together(K::One,K::Two);
        Step(Digit(YardNo));
        Wait([&]{return V.Now==P::Next;});
        Stop(56,Lost ? "без сумки":"сумки на месте");
        Step(K::E);
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.ExitedFirst==YardNo && B.First(56)==!Path);
        Stop(57,Stay ? "кассир вышла первой":"сначала старик");
    }
    {
        using P=PosadkaEight::Phase;
        const auto& V=M.Motel.Eight;
        Park(PosadkaEight::Venue);
        Together(K::Tab,K::E);Step(K::Tab);
        assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
        Step(K::E);
        Wait([&]{return V.Now==P::Ready;});
        Step(K::E);
        for (int J=0;J<8;++J)
        {
            if (Path==2 && J==4)
            {
                Wait([&]{return V.Now==P::Count && V.Bar==1;});
                Step(K::E);
                Wait([&]{return V.Now==P::Ready;});
                assert(V.Total()==4 && V.Misses==1);
                Stop(57,"первая четвёрка сохранена");
                Step(K::E);
            }
            Wait([&]{return V.Focus() && V.T>=V.Centre();});
            assert(V.Total()==J && !M.VoiceTail.End);
            Step(K::E);
        }
        Wait([&]{return V.Now==P::Choose;});
        assert(V.Total()==8 && V.Misses==(Path==2));
        Together(K::One,K::Tab);Step(Digit(YardNo));
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.First(57)==Stay);
        Stop(58,Stay ? "Антон в машине":"Антон остался");
    }
    {
        namespace X=PosadkaEscape;
        const auto& V=M.EscapeRun;
        const auto& O=M.EscapeOrder;
        Park(X::Road::Start);
        Together(K::E,K::Tab);Step(K::E);
        assert(V.Live && M.Pursuit.Stars==3 && O.LocksGarage(true) && !O.LocksGarage(false));
        Together(K::One,K::Two);
        if (YardNo==2) Step(K::Two);
        assert(O.Route==YardNo);
        Stop(58,"путь к укрытию");
        Wait([&]{return !V.Speaking();});
        const PosadkaPursuit::Flow Roads{};
        const auto Yard=X::Road::Yard(YardNo);
        Park(Yard);
        const auto Drive=[&]()
        {
            M.Pursuit.Advance(1./Hz,Roads,{Yard.X,Yard.Y,0.,0.,0.},nullptr,false,0.);
            Step(K::None);
        };
        for (int F=0;F<6*Hz;++F) Drive();
        assert(X::Hidden(M.Pursuit.Stars,M.Pursuit.InSight,M.Pursuit.Lost));
        Together(K::Tab,K::E);Step(K::Tab);
        assert(O.Swapped && M.Story.Lead==Hero::Utyug);
        Stop(58,"Утюг за рулём во дворе");
        for (int F=0;F<40*Hz && M.Pursuit.Stars;++F) Drive();
        assert(!M.Pursuit.Stars && !O.Stars);
        Park(X::Road::Finish);
        Wait([&]{return V.Arrived && !V.Speaking();});
        Step(K::E);
        assert(B.ExchangeYard==YardNo && !O.Active());
        Stop(59,"отрыв");
    }
    {
        namespace X=PosadkaFund;
        using P=X::Phase;
        const auto& V=M.Motel.Pool;
        const auto& O=M.FundOrder;
        const auto& S=M.FundSignal;
        const int Plan=Path+1;
        Park(X::Venue);
        Together(K::Tab,K::E);Step(K::Tab);
        assert(M.Story.Lead==Hero::Tsarev);
        Step(K::E);
        Wait([&]{return V.Now==P::Bench;});
        Step(Digit(YardNo));Step(K::E);
        Wait([&]{return V.Now==P::Bench;});
        Stop(59,"первая сверка");
        Step(K::E);
        Wait([&]{return V.Now==P::Choose;});
        assert(V.Seen==3 && V.Yard==YardNo);
        Together(K::One,K::Two);
        if (Plan==3)
        {
            Step(K::Three);
            assert(O.Trip && !V.Active());
            Step(K::Tab);Park(X::Stadium);
            Step(K::E);
            for (int J=0;J<3;++J)
            {
                assert(S.Live && O.Signals==J);
                Wait([&]{return S.OnBeat(J);});
                Step(Digit(X::Signal::Button(J)));
                Stop(59,J==0 ? "первый гудок":J==1 ? "второй гудок":"ответ стадиона");
            }
            assert(O.Rally && !O.Trip);
            Park(X::Venue);Step(K::Tab);Step(K::E);
            assert(V.Now==P::Choose && V.Rally);
        }
        else
        {
            Step(Digit(3-Plan));
            Wait([&]{return V.Now==P::Review;});
            Wait([&]{return M.VoiceTail.Held>0.;});
            Step(K::One);
            assert(V.Reconsider && V.Now==P::Review && O.Pick==3-Plan);
            Stop(59,"дослушать и пересчитать");
            Wait([&]{return V.Now==P::Choose;});
            assert(!O.Pick);
        }
        const int Cash=(Plan==1 ? 2100000:Plan==2 ? 1500000:1950000)-(Stay ? 0:150000)-(Lost ? 50000:0);
        assert(V.Amount(Plan)==Cash);
        Step(Digit(Plan));
        Wait([&]{return V.Now==P::Review;});
        Wait([&]{return V.Ready();});
        Together(K::E,K::R);Step(K::E);
        assert(B.Choice[59]==Plan && B.History().GarageDollars==Cash && !O.Active());
        assert(M.Story.Lead==Hero::Tsarev);
        Stop(60,std::to_string(Cash).c_str());
    }
    M.WithOutput=false;
}
