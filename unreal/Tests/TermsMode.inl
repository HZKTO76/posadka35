// №92. От входа с площади через обе роли и сцену у отбойника до диска.
void TermsRuns(const fs::path& Root)
{
    namespace T=PosadkaTerms;
    using S=T::Scene;
    using P=PosadkaBend::Phase;
    FPaths::Root=(Root/"terms").string();
    assert(fs::create_directories(Root/"terms"/"SaveGames"));
    const auto Read=[](){std::string S0;assert(ReadChapters(S0));return S0;};
    std::ofstream Csv(Root/"terms.csv");
    Csv<<"hz,plan,first_utug,ask,question,pick,walk_at_ms,choose_at_ms,resolve_ms,page\n";
    int Runs=0,Replays=0,Interrupted=0;
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    for (bool Utug:{false,true}) for (int Pick:{1,2}) for (bool Ask:{false,true})
    {
        auto B=DeskReview::Book(Plan);
        const auto D=DeskReview::Path(Plan);
        assert(B.Record(D.Pick,true));B.Answered=D.Matched;
        const auto Disk=B.Encode();
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
        APosadkaMode M;
        auto& V=M.Motel.Clash;
        auto& Q=M.Motel.Terms;
        auto& G=V.Game;
        auto& R=M.Chapters.Book;
        M.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        M.BeginChapters();M.Auto.DriverSeat.Partner=Utug;
        M.Auto.At={PosadkaPardon::Venue.X*100.,PosadkaPardon::Venue.Y*100.,0.};
        int Frame=0;
        const auto Key=[&](K Press=K::None,K Other=K::None)
        {
            M.User.Key=Press;M.User.Chord=Other;
            assert(M.TickChapters(1.f/Hz));++Frame;
            M.User.Key=M.User.Chord=K::None;
            assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            if (Q.Active()) assert(!M.Chapters.Open && R.Page==92 && M.Auto.DriverSeat.Partner!=Utug);
            assert(Frame<180*Hz);
        };
        const auto Start=[&]()
        {
            Key(K::E);assert(V.Active());
            while (!Q.Active())
            {
                assert(V.Active());
                if (G.Now==P::Pass && V.Transfer()) Key(K::Tab);
                else if (G.Window()) Key(K::E);
                else Key();
            }
            assert(Q.Now==S::Walk && Q.FirstUtug==Utug);
        };
        const auto Wait=[&](S State)
        {
            while (Q.Now!=State) {assert(Q.Active());Key();}
        };
        Start();
        const int Walk=Frame;
        const int Question=int(Q.Question());
        Wait(S::Choose);
        const int Choose=Frame;
        Key(K::One,K::Two);Key(K::Enter);Key(K::Three,K::Tab);
        assert(Q.Now==S::Choose && !Q.Asked);
        if (Ask)
        {
            Key(K::Three);assert(Q.Now==S::Listen && Q.Current()==Q.Question());
            Wait(S::Choose);Key(K::Three);assert(Q.Now==S::Choose && Q.Asked);
        }
        Key(Pick==2 ? K::One:K::Two);Key(K::Enter);
        assert(Q.Now==S::Confirm && Q.Pending!=Pick && !Q.Pick);
        Key(K::BackSpace);assert(Q.Now==S::Choose && !Q.Pending);
        const auto Confirm=[&]()
        {
            Key(Pick==1 ? K::One:K::Two);assert(Q.Pending==Pick);
            while (Q.T<.35) Key();
            Key(K::Enter,K::E);assert(Q.Now==S::Confirm);
            Key(K::Enter);assert(Q.Now==S::Result && Q.Pick==Pick);
        };
        Confirm();
        if (Plan%6==1)
        {
            while (Q.T<6.7) Key();
            assert(Read()==Disk && R.Encode()==Disk);
            Key(K::R);assert(Q.Now==S::Walk && !Q.Pick && !Q.Asked);
            ++Replays;
            Wait(S::Choose);
            if (Ask) {Key(K::Three);Wait(S::Choose);}
            Confirm();
        }
        if (Plan%6==2)
        {
            while (Q.T<6.8) Key();
            M.Camera=false;Key();assert(!Q.Active() && !V.Active() && Read()==Disk && R.Encode()==Disk);
            M.Camera=true;++Interrupted;
            M.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;M.Auto.DriverSeat.Partner=Utug;
            Start();Wait(S::Choose);
            if (Ask) {Key(K::Three);Wait(S::Choose);}
            Confirm();
        }
        const int At=Frame;
        while (V.Active()) Key(K::Two);
        assert(Frame-At==7*Hz && R.Page==93 && M.Chapters.Open);
        assert(B.Record(Pick,false) && Read()==B.Encode());
        assert((R.Captain()==PosadkaChapters::Vitya::Deal)==(Pick==1));
        APosadkaMode Load;
        Load.BeginChapters();
        assert(Load.Chapters.Book.Encode()==R.Encode());
        Csv<<Hz<<','<<Plan<<','<<Utug<<','<<Ask<<','<<Question<<','<<Pick<<','<<1000.*Walk/Hz<<','
            <<1000.*Choose/Hz<<','<<1000.*(Frame-At)/Hz<<','<<R.Page<<'\n';
        ++Runs;
    }
    assert(Runs==576 && Replays==96 && Interrupted==96);
    std::printf("Terms: %d saves, %d restarts, %d camera interruptions\n",Runs,Replays,Interrupted);
}
