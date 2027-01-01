// №92. Исполняем TickChapters, включая сохранение решения уже после выхода из 3D.
void ClashRuns(const fs::path& Root)
{
    using P=PosadkaBend::Phase;
    FPaths::Root=(Root/"clash").string();
    assert(fs::create_directories(Root/"clash"/"SaveGames"));
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"clash.csv");
    Csv<<"hz,plan,first_utug,trial,impact_ms,tab_ms,door_ms,exit_ms,caught,slipped,decision\n";
    int Runs=0,Retries=0,Restart=0,Fail=0;
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    for (bool Utug:{false,true}) for (int Trial:{0,1,2})
    {
        auto B=DeskReview::Book(Plan);
        const auto D=DeskReview::Path(Plan);
        assert(B.Record(D.Pick,true));B.Answered=D.Matched;
        const auto Disk=B.Encode();
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
        APosadkaMode M;
        auto& V=M.Motel.Clash;
        auto& G=V.Game;
        auto& Seat=M.Auto.DriverSeat;
        auto& R=M.Chapters.Book;
        M.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        M.BeginChapters();Seat.Partner=Utug;
        M.Auto.At={PosadkaPardon::Venue.X*100.,PosadkaPardon::Venue.Y*100.,0.};
        int Frame=0,Impact=-1;
        const auto Key=[&](K Press=K::None,K Other=K::None)
        {
            M.User.Key=Press;M.User.Chord=Other;
            const auto At=M.Auto.At;
            const bool Playing=V.Active();
            if (!M.TickChapters(1.f/Hz)) {assert(!Playing && !V.Active());M.TickDuo();}
            M.User.Key=M.User.Chord=K::None;
            assert(Seat.Partner==(M.Story.Lead==Hero::Utyug));
            assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
            if (V.Active())
            {
                assert(!M.Chapters.Open && M.Motel.Number==92 && R.Page==92 && Seat.Partner==V.WantsFriend());
                if (!Playing || Press==K::R) Frame=0;
                else ++Frame;
                if (Impact<0 && !M.BendCues.empty() && M.BendCues.back()==2) Impact=Frame;
            }
            else assert(M.BendCues.empty());
        };
        const auto Exit=[&]()
        {
            assert(!V.Active() && !M.Motel.Active() && M.BendCues.empty());
            assert(R.Page==92 && Disk==R.Encode() && Read()==Disk);
        };
        const auto Wait=[&](P Phase)
        {
            int Left=Hz*6;
            while (V.Active() && G.Now==Phase) {assert(--Left>0);Key();}
        };
        const auto Reach=[&]()
        {
            int Left=Hz*3;
            while (!G.Window()) {assert(V.Active() && --Left>0);Key();}
        };
        if (Trial==2)
        {
            for (auto Chord:{K::I,K::M,K::G,K::E,K::BackSpace,K::Enter,K::One,K::Two,K::Three})
            {
                Key(K::Tab,Chord);Exit();
                assert(!M.Chapters.Open && Seat.Partner==Utug);
            }
            M.Auto.At.X+=230.;Key(K::E);Exit();M.Auto.At.X-=230.;
            M.Steady=false;Key(K::E);Exit();M.Steady=true;
            M.Stage=false;Key(K::E);Exit();assert(M.bClashMissing);M.Stage=true;
            M.Camera=false;Key(K::E);assert(V.Active());Key();Exit();M.Camera=true;
            for (auto Cancel:{K::BackSpace,K::M,K::F,K::G,K::PageDown,K::F6,K::I})
            {
                Key(K::E);assert(V.Active());Wait(P::Idle);Key(Cancel);Exit();
                if (Cancel==K::I) {assert(M.Chapters.Open);Key(K::I);}
                assert(!M.Chapters.Open);
                ++Fail;
            }
            Key(K::E);M.Pursuit.Stars=1;Key();Exit();M.Pursuit.Stars=0;
        }
        Key(K::E);assert(V.Active() && G.Now==P::Idle && !M.bClashMissing);
        Key(K::Tab);Key(K::One);Key(K::E,K::Tab);Wait(P::Idle);
        assert(G.Now==P::Brace && G.FirstUtug==Utug && !G.Tried);
        if (!Trial) {Reach();Key(K::E);assert(G.Caught);}
        if (Trial==1) {Key(K::E);assert(!G.Caught && G.Tried);}
        Wait(P::Brace);
        assert(std::abs(Impact-5.25*Hz)<1.01 && G.Now==P::Pass);
        assert(G.Caught==(Trial==0) && V.GripAge()>0.);
        Key(K::Tab);assert(Seat.Partner==Utug);
        while (!V.Transfer()) {assert(V.T<3.);Key();}
        Key(K::E,K::Tab);assert(G.Now==P::Pass);
        Seat.Ready=false;Key(K::Tab);assert(G.Blocked && Seat.Partner==Utug);
        Seat.Ready=true;Key(K::Tab);assert(G.Now==P::Pull && Seat.Partner!=Utug);
        const auto Tab=Frame;
        if (Trial)
        {
            if (Trial==1) Key(K::E);else Wait(P::Pull);
            assert(G.Now==P::Jam && V.JamAge()>=0.);
            Key(K::Tab);Wait(P::Jam);assert(G.Now==P::Pull);++Retries;
        }
        Reach();Key(K::E);assert(G.Now==P::Door && V.DoorAngle()==0.);
        const auto Door=Frame;
        for (int Cue:{1,2,4,7,8,9}) assert(std::count(M.BendCues.begin(),M.BendCues.end(),Cue)==1);
        double Angle=0.;
        while (G.Now==P::Door)
        {
            assert(V.DoorAngle()>=Angle && V.T<1.7);
            Angle=V.DoorAngle();Key(K::Two);
        }
        assert(G.Now==P::Corner && V.DoorAngle()==98.);
        Wait(P::Corner);assert(G.Now==P::Done && V.Active());
        const int Choice=1+(Plan+Trial+int(Utug))%2;
        Csv<<Hz<<','<<Plan<<','<<Utug<<','<<Trial<<','<<1000.*Impact/Hz<<','<<1000.*Tab/Hz<<','
           <<1000.*Door/Hz<<','<<1000.*Frame/Hz<<','<<G.Caught<<','<<G.Slipped<<','<<Choice<<'\n';
        if (Trial==2)
        {
            Key(K::R);assert(V.Active() && G.Now==P::Idle && V.Clock==0. && G.FirstUtug!=Utug && M.BendCues==std::vector<int>{7});
            Key(K::I);++Restart;
        }
        else
        {
            while (!M.Motel.Terms.Active()) {assert(V.Active() && V.T<1.9);Key(K::One);}
            assert(M.Motel.Terms.Now==PosadkaTerms::Scene::Walk);
            Key(K::I);
        }
        Exit();assert(M.Chapters.Open);
        Key(Choice==1 ? K::One:K::Two);
        assert(R.Page==93 && B.Record(Choice,false) && Read()==B.Encode());
        ++Runs;
    }
    Csv.close();
    assert(Csv.good() && Runs==432 && Retries==288 && Restart==144 && Fail==1008);
    std::printf("Clash: %d escapes, %d retries, %d restarts, %d exits\n",Runs,Retries,Restart,Fail);
}
