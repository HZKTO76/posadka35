// №33. Весь отъезд через контроллер игры. Местоположение, кнопки,
// создание камеры и готовность замены модели задаёт стенд.
void CheckoutRuns(const fs::path& Root)
{
    using namespace PosadkaCheckout;
    using E=Foley::Event;
    namespace Road=PosadkaDawn::Road;
    FPaths::Root=(Root/"exit33").string();
    assert(fs::create_directories(Root/"exit33"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Stop=[](APosadkaMode& M,Road::Point P,double X=0.)
    {
        M.Auto.At={100.*(P.X+X),100.*P.Y,0.};M.Steady=true;
    };
    int Checks=0,Stops=0;
    std::ofstream Csv(Root/"checkout-runs.csv");
    Csv<<"hz,exit,pilot,choice,signal,relay,loan,slot,driver34\n";
    for (int Hz:{30,60,120}) for (int Pilot:{1,2}) for (int Door=0;Door<7;++Door)
    for (int Choice:{1,2,3})
    {
        auto R=DelightsReview::History(3);
        const auto Path=Exit(Door);
        const bool Lera=Path==Exit::Laundry;
        if (Path==Exit::Kitchen) R.WestPass=12;
        assert(R.Record(Lera ? 3:1,true));R.DelightsPass=Lera;
        assert(R.Record(Path==Exit::Locked ? 2:1,true));R.FairKey=Path==Exit::Wheels;
        assert(R.Record(Path==Exit::Bus || Path==Exit::Locked ? 2:1,true));
        R.Relay32=Path!=Exit::Front && Path!=Exit::Locked;
        assert(PosadkaFamiliar::Way(R)==Path);
        const auto Original=R.Encode();
        Store(Original);
        APosadkaMode M;
        M.BeginChapters();
        M.Story.Lead=Pilot==1 ? Hero::Tsarev:Hero::Utyug;
        auto& V=M.Motel.Escape;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K P){M.Key(P,Hz);};
        const auto Until=[&](Phase P)
        {
            for (int I=0;I<5*Hz && V.Now!=P;++I) Key(K::None);
            assert(V.Now==P && Read()==Original && !M.Evac.Active());
        };
        const auto Hit=[&]()
        {
            const int First=int(std::ceil((V.Cue()-Take::Radius)*Hz-1.e-6));
            const int Last=int(std::ceil((V.Cue()+Take::Radius)*Hz-1.e-6))-1;
            for (int I=0;I<(Pilot==1 ? First:Last);++I) Key(K::None);
            assert(V.Lit());Key(K::E);
        };
        assert(B.Page==33 && B.Encode()==Original);
        Stop(M,Road::Motel,Road::Radius+.01);Key(K::E);
        assert(!M.Motel.Active());
        Stop(M,Road::Motel,Road::Radius-.01);
        M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
        M.Walker=true;Key(K::E);M.Walker=false;
        assert(!M.Motel.Active());
        M.Stage=false;Key(K::E);M.Stage=true;assert(!M.Motel.Active());
        Key(K::E);assert(M.Motel.Active() && M.CheckoutCues.back()==E::Alarm);
        M.Camera=false;Key(K::None);M.Camera=true;assert(!M.Motel.Active());
        Key(K::E);Key(K::BackSpace);assert(!M.Motel.Active() && M.CheckoutCues.empty());
        Key(K::E);Key(K::M);assert(!M.Motel.Active());
        Key(K::E);Key(K::None);Key(K::R);
        assert(V.T==0. && V.Now==Phase::Alarm);
        Until(Phase::Shutter);
        Key(K::E);assert(V.Now==Phase::Impact);Key(K::E);assert(V.Now==Phase::Impact);
        for (int I=0;I<2*Hz;++I) Key(K::None);
        Key(K::E);assert(V.Jam && V.Now==Phase::Shutter);Hit();
        assert(V.Now==Phase::Decide);
        Key(K::One);assert(!V.Choice);
        for (int I=0;I<Hz;++I) Key(K::None);
        if (Choice>B.OptionsNow().Count())
        {
            Key(K::Three);assert(V.Now==Phase::Decide && !V.Choice);
            continue;
        }
        Key(K::One);Until(Phase::Miss);Key(K::One);assert(V.CanChoose());
        Key(Choice==1 ? K::One:Choice==2 ? K::Two:K::Three);
        assert(V.Now==Phase::Signal && V.Choice==Choice);
        const auto Cue=V.Sound();
        Key(K::E);assert(V.Now==Phase::Miss);Key(K::E);
        assert(V.Now==Phase::Signal && V.Sound()==Cue && M.CheckoutCues.back()==Cue);
        Hit();assert(V.Now==Phase::Clear && M.CheckoutCues.back()==E::Clear);
        for (int I=0;I<3*Hz && V.Local();++I) Key(K::None);
        assert(M.Evac.Choice==Choice && !M.Motel.Active() && B.Page==33);
        assert(M.Evac.Turn()==0);
        for (int I=0;I<16*Hz;++I)
        {
            assert(M.Evac.Turn()==I/(4*Hz));
            Key(K::None);
        }
        assert(M.Evac.Turn()==-1 && M.Evac.Active());
        const auto Slot=Read();
        assert(Slot.starts_with("X33/") && Slot.size()<=128);
        APosadkaMode A;
        A.BeginChapters();assert(A.Evac.Choice==Choice && !A.Evac.Met && A.Evac.Turn()==-1);
        A.Key(K::BackSpace,Hz);assert(Read()==Original && !A.Evac.Active());
        Store(Slot);M.BeginChapters();
        assert(!M.Evac.Met && B.Encode()==Original);
        M.Steady=false;Key(K::Tab);M.Steady=true;
        assert(M.Story.Lead==(Pilot==1 ? Hero::Tsarev:Hero::Utyug));
        M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
        assert(M.Story.Lead==(Pilot==1 ? Hero::Tsarev:Hero::Utyug));
        Key(K::Tab);assert(M.Story.Lead==(Pilot==2 ? Hero::Tsarev:Hero::Utyug));
        if (Choice!=1)
        {
            Stop(M,Road::Start);Key(K::E);assert(Read()==Slot && B.Page==33);
            Stop(M,Road::Lift);Key(K::M);assert(Read()==Slot);
            Key(K::E);assert(M.Evac.Met && Read()!=Slot);
            for (int I=0;I<8*Hz;++I)
            {
                assert(M.Evac.Turn()==I/(4*Hz));
                Key(K::None);
            }
            assert(M.Evac.Turn()==-1);
            M.BeginChapters();assert(M.Evac.Met && M.Evac.Target().X==Road::Start.X);
            ++Stops;
        }
        Stop(M,Road::Start,Road::Radius+.01);Key(K::E);assert(B.Page==33);
        Stop(M,Road::Start);M.Steady=false;Key(K::E);M.Steady=true;assert(B.Page==33);
        Key(K::E);
        assert(B.Page==34 && B.Choice[33]==Choice && Read()==B.Encode() && !M.Evac.Active());
        assert(M.CheckoutCues.back()==E::Home);
        M.BeginChapters();
        assert(B.Page==34 && B.Record(1,true));
        const bool Loan=B.OptionsNow().Count()==3;
        assert(Loan==(R.Relay32 && Choice==3));
        Csv<<Hz<<','<<Door<<','<<Pilot<<','<<Choice<<','<<int(Cue)<<','<<R.Relay32<<','
           <<Loan<<','<<Slot.size()<<','<<(M.Story.Lead==Hero::Tsarev ? 1:2)<<'\n';
        assert(B.Undo() && B.Undo() && B.Encode()==Original);
        ++Checks;
    }
    assert(Checks==114 && Stops==72);
    std::printf("CheckoutMode: %d journeys, %d roadside stops, two drivers, 7 outcomes, retry, rewind and re-entry OK\n",Checks,Stops);
}
