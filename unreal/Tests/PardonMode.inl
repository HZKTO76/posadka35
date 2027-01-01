// №90. Прямое прохождение, восстановление каждой фазы и отказы на смене актёра.
void PardonRuns(const fs::path& Root)
{
    namespace X=PosadkaPardon;
    using P=X::Phase;
    FPaths::Root=(Root/"pardon90").string();
    assert(fs::create_directories(Root/"pardon90"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"pardon-runs.csv");
    Csv<<"hz,plan,rescue,roma,heard,warned,trial,loads,trust_before,trust_after,bytes\n";
    int Runs=0,Loads=0,Longest=0,Reject=0,Failures=0;
    for (int Plan=1;Plan<=PardonReview::Plans;++Plan)
    {
        const auto D=PardonReview::Path(Plan);
        const auto Base=PardonReview::Book(Plan);
        const auto Disk=Base.Encode();
        const auto Pick=D.Pick==1 ? K::One:K::Two;
        for (int Hz:{30,60,120}) for (int Trial:{0,1,2})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.PardonOrder;auto& V=M.Motel.Pardon;
            auto& Seat=M.Auto.DriverSeat;
            const int Before=Loads;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
                if (V.Active()) assert(V.WantsFriend()==Seat.Partner && V.WantsFriend()==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int Count){while (Count-->0) Key(K::None);};
            const auto Hold=[&](int Count){M.User.HoldingE=true;Wait(Count);M.User.HoldingE=false;};
            const auto Park=[&](double Offset){M.Auto.At={100.*(X::Venue.X+Offset),100.*X::Venue.Y,0.};};
            const auto Resume=[&](P Phase)
            {
                assert(V.Now==Phase && V.Progress()==O && V.Roma==D.Roma && V.Rescue==D.Rescue);
                if (Trial!=1) return;
                const auto Was=O;
                const auto Saved=O.Save(B,Disk);
                Key(K::BackSpace);assert(!V.Active() && M.PardonCues.empty() && Read()==Saved);
                O={};B={};M.Story.Lead=Was.WantsFriend() ? Hero::Tsarev:Hero::Utyug;
                M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.LandingOrder.Active());
                Seat.Partner=M.Story.Lead==Hero::Utyug;
                assert(Seat.Partner==Was.WantsFriend());
                Key(K::E);
                assert(V.Now==Phase && V.Progress()==O && !V.T && !V.Held && !V.Sample);
                ++Loads;
            };
            M.BeginChapters();assert(B.Page==90 && !O.Active());
            Park(0.);M.Story.Lead=Hero::Utyug;Seat.Partner=true;
            Key(K::E);assert(!V.Active());
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Hero::Utyug && !V.Active());
            }
            Key(K::Tab);assert(!Seat.Partner && M.Story.Lead==Hero::Tsarev);
            Park(X::Radius+.2);Key(K::E);assert(!V.Active());Park(0.);
            M.Steady=false;Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bPardonMissing && !O.Active() && Read()==Disk);
            Key(K::E);Resume(P::Call);
            Wait(18*Hz);Resume(P::Scan);
            const auto Queue=M.PardonCues.size();
            Key(K::One,K::Two);assert(!V.Sample);
            Key(K::One);assert(V.Sample==2 && M.PardonCues.size()==Queue+1);
            Wait(2*Hz);Key(K::E);assert(V.Now==P::Scan && V.Hint>0. && !V.Heard);
            Key(K::One);assert(V.Sample==1 && !V.T);Key(K::E);assert(!V.Heard);
            Wait(2*Hz);
            if (D.Heard)
            {
                Key(K::E);Resume(P::Clue);
                Wait(6*Hz);
            }
            else Key(K::Three);
            Resume(P::Choice);assert(V.Heard==D.Heard);
            Key(K::One,K::Two);Key(K::E,K::One);assert(V.Now==P::Choice);
            Key(Pick);Resume(P::Message);
            assert(V.Pick==D.Pick);Wait(9*Hz);Resume(P::Pass);
            Hold(Hz/2);assert(std::abs(V.Held-.5)<1.e-5);Wait(Hz/2);assert(!V.Held);
            if (Trial==2)
            {
                Key(K::Tab);assert(V.Now==P::Choice && V.Heard==D.Heard && !V.Pick);
                Key(Pick);Wait(9*Hz);
            }
            Hold(Hz-1);assert(V.Now==P::Pass);Hold(1);Resume(P::Trap);
            Wait(12*Hz);Resume(P::Switch);
            Key(K::Tab,K::One);Key(K::Tab,K::E);assert(V.Now==P::Switch);
            if (Trial==2)
            {
                const auto Saved=Read();
                Seat.Ready=false;Key(K::Tab);Seat.Ready=true;
                assert(!V.Active() && !Seat.Partner && O.Now==P::Switch && Read()==Saved);
                Key(K::E);M.Camera=false;Key(K::Tab);M.Camera=true;
                assert(!V.Active() && !Seat.Partner && O.Now==P::Switch && Read()==Saved);
                Failures+=2;Key(K::E);
            }
            Key(K::Tab);Resume(P::Raid);assert(Seat.Partner);
            Wait(12*Hz);Resume(P::Review);
            if (Trial==2)
            {
                const auto Saved=Read();
                Key(K::Tab);assert(!Seat.Partner && V.Now==P::Choice && V.Heard==D.Heard);
                Key(K::R);assert(V.Now==P::Call && !V.Heard);
                Key(K::BackSpace);Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                Store(Saved);M.BeginChapters();Seat.Partner=M.Story.Lead==Hero::Utyug;
                Key(K::E);assert(V.Ready() && Seat.Partner);++Loads;
            }
            assert(B.Encode()==Disk && V.Pick==D.Pick && !B.PardonClock);
            Key(K::E);
            assert(!V.Active() && !O.Active() && B.Page==91 && B.Choice[90]==D.Pick && Read()==B.Encode());
            assert(Seat.Partner && M.ChapterRole() && B.PardonClock==D.Heard);
            assert(B.Friendship()==Base.Friendship()+(D.Pick==1 ? 1:-1));
            APosadkaMode Restart;
            Restart.Story.Lead=Hero::Tsarev;
            Restart.BeginChapters();
            auto Cold=Restart.Chapters.Book;
            assert(Restart.ChapterWarning.IsEmpty() && !Restart.PardonOrder.Active());
            assert(Cold.Page==91 && Restart.ChapterRole() && Restart.Story.Lead==Hero::Utyug);
            assert(Cold.Encode()==Read() && Cold.PardonClock==D.Heard);
            assert((std::string_view(Cold.Recall()).find("Рома")!=std::string_view::npos)==D.Roma);
            assert(Cold.Undo() && Cold.Encode()==Disk && !Cold.PardonClock);
            Csv<<Hz<<','<<Plan<<','<<D.Rescue<<','<<D.Roma<<','<<D.Heard<<','<<int(D.Pick==1)<<','
               <<Trial<<','<<Loads-Before<<','<<Base.Friendship()<<','<<B.Friendship()<<','<<Read().size()<<'\n';
            ++Runs;
        }
    }
    for (char Family:std::string("CA"))
    {
        const auto Disk=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+"abc223.";
        PosadkaChapters::Reading B;
        assert(Disk.size()==124 && B.Decode(Disk) && B.Page==90);
        for (char Code:X::Order::Codes)
        {
            const auto S=std::string("90")+Code+Disk;
            Store(S);APosadkaMode M;M.BeginChapters();
            assert(M.ChapterWarning.IsEmpty() && M.PardonOrder.Active() && M.Chapters.Book.Encode()==Disk);
            assert(M.PardonOrder.Save(B,Disk)==S && (M.Story.Lead==Hero::Utyug)==M.PardonOrder.WantsFriend());
            M.SaveChapters();assert(Read()==S && S.size()==127);
            ++Longest;
        }
        for (const auto& S:std::vector<std::string>{"90","90A","90d"+Disk,"90?"+Disk,"90A"+Disk+"..",
                "90A"+Disk.substr(0,Disk.size()-2)+".","90A"+Disk+"1.","90A90A"+Disk})
        {
            Store(S);APosadkaMode M;M.BeginChapters();M.SaveChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.PardonOrder.Active());
            std::ifstream File(ChapterFile().c_str(),std::ios::binary);
            const std::string Retained{std::istreambuf_iterator<char>(File),{}};
            assert(Retained==S);++Reject;
        }
    }
    Csv.close();assert(Csv.good() && Runs==288 && Loads==1008 && Longest==58 && Reject==16 && Failures==192);
    std::cout<<"Pardon: "<<Runs<<" runs, "<<Loads<<" restores, "<<Longest<<" longest, "<<Reject
             <<" rejected, "<<Failures<<" failed transfers\n";
}
