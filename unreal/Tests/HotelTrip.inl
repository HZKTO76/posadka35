// Отель, прокат, поиск улик и концерт на трёх историях общака из банка.
// Стоянки и ход машины вдоль дорожной оси задаёт стенд. Роль, приём
// кнопок, обработка реплик, ветвление и журнал идут через игровой режим.
void ThroughHotel(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                  const auto& Park,const auto& Wait,const auto& Together)
{
    const auto& B=M.Chapters.Book;
    const auto Cash=B.History().GarageDollars;
    const bool Help=Path!=1;
    const auto Choice=Path==0 ? K::One:Path==1 ? K::Two:K::Three;
    M.WithOutput=true;
    {
        using P=PosadkaSuite::Phase;
        const auto& V=M.Motel.Suite;
        assert(B.Page==60 && M.Story.Lead==Hero::Tsarev);
        Park(PosadkaSuite::Venue);
        Together(K::E,K::Tab);
        Step(K::E);
        Wait([&]{return V.Now==P::Desk;});
        Step(K::One);
        Wait([&]{return V.Now==P::Desk;});
        Stop(60,"первая карта");
        Step(K::Two);
        Wait([&]{return V.Now==P::Choose;});
        Step(Path ? K::Two:K::One);
        Wait([&]{return V.Now==P::Night;});
        for (int Take=0;Take<1+(Path==2);++Take)
        {
            Wait([&]{return V.Now==P::Signal;});
            if (!Path)
            {
                Step(K::E);Step(K::E);
                assert(V.Miss && !V.Tapping);
            }
            if (Help)
            {
                Step(K::E);
                Wait([&]{return V.OnBeat() && V.T>=V.Beat;});
                Step(K::E);
            }
            else Step(K::Two);
            assert(V.Now==P::Support && V.Helped==Help);
            Wait([&]{return V.Now==P::Review;});
            if (Path==2 && !Take)
            {
                Wait([&]{return M.VoiceTail.Held>0.;});
                Step(K::One);
                assert(V.RepeatNight);
                Stop(60,"ответ до повтора");
                Wait([&]{return V.Now==P::Night;});
            }
        }
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.SuiteKnock==Help);
        Stop(61,Help ? "ответили":"промолчали");
    }
    {
        namespace X=PosadkaCylinder;
        const auto& V=M.CylinderRun;
        Park(X::Home);Step(K::E);
        Wait([&]{return V.Desk && V.Left==0. && V.Playing==(Help ? X::Event::Song:X::Event::Intro);});
        for (K CarKey:{K::One,K::Two})
        {
            Step(CarKey);assert(V.Running());
            M.Steady=false;M.Car->Forward={1.,0.};M.Car->Speed={1000.,0.};
            const int End=int(std::ceil(X::Arc().back()*Hz/10.));
            for (int F=1;F<=End;++F)
            {
                const auto P=X::Along(10.*F/Hz);
                M.Car->At={P.X*100.,P.Y*100.};
                Step(V.Framed() && (Help || V.Next()!=1) ? K::E:K::None);
            }
            assert(V.Finish() && V.Good==(Help ? 7:5));
            M.Car->Speed={};M.Steady=true;Step(K::E);
            Wait([&]{return V.Desk && !V.Running() && V.Left==0.;});
            Stop(61,CarKey==K::One ? "своя":"прокат");
        }
        Step(K::Three);assert(V.Compare);
        Step(Help ? K::One:K::Two);
        Wait([&]{return V.Shot==(Help ? 1:2) && V.Left==0.;});
        Step(K::E);
        assert(B.FullReel==Help && M.Car==&M.Auto);
        Stop(62,Help ? "три кадра":"две точки");
    }
    {
        using P=PosadkaTour::Phase;
        const auto& V=M.Motel.Tour;
        Park(PosadkaSuite::Venue);
        Step(K::Tab);
        assert(M.Story.Lead==Hero::Utyug);
        Step(K::E);
        Wait([&]{return V.Now==P::Desk;});
        for (K Clue:{K::One,K::Two})
        {
            Step(Clue);
            Wait([&]{return V.Now==P::Desk;});
        }
        Step(K::E);assert(V.Now==P::Match);
        if (!Help)
        {
            Step(K::One);
            Wait([&]{return V.Now==P::Desk;});
            Step(K::E);
        }
        Step(K::Two);
        Wait([&]{return V.Now==P::Decide;});
        Step(K::Three);
        assert(V.Now==P::Decide && !V.JointProof());
        if (Path==2)
        {
            Step(K::Tab);Step(K::Three);
            Wait([&]{return V.Now==P::Desk;});
            assert(V.JointProof());
            Step(K::E);assert(V.Now==P::Decide);
        }
        Stop(62,"сверка");
        Step(Choice);
        Wait([&]{return V.Now==P::Stamp;});
        if (Help)
        {
            Wait([&]{return V.OnBeat();});
            Step(K::E);assert(V.Hit);
        }
        Wait([&]{return V.Now==(Help ? P::Torn:P::Lost);});
        Wait([&]{return V.Ready();});
        Step(K::E);
        assert(B.TicketStub==Help);
        Stop(63,Help ? "корешок":"без корешка");
    }
    {
        using P=PosadkaSolo::Phase;
        const auto& V=M.Motel.Solo;
        Park(PosadkaSolo::Venue);
        Step(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
        Step(K::E);
        Wait([&]{return V.Now==P::Choose;});
        assert(V.Refund()==Help);
        Step(Choice);
        Wait([&]{return V.Now==P::Live;});
        if (Path==2)
        {
            Step(K::E);assert(V.Now==P::Miss);
            Wait([&]{return V.Now==P::Retry;});
            Stop(63,"новый заход");Step(K::E);
            Wait([&]{return V.Now==P::Live;});
        }
        for (int I=0;I<3;++I)
        {
            Wait([&]{return V.Window() && V.T>=V.Beat(I);});
            Step(I==1 && Help ? K::Tab:K::E);
            assert(V.Hits==I+1 && M.Story.Lead==Hero::Tsarev);
        }
        Wait([&]{return V.Now==P::Call;});
        Wait([&]{return V.Ready();});Step(K::E);
        assert(B.SharedMic==Help);
        assert(B.History().GarageDollars==Cash+(Path==0 ? 100000:Path==1 ? -100000:0));
        Stop(64,Help ? "дуэт":"соло");
    }
    M.WithOutput=false;
}
