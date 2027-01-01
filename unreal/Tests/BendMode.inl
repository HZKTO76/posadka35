// №92. Пересадка проходит через настоящий TickDuo. Диск проверяется
// до запуска, после выхода и после каждого решения. Оба героя управляемы.
void BendRuns(const fs::path& Root)
{
    using P=PosadkaBend::Phase;
    FPaths::Root=(Root/"bend").string();
    assert(fs::create_directories(Root/"bend"/"SaveGames"));
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"bend.csv");
    Csv<<"hz,plan,first_utug,attempt,brace_ms,pull_ms,grip,retry,decision,bytes\n";
    int Passes=0,Misses=0,Returns=0,Stops=0;
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    for (bool Utug:{false,true}) for (int Trial:{0,1,2})
    {
        const auto D=DeskReview::Path(Plan);
        auto B=DeskReview::Book(Plan);
        assert(B.Record(D.Pick,true));B.Answered=D.Matched;
        const auto Disk=B.Encode();
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
        APosadkaMode M;
        const auto Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        auto& Seat=M.Auto.DriverSeat;
        M.Story.Lead=Lead;M.BeginChapters();Seat.Partner=Utug;
        auto& R=M.Chapters.Book;
        auto& V=M.Chapters.Bend;
        const auto Tick=[&](K A=K::None,K Other=K::None)
        {
            M.User.Key=A;M.User.Chord=Other;
            const auto Location=M.Auto.At;
            if (!M.TickChapters(1.f/Hz)) M.TickDuo();
            M.User.Key=M.User.Chord=K::None;
            assert(Seat.Partner==(M.Story.Lead==Hero::Utyug));
            assert(M.Auto.At.X==Location.X && M.Auto.At.Y==Location.Y && M.Auto.At.Z==Location.Z);
            if (V.Active()) assert(M.Chapters.Open && R.Page==92);
        };
        const auto Wait=[&](P From)
        {
            assert(V.Now==From);
            int Left=4*Hz;
            while (V.Now==From) {assert(--Left>0);Tick();}
        };
        const auto Reach=[&](P From)
        {
            int Left=2*Hz;
            while (!V.Window()) {assert(V.Now==From && --Left>0);Tick();}
        };
        const auto Clean=[&]()
        {
            assert(R.Encode()==Disk && M.ChapterDisk==Disk && Read()==Disk);
            assert(!V.Active() && M.BendCues.empty() && !M.PipeSound && !M.Motel.Active());
        };
        assert(R.Page==92 && M.Story.Lead==Lead && !M.Chapters.Open);
        Tick(K::I);Tick(K::E,K::One);Clean();
        if (Trial==2)
        {
            Tick(K::E);Tick(K::I);Clean();assert(!M.Chapters.Open);
            Tick(K::I);Tick(K::E);M.Pursuit.Stars=1;Tick();Clean();
            M.Pursuit.Stars=0;assert(!M.Chapters.Open);Tick(K::I);
            Tick(K::E);Tick(K::BackSpace);Clean();assert(M.Chapters.Open);
            Stops+=3;
            for (auto Cancel:{K::M,K::F,K::G,K::F6,K::R,K::PageDown})
            {
                Tick(K::E);assert(V.Active() && !M.BendCues.empty());
                Tick(Cancel);Clean();
                assert(!M.Chapters.Open);Tick(K::I);
                ++Stops;
            }
        }
        if (D.Matched) M.PipeSound=3;
        Tick(K::E);
        assert(V.Now==P::Brace && V.FirstUtug==Utug && !M.PipeSound);
        assert(V.Roma==D.Roma && V.Protocol==(D.Pick==3) && V.Answered==D.Matched && V.Starlet==D.Starlet);
        assert(M.BendCues==std::vector<int>{1});
        const auto Brace=std::lround(1000.*(V.End()-V.Start()));
        assert(Brace==(D.Roma ? 720:520));
        Tick(K::Tab);Tick(K::Two);Tick(K::One,K::I);assert(V.Now==P::Brace);
        if (Trial==0)
        {
            Reach(P::Brace);Tick(K::E);
            assert(V.Caught && M.BendCues.back()==3);
        }
        if (Trial==1) {Tick(K::E);assert(V.Tried && !V.Caught);}
        Wait(P::Brace);
        assert(V.Now==P::Pass && V.Caught==(Trial==0) && Seat.Partner==Utug);
        assert(std::count(M.BendCues.begin(),M.BendCues.end(),2)==1);
        Tick(K::Tab,K::E);Tick(K::Tab,K::One);assert(V.Now==P::Pass && Seat.Partner==Utug);
        M.ActorReady=false;Tick(K::Tab);
        assert(V.Now==P::Pass && M.Story.Lead==Lead && V.Blocked);
        M.ActorReady=true;Tick(K::Tab);
        assert(V.Now==P::Pull && !V.Blocked && M.Story.Lead!=Lead && Seat.Partner!=Utug);
        ++Passes;
        const auto Pull=std::lround(1000.*(V.End()-V.Start()));
        assert(Pull==480+(V.Caught ? 140:0)+(D.Matched ? 120:D.Starlet ? 60:0));
        if (Trial)
        {
            if (Trial==1) Tick(K::E);else Wait(P::Pull);
            assert(V.Now==P::Jam && V.Slipped && M.BendCues.back()==5);
            Tick(K::Tab);Tick(K::One);Wait(P::Jam);++Misses;
        }
        Reach(P::Pull);Tick(K::E);
        assert(M.BendCues.back()==4 && V.Now==P::Door);
        Tick(K::One);Wait(P::Door);
        assert(M.BendCues.back()==6 && V.Now==P::Corner);
        int Guard=Hz*4;
        while (V.Now==P::Corner) {assert(--Guard>0);Tick(K::Two);}
        Clean();assert(V.Now==P::Done && M.Chapters.Open);
        if (Trial==2)
        {
            Tick(K::E);assert(V.Now==P::Brace && V.FirstUtug!=Utug);
            Tick(K::BackSpace);Clean();++Returns;
        }
        const int Choice=1+(Plan+Trial+int(Utug))%2;
        Tick(Choice==1 ? K::One:K::Two);
        assert(R.Page==93 && R.First(92)==(Choice==1) && V.Now==P::Idle);
        assert(B.Record(Choice,false) && B.Encode()==Read());
        Tick(K::BackSpace);Clean();
        Csv<<Hz<<','<<Plan<<','<<Utug<<','<<Trial<<','<<Brace<<','<<Pull<<','<<(Trial==0)
           <<','<<(Trial!=0)<<','<<Choice<<','<<Disk.size()<<'\n';
    }
    Csv.close();
    assert(Csv.good() && Passes==432 && Misses==288 && Returns==144 && Stops==1296);
    std::printf("Bend: %d swaps, %d recoveries, %d replays, %d interruptions\n",Passes,Misses,Returns,Stops);
}

// Передаём в проверку HUD действительный ввод из игрового обработчика.
void BendTrace(const fs::path& Root)
{
    FPaths::Root=(Root/"bend-trace").string();
    assert(fs::create_directories(Root/"bend-trace"/"SaveGames"));
    auto Book=DeskReview::Book(24);
    assert(Book.Record(3,true));
    const auto Disk=Book.Encode();
    std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
    APosadkaMode M;
    M.Story.Lead=Hero::Utyug;M.BeginChapters();M.Auto.DriverSeat.Partner=true;
    M.Key(K::I);
    auto& V=M.Chapters.Bend;
    std::ofstream Frames(Root/"bend-live.txt");
    Frames<<Disk<<'\n'<<std::setprecision(14);
    for (int I=0;I<16*60;++I)
    {
        const auto Before=M.BendCues.size();
        const bool Swap=I==330,Hit=I==90 || I==186 || I==360 || I==504;
        M.User.Key=Swap ? K::Tab:Hit ? K::E:K::None;
        if (!M.TickChapters(1.f/60)) M.TickDuo();
        M.User.Key=K::None;
        assert(M.Chapters.Open && M.ChapterDisk==Disk && M.Chapters.Book.Encode()==Disk);
        const int Sound=M.BendCues.size()>Before ? M.BendCues.back():0;
        Frames<<I<<' '<<M.Auto.DriverSeat.Partner<<' '<<int(V.Now)<<' '<<V.T<<' '
              <<V.Tried<<' '<<V.Caught<<' '<<V.Slipped<<' '<<Sound<<' '<<(Swap ? 2:int(Hit))<<'\n';
    }
    Frames.close();
    assert(Frames.good() && V.Now==PosadkaBend::Phase::Done && V.Slipped && V.Caught);
}
