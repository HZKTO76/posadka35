// Кинозал, Кубена, бокс, сходка и эфир. Дорогу и подход к Роме задаёт
// стенд. Кнопки и ход сцен остаются у контроллера. В конце Утюг помнит
// именно тот сигнал, который Царёв отправил в левый канал.
void ThroughCinema(APosadkaMode& M,int Path,const auto& Step,const auto& Stop,
                   const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    const auto Cash=B.History().GarageDollars;
    const auto Solo=Path==1;
    const auto Crew=Path==0;
    const int Copy=Crew ? 3:Solo ? 1:2;
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    const auto Strike=[&](const auto& V)
    {
        Wait([&]{return V.Window() && V.T+1.e-6>=V.Beat();});
        Step(K::E);
        assert(V.Hit);
    };
    M.WithOutput=true;
    {
        APosadkaMode Trial;
        Trial.CinemaTrial=Path+1;
        Trial.BeginChapters();
        assert(B.Page==64 && B.Encode()==Trial.Chapters.Book.Encode());
        assert(Trial.ChapterDisk.empty() && Trial.Story.Lead==M.Story.Lead);
        assert(M.Story.Lead==Hero::Tsarev && B.SharedMic==!Solo && B.TicketStub==!Solo);
        Stop(64,"снимок для пробной поездки");
    }
    {
        using P=PosadkaCinema::Phase;
        const auto& V=M.Motel.Cinema;
        Park(PosadkaCinema::Venue);
        Together(K::E,K::Tab);
        Step(K::E);
        assert(V.Now==P::Entry && V.Sale==Path+1 && V.Shared==!Solo);
        Wait([&]{return V.Now==P::Desk;});
        if (Solo)
        {
            Step(K::E);Step(K::E);
            assert(V.Pressed && !V.Hit);
            Wait([&]{return V.Now==P::Miss;});
            Stop(64,"раннее нажатие");
            Wait([&]{return V.Now==P::Desk;});
            Step(K::One);assert(V.Assist);
        }
        else {Step(K::E);Strike(V);}
        Wait([&]{return V.Now==P::Desk;});
        assert(V.Seen==1 && V.Clean==int(!Solo));
        Stop(64,"фейдер");
        Step(K::Tab);
        assert(V.Friend && M.Story.Lead==Hero::Tsarev);
        Step(K::E);Strike(V);
        Wait([&]{return V.Now==P::Desk;});
        assert(V.Seen==3 && V.Clean==(Solo ? 2:3));
        if (Solo) {Step(K::Three);assert(!V.Pick);}
        Step(Digit(Copy));assert(V.Now==P::Export);
        Stop(64,"копия до подтверждения");
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.CinemaCopy==Copy && B.OptionsNow().Count()==(Crew ? 3:2));
        Stop(65,"на Кубену");
    }
    {
        namespace X=PosadkaHeir;
        using P=X::Phase;
        const auto& V=M.Motel.Heir;
        Park(X::Venue);
        Step(K::E);assert(!V.Active());
        M.Walker.At={100.*X::Meet.X,100.*X::Meet.Y,0.};
        M.Walker=true;
        Step(K::E);assert(V.Copy==Copy);
        Wait([&]{return V.Now==P::Desk;});
        Step(K::E);Strike(V);
        Wait([&]{return V.Now==P::Choose;});
        Stop(65,"диктофон");
        if (!Crew) {Step(K::Three);assert(!V.Pick);}
        Step(Digit(Copy));assert(V.Now==P::Copying);
        Wait([&]{return V.Now==P::Call;});
        Stop(65,"звонок");
        Wait([&]{return V.Ready();});
        Step(K::E);M.Walker=false;
        assert(B.Choice[65]==Copy && !M.ChapterRole());
        Stop(66,"слово Роме");
    }
    {
        using P=PosadkaScore::Phase;
        const auto& V=M.Motel.Score;
        Park(PosadkaScore::Venue);
        Step(K::Tab);assert(M.Story.Lead==Hero::Utyug);
        Step(K::E);assert(V.Copy==Copy && V.Waiver==B.Waiver);
        Wait([&]{return V.Now==P::Desk;});
        if (!Solo)
        {
            Step(K::One);Wait([&]{return V.Now==P::Desk;});
            Stop(66,"пропуск");
        }
        Step(K::Two);Strike(V);
        if (Solo)
        {
            Wait([&]{return V.Now==P::Desk;});
            assert(V.Seen==2);Step(K::One);
        }
        Wait([&]{return V.Now==P::Plan;});
        Stop(66,"пропуск и шов");
        Wait([&]{return V.Now==P::Choose;});
        Step(Solo ? K::Two:K::One);
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.First(66)==!Solo && B.CrewLift()==Crew);
        Stop(67,Solo ? "промолчал":"позвонил");
    }
    {
        using P=PosadkaMeet::Phase;
        const auto& V=M.Motel.Meet;
        Park(PosadkaMeet::Venue);
        Step(K::E);assert(V.Told==!Solo && V.Lift==Crew);
        Wait([&]{return V.Now==P::Dial;});
        if (Path==2) Step(K::Tab);
        else
        {
            for (int I=0;I<(Crew ? 9:10);++I) Step(K::One);
            if (Crew)
            {
                Step(K::E);assert(V.Now==P::Miss && V.Hasty);
                Wait([&]{return V.Now==P::Dial;});
            }
            Wait([&]{return V.Window();});
            Step(K::E);assert(V.Measured && V.Height==(Crew ? 45:50));
        }
        Stop(67,"замер");
        Wait([&]{return V.Now==P::Choose;});
        if (!Crew) {Step(K::Three);assert(!V.Pick);}
        if (!V.Measured) {Step(K::Two);assert(!V.Pick);}
        Step(Digit(3-Path));
        Wait([&]{return V.Now==P::Kin;});
        Wait([&]{return V.Ready();});
        Step(K::E);assert(B.Choice[67]==3-Path);
        Stop(68,"после сходки");
    }
    {
        namespace X=PosadkaLeft;
        using P=X::Phase;
        const auto& V=M.Motel.Left;
        Park(X::Venue);
        Step(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
        Step(K::E);assert(V.Told==!Solo && V.Match==X::Input(B));
        Wait([&]{return V.Now==P::Desk;});
        Step(Digit(V.Match%3+1));
        Wait([&]{return V.Now==P::Desk;});
        Step(K::E);assert(!V.Found() && V.Rejected);
        Step(Digit(V.Match));
        Wait([&]{return V.Now==P::Desk;});
        Step(K::E);assert(V.Now==P::Choose && V.Both==Crew);
        Stop(68,"голос Утюга");
        if (Crew)
        {
            assert(V.Bell && !V.Gate);
            const auto Order=M.LeftOrder;
            Together(K::E,K::Three);
            assert(!V.Preview);
            Step(K::E);
            assert(V.Preview && V.Gate && M.LeftOrder==Order && M.LeftCues.back()==P::Choose);
            Wait([&]{return V.T>=1.8;});
        }
        else {Step(K::Three);assert(V.Now==P::Choose);}
        Step(Digit(3-Path));
        assert(V.Now==P::Verse && V.DoorMix==Crew);
        Stop(68,"куплет");
        if (!Solo)
        {
            Wait([&]{return V.Now==P::Beat;});
            Wait([&]{return V.Window() && V.T+1.e-6>=V.Punch;});
            Step(K::E);
        }
        Wait([&]{return V.Now==P::Reply;});
        Stop(68,"сигнал принят");
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.Choice[68]==3-Path && B.UsedGate()==Crew && B.DoorMix==Crew);
        assert(B.History().GarageDollars==Cash && B.SharedMic==!Solo && B.TicketStub==!Solo);
        Stop(69,"на автобазу");
        APosadkaMode Again;
        Again.BeginChapters();
        PosadkaAirlift::Take Ride;
        Ride.Begin(Again.Chapters.Book,{});
        assert(Ride.Memory==(Crew ? 3:Solo ? 1:0));
    }
    M.WithOutput=false;
}
