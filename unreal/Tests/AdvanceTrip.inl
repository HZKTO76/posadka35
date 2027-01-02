// Один журнал от кофейни. Оператор задаёт стоянки и движение через створ.
// Состав эфира, звонок Каспера и доступ к документам определяют прежние выборы.
void ThroughAdvance(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                    const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    const int Pick=Path==0 ? 3:Path;
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    const bool Around=Path!=1;
    M.WithOutput=true;
    {
        using P=PosadkaAdvance::Phase;
        const auto& V=M.Motel.Fund;
        Park(PosadkaAdvance::Venue);
        Together(K::Tab,K::E);
        if (Path==1) Step(K::Tab);
        assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
        Step(K::E);
        Wait([&]{return V.Now==P::Bench;});
        if (Pick==2) Step(K::Tab);
        Step(K::E);Wait([&]{return V.Now==P::Bench;});
        assert(V.Seen==(Pick==2 ? 2:1));
        Stop(52,Pick==2 ? "отцовские ключи":"сабвуфер");
        Step(K::E);Wait([&]{return V.Now==P::Choose;});
        Together(K::One,K::Two);
        if (Pick==3)
        {
            Step(K::Two);Wait([&]{return V.Now==P::Review;});
            Wait([&]{return M.VoiceTail.Held>0.;});
            Step(K::One);
            assert(V.Reconsider && V.Now==P::Review && M.AdvanceOrder.Pick==2);
            Stop(52,"передумал во время реплики");
            Wait([&]{return V.Now==P::Choose;});
            assert(!M.AdvanceOrder.Pick);
            Step(K::Three);
            const int Wrong=V.Need()==1 ? 2:1;
            Step(Digit(Wrong));Step(K::E);
            Wait([&]{return V.Now==P::Trial && M.VoiceTail.Held>0.;});
            Step(Digit(V.Need()));
            assert(V.NextGain==V.Need() && V.Gain==Wrong && M.AdvanceOrder.Gain==Wrong);
            Stop(52,"вторая проба в очереди");
            Wait([&]{return V.Now==P::Tune;});
            assert(M.AdvanceOrder.Gain==V.Need() && !V.Tuned && !V.NextGain);
            Step(K::BackSpace);Together(K::Tab,K::BackSpace);
            Stop(52,"вход сохранён");
            Step(K::E);assert(V.Now==P::Tune && V.Gain==V.Need());
            Step(K::E);Wait([&]{return V.Now==P::Live;});
            assert(V.Tuned);
        }
        else
        {
            Step(K::Three);assert(V.Now==P::Choose);
            Step(Digit(Pick));
            Wait([&]{return V.Now==P::Review;});
        }
        Wait([&]{return V.Ready();});
        Together(K::E,K::One);
        Stop(52,Pick==3 ? "эфир":Pick==1 ? "продажа":"залог");
        Step(K::E);
        assert(B.Page==53 && B.Choice[52]==Pick && !M.AdvanceOrder.Active());
    }
    {
        namespace Y=PosadkaBankYard;
        namespace Road=Y::Road;
        using Y::Event;
        const auto& V=M.BankYard;
        const auto Listen=[&](Event Cue)
        {
            assert(V.Playing==Cue && !M.YardRadio.empty() && M.YardRadio.back()==Cue);
            Wait([&]{return V.Playing!=Cue;});
        };
        Park(Road::Start);
        Together(K::Tab,K::E);Step(K::Tab);Step(K::E);
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
        Listen(Event::Start);
        Listen(Pick==1 ? Event::MissingSub:Pick==2 ? Event::MissingKit:Event::Live);
        Stop(53,"Утюг за рулём");
        Park(Road::Fork);Step(K::None);
        Together(K::One,K::Two);
        // Два изменения маршрута до конца вопроса. В эфире нужен один ответ.
        Step(Around ? K::One:K::Two);
        assert(M.YardOrder.Lift()==Around && V.Playing==Event::Fork);
        Wait([&]{return M.VoiceTail.Held>0.;});
        Step(Around ? K::Two:K::One);
        assert(M.YardOrder.Lift()!=Around && V.Playing==Event::Fork);
        assert(V.Reply==(Around ? Event::Bypass:Event::Raise));
        Listen(Event::Fork);
        Listen(Around ? Event::Bypass:Event::Raise);
        assert(!V.Speaking() && !M.VoiceTail.End);
        Stop(53,Around ? "объезд":"подъём кузова");
        const auto Gate=Around ? Road::Detour:Road::Repair;
        const double Angle=Around ? Road::DetourYaw:Road::RepairYaw;
        M.Auto.Forward={std::cos(Angle),std::sin(Angle)};
        M.Auto.Speed={300.*M.Auto.Forward.X,300.*M.Auto.Forward.Y};
        M.Steady=false;
        for (int I=-2*Hz;I<=2*Hz;++I)
        {
            const auto At=Y::Offset(Gate,Angle,3.*I/Hz);
            M.Car->At={100.*At.X,100.*At.Y,0.};
            if (I) Step(K::None);
            else {Together(K::One,K::Two);assert(V.Gate.Entered && std::abs(V.Gate.Last)<1.e-6);}
        }
        assert(M.YardOrder.Result()==(Around ? 2:1) && !M.YardOrder.Lift());
        Listen(!Around ? Event::Pass:B.Extra(37) ? Event::Call:Event::NoCall);
        Park(Road::Finish);Step(K::E);Listen(Event::Arrive);
        Together(K::E,K::BackSpace);Step(K::E);
        assert(B.Page==54 && B.Choice[53]==(Around ? 2:1) && !M.YardOrder.Active());
        Stop(54,B.BusCall() ? "сообщение Каспера":"осмотр у банка");
    }
    {
        using P=PosadkaBusStop::Phase;
        const auto& V=M.Motel.BusStop;
        Park(PosadkaBusStop::Venue);
        Step(K::Tab);Step(K::E);
        assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
        Wait([&]{return V.Now==P::Observe;});
        assert(V.Detour==Around && V.Third()==(B.BusCall() || B.Waiver));
        Step(K::E);Wait([&]{return V.Now==P::Choose;});
        Together(K::E,K::One);Step(Digit(Pick));
        Stop(54,"кто платит за ожидание");
        if (Pick!=1)
        {
            Wait([&]{return V.Now==P::Signal;});
            Step(K::E);assert(V.Now==P::Miss && V.Misses==1);
            Wait([&]{return M.VoiceTail.Held>0.;});
            Together(K::E,K::Tab);
            assert(V.Now==P::Miss && V.Misses==1);
            Stop(54,"повтор снимка");
            Wait([&]{return V.Focus();});
            Step(K::E);
        }
        else Wait([&]{return V.Now==P::Depart;});
        assert(V.Now==P::Depart && V.Paid()==Around);
        Wait([&]{return V.Ready();});Together(K::E,K::BackSpace);
        Step(K::E);
        assert(B.Page==55 && B.Choice[54]==Pick && !M.BusStopOrder.Active());
        Stop(55,Around ? "доля целая":"удержано 50 тысяч");
    }
    M.WithOutput=false;
}
