// №81–84. Развилки и точки остановки из маршрута. Полосы у укрытия
// и граница видимости заданы стендом, поиск ведёт игровой Chase.
void ThroughWharf(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                  const auto& Park,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    if (!M.SignalTrial)
    {
        APosadkaMode Trial;
        Trial.SignalTrial=Path+4;Trial.BeginChapters();
        assert(Trial.Chapters.Book.Encode()==B.Encode() && Trial.ChapterDisk.empty());
        assert(Trial.Story.Lead==M.Story.Lead && M.Story.Lead==Hero::Tsarev);
    }
    const bool Box=Path==0,Yard=Path==1,Photo=Path==2;
    const int Fund=B.History().GarageDollars;
    const auto Until=[&](const auto& Done)
    {
        for (int I=0;I<20*Hz && !Done();++I) Step(K::None);
        assert(Done());
    };
    const auto Next=[&](const auto& V,auto P){Until([&]{return V.Now==P;});};
    const auto Hit=[&](const auto& V)
    {
        Until([&]{return V.Window();});
        Step(K::E);
    };
    {
        namespace X=PosadkaLine;
        auto& C=M.Pursuit;
        const auto& V=M.LineRun;
        const auto& O=M.LineOrder;
        const int Pick=Box ? 3:Yard ? 2:1;
        assert(B.ExitOrder==Photo && B.FatherRow()==Photo);
        assert(!Box || (B.OpenBox() && B.Extra(45)));
        Together(K::Tab,K::One);
        Step(Box ? K::Three:Yard ? K::Two:K::One);
        assert(O.Pick==Pick && !O.Started);
        Stop(81,Box ? "бокс Мамы":Yard ? "через дворы":"снимок поста");
        Park(X::Turn(Pick));M.Steady=false;Step(K::None);
        assert(O.Started && V.Turned && C.Stars==(Photo ? 2:3));
        Stop(81,"объявили розыск");
        const auto Gate=X::Gate(Pick);
        PosadkaPursuit::Flow F;
        F.Roads.push_back({{{Gate.X-800.,Gate.Y,14,0},{Gate.X+800.,Gate.Y,14,1600}},{},1600,false});
        F.Roads.push_back({{{Gate.X+800.,Gate.Y+3.7,14,0},{Gate.X-800.,Gate.Y+3.7,14,1600}},{},1600,false});
        for (int I=0;I<2;++I) for (double S=100;S<1500;S+=10.)
        {
            const auto P=F.Roads[I].At(S);
            F.Sites.push_back({I,S,P.X,P.Y});
        }
        const PosadkaPursuit::Occupant Player{Gate.X,Gate.Y,0.,0.,0.};
        PosadkaPursuit::World Cover;
        Cover.Hidden=[](void*,int,const PosadkaPursuit::Occupant&){return true;};
        Park(Gate);M.Steady=Box;
        if (Yard)
        {
            M.Auto.Ride.Height=75.;
            M.Auto.Speed.X=X::Pace(B,M.Auto.Ride.Clearance())/.036;
        }
        C.Advance(1./Hz,F,Player,nullptr,false,0.);
        assert(C.Count() && C.InSight);
        Step(Box ? K::E:K::None);
        assert(!Box || (!O.Through() && V.Tap<0.));
        const int Heat=C.Stars;
        int Ticks=0;
        for (;Ticks<34*Hz && C.Stars;++Ticks)
        {
            const int Before=C.Stars;
            C.Advance(1./Hz,F,Player,nullptr,false,Yard ? 1.:0.,Cover);
            const bool Signal=Box && Ticks>=2*Hz && (Ticks==2*Hz || V.Window(B));
            Step(Signal ? K::E:K::None);
            if (O.Stars!=Before)
            {
                assert(O.Stars==Before-1 && C.Stars==O.Stars);
                Stop(81,C.Stars==2 ? "две звезды":C.Stars==1 ? "одна звезда":"погоня закончилась");
            }
        }
        assert(!C.Stars && Ticks==(12+8*(Heat-1))*Hz);
        assert(O.Result==(Box ? X::Pass::Box:Yard ? X::Pass::Clean:X::Pass::Early));
        Park(X::Venue);
        Until([&]{return !V.Speaking();});
        Step(K::E);
        assert(V.Playing==X::Beat::Call);
        Until([&]{return V.Answered;});
        Stop(81,"звонок Бати");Step(K::E);
        assert(B.Page==82 && !O.Active() && B.Road81 && B.LotTape==Photo);
    }
    M.WithOutput=true;
    {
        using P=PosadkaGift::Phase;
        const auto& V=M.Motel.Gift;
        Step(K::Tab);Step(K::E);
        assert(M.Story.Lead==Hero::Utyug && V.Now==P::Entry && V.Tape==Photo);
        Next(V,P::Choice);
        Step(Photo ? K::Three:Box ? K::One:K::Two);
        Next(V,P::Listen);
        if (!Yard) Hit(V);
        Next(V,P::After);
        Stop(82,Photo ? "запись Роме":Box ? "остаться на связи":"без Ромы");
        Next(V,P::Review);Step(K::E);
        assert(B.Page==83 && B.GiftBeat==!Yard && B.Extra(82)==Photo);
    }
    {
        using P=PosadkaWharf::Phase;
        const auto& V=M.Motel.Wharf;
        if (!Yard) Step(K::Tab);
        const auto Lead=M.Story.Lead;
        for (auto Point:PosadkaWharf::Route)
        {
            Park(Point);M.Steady=false;Step(K::None);
        }
        Step(K::E);assert(!V.Active());
        M.Steady=true;Step(K::E);
        assert(V.Now==P::Entry && V.Tape==!Yard && V.Sample==!Yard);
        Next(V,P::Choice);
        Step(Photo ? K::Three:Yard ? K::Two:K::One);
        Next(V,P::Listen);
        if (!Yard)
        {
            Until([&]{return V.T>=1.;});
            Step(K::Tab);assert(V.Passed && Lead==M.Story.Lead);
            if (Photo) Hit(V);
        }
        Next(V,P::After);
        Stop(83,Photo ? "диск у Царёва":Box ? "слово Утюгу":"оклик у причала");
        Next(V,P::Review);Step(K::E);
        assert(B.Page==84 && B.WharfSignal==(Photo ? 2:Box ? 1:0));
    }
    {
        using P=PosadkaPrice::Phase;
        const auto& V=M.Motel.Price;
        if (Yard) {Step(K::E);assert(!V.Active());Step(K::Tab);}
        Step(K::E);
        assert(M.Story.Lead==Hero::Tsarev && V.Now==P::Entry && V.Signal==B.WharfSignal);
        Next(V,P::Choice);Step(Yard ? K::Two:K::One);
        Next(V,P::Listen);
        if (!Yard) Hit(V);
        Next(V,P::After);
        Stop(84,Yard ? "отпустить Батю":"признание Бати");
        Next(V,P::Review);Step(K::E);
        assert(B.Page==85 && B.PortWitness==!Yard && B.History().GarageDollars==Fund);
        Stop(85,"к разговору с Гошей");
    }
    M.WithOutput=false;
}
