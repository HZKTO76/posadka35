// №31. Включает диспетчер кадра, смену водителя и чтение реального файла.
void FairRuns(const fs::path& Root)
{
    using PosadkaFair::Phase;
    using PosadkaFair::Foley::Event;
    namespace Road=PosadkaFair::Road;
    FPaths::Root=(Root/"fair").string();
    assert(fs::create_directories(Root/"fair"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Park=[](APosadkaMode& M,Road::Point P,double Shift=0.)
    {
        M.Auto.At={100.*(P.X+Shift),100.*P.Y,0.};M.Steady=true;M.Auto.Speed={};
    };
    std::ofstream Csv(Root/"fair-runs.csv");
    Csv<<"hz,pilot,route,style,tap_frame,helper,driver_at_end,careful,key,next_choices,bytes\n";
    int Routes=0,Keys=0;
    for (int Hz:{30,60,120}) for (int Pilot:{1,2}) for (int Route:{1,2,3,4})
    for (int Style=0;Style<7;++Style)
    {
        auto R=DelightsReview::History(3);
        assert(R.Record(3,true));
        R.DelightsPass=true;
        assert(R.Page==31 && R.OptionsNow().Count()==3);
        Store(R.Encode());
        APosadkaMode M;
        M.BeginChapters();
        auto& V=M.Fair;
        const auto Lead=[&](){return M.Story.Lead==Hero::Tsarev ? 1:2;};
        const auto Key=[&](K K0){M.Key(K0,Hz);};
        const auto Until=[&](Phase P)
        {
            for (int I=0;I<3*Hz && V.Now!=P;++I) Key(K::None);
            assert(V.Now==P);
        };
        M.Walker=true;Key(K::E);M.Walker=false;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Steady=false;Key(K::E);M.Steady=true;
        assert(!V.Active());
        Key(K::E);assert(V.Now==Phase::Driver);
        M.ActorReady=false;
        Key(K::Two);assert(Lead()==1 && !V.Pilot && Read()==R.Encode());
        M.ActorReady=true;
        Key(Pilot==1 ? K::One:K::Two);
        assert(V.Pilot==Pilot && Lead()==Pilot && V.Now==Phase::Out);
        const auto ToFair=Read();
        Key(K::BackSpace);assert(!V.Active() && Read()==R.Encode());
        Store(ToFair);M.BeginChapters();assert(V.Now==Phase::Out && V.Pilot==Pilot);
        Park(M,Road::Lift,Road::Radius+.01);Key(K::E);assert(V.Now==Phase::Out);
        Park(M,Road::Lift,Road::Radius-.01);Key(K::E);assert(V.Now==Phase::Arrival);
        assert(M.FairCues.back()==Event::Arrival);
        Key(K::Tab);assert(Lead()==Pilot);
        M.Steady=false;Key(K::None);M.Steady=true;
        assert(V.Now==Phase::Out && Read()==ToFair);
        Key(K::E);Until(Phase::Decide);
        const auto Select=[&]()
        {
            if (Route>2)
            {
                Key(K::Three);assert(V.Now==Phase::Split && M.FairCues.back()==Event::Relay);
                Key(K::Three);assert(V.Now==Phase::Split);
            }
            Key(Route%2 ? K::One:K::Two);
            assert(V.Now==Phase::Call && V.Route==Route && Read()==ToFair);
        };
        Select();
        Key(K::E);assert(V.Now==Phase::Miss && M.FairCues.back()==Event::Late);
        Key(K::One);assert(V.Now==Phase::Decide);
        Select();Until(Phase::Miss);Key(K::E);assert(V.Now==Phase::Call);
        const auto First=int(std::ceil((V.Cue()-.25)*Hz-1.e-6));
        const auto End=int(std::ceil((V.Cue()+.25)*Hz-1.e-6));
        const int Frame=Style%2 ? First:End-1;
        for (int I=0;I<Frame;++I) Key(K::None);
        assert(V.Lit());Key(K::E);
        assert(V.Now==Phase::Loaded && M.FairCues.back()==Event::Good && V.Target().X==Road::Lift.X);
        const auto Loaded=Read();
        Until(Phase::Run);assert(Read()==Loaded && Loaded!=ToFair);
        const bool Hospital=Route%2;
        const auto Goal=Hospital ? Road::Start:Road::Motel;
        assert(V.Patient()==Hospital && V.Target().X==Goal.X);
        if (Style==6)
        {
            M.Story.Lead=Hero::Tsarev;
            M.BeginChapters();
            assert(V.Now==Phase::Run && V.Pilot==Pilot && V.Route==Route);
            Key(K::E);assert(Lead()==Pilot && V.Now==Phase::Run);
            Key(K::Tab);assert(Lead()!=Pilot && V.Pilot==Lead());
        }
        M.Steady=false;
        M.Auto.Speed={0.,0.};Key(K::None);
        Key(K::Tab);assert(V.Pilot==Lead());
        for (int I=1;I<=2*Hz;++I)
        {
            // 0 плавно, 1 торможение, 2 боковой срыв, 3 удар,
            // 4 краткий шум, 5 переворот, 6 передача после перезагрузки.
            const double T=double(I)/Hz;
            M.Auto.Speed.X=100.*(Style==3 && I>=Hz ? -6.:Style==1 && T>1. ? 3.-8.*(T-1.):T*3.);
            M.Auto.Speed.Y=100.*(Style==2 ? 7.*T:Style==4 && I==Hz ? .5:0.);
            M.Auto.Overturned=Style==5 && I==Hz;
            Key(K::None);
        }
        const bool Calm=!Hospital || Style==0 || Style==4 || Style==6;
        assert(V.Careful==Calm);
        M.BeginChapters();
        assert(V.Now==Phase::Run && V.Careful==Calm);
        Park(M,Hospital ? Road::Motel:Road::Start);Key(K::E);assert(V.Now==Phase::Run);
        Park(M,Goal);Key(K::E);assert(V.Now==Phase::Review);
        assert(M.FairCues.back()==(Hospital ? Event::Clinic:Event::Motel));
        Key(K::BackSpace);assert(V.Now==Phase::Run);
        const auto EndPilot=V.Pilot;
        Key(K::E);Key(K::E);
        assert(!V.Active() && M.Chapters.Book.Page==32);
        APosadkaMode Resume;Resume.BeginChapters();
        const auto& Book=Resume.Chapters.Book;
        assert(Book.Page==32 && Book.Choice[31]==std::min(Route,3) && Book.FairKey==(Hospital && Calm));
        assert(Book.DelightsPass && Book.Encode()==Read());
        if (Book.FairKey) {assert(Book.OptionsNow().Count()==3);++Keys;}
        Csv<<Hz<<','<<Pilot<<','<<Route<<','<<Style<<','<<Frame<<','<<(Route>2)<<','<<EndPilot<<','
           <<Calm<<','<<Book.FairKey<<','<<Book.OptionsNow().Count()<<','<<Read().size()<<'\n';
        Resume.Key(K::I,Hz);Resume.Key(K::BackSpace,Hz);
        assert(Book.Page==31 && !Book.FairKey && Book.Encode()==R.Encode() && Read()==R.Encode());
        ++Routes;
    }
    std::printf("Fair: %d journeys, %d keys, both drivers, split, impact, reload, return OK\n",Routes,Keys);
}
