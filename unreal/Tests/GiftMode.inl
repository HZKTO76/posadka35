// №82. Проверяем обе границы окна, возврат с каждого стыка и старый журнал.
void GiftRuns(const fs::path& Root)
{
    namespace X=PosadkaGift;
    using P=X::Phase;
    FPaths::Root=(Root/"gift82").string();
    assert(fs::create_directories(Root/"gift82"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"gift-runs.csv");
    Csv<<"hz,tape,sample,pick,interrupt,hit_frame,matched,loads,bytes,trust_delta\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Matched=0;
    for (double T:{3.51999,3.52,3.52001,4.19999,4.2,4.20001})
    {
        X::Take V;V.Cut(P::Listen);V.T=T;
        const bool On=T>=3.52 && T<4.2;
        assert(V.Window()==On);V.Advance(.09,0,true);
        assert(V.Matched==On);
    }
    {
        X::Take V;V.Cut(P::Listen);V.Advance(6.,0,false);
        assert(V.Now==P::Listen && V.Repeated && !V.T);
        V.Advance(6.,0,false);
        assert(V.Now==P::After && !V.Matched);
    }
    for (bool Tape:{false,true}) for (bool Sample:{false,true})
    {
        const auto Book=GiftReview::Book(Tape,Sample,int(Tape)*2+int(Sample));
        const auto Disk=Book.Encode();
        const int Base=Book.Friendship();
        auto Hut=Book;
        assert(Hut.Undo() && Hut.Page==81);
        const auto Reject=[&](std::string S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.GiftOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Bad;
        };
        for (const char* Part:{"GF82/","GF82/100:","GF82/411/","GF82/101/","GF82/010/","GF82/1x0/","GF82/x00/"})
            Reject(Part+Disk);
        Reject("GF82/110/"+Hut.Encode());Reject("GF82/000/"+Disk+"x");
        Reject("GF82/210/"+Disk.substr(0,Disk.size()-1));
        if (!Tape)
        {
            Reject("GF82/311/"+Disk);
            for (char C:std::string("3cd")) Reject(Disk.substr(0,Disk.size()-1)+C+'.');
        }
        for (int Pick=1;Pick<=2+Tape;++Pick)
        for (int Hz:{30,60,120}) for (bool Pause:{false,true})
        for (int Trial:{0,1,2,3})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.GiftOrder;auto& V=M.Motel.Gift;
            const int Before=Loads,Span=54*Hz/10;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
            };
            const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
            const auto Park=[&](double D){M.Auto.At={100.*(PosadkaLine::Venue.X+D),100.*PosadkaLine::Venue.Y,0.};};
            const auto Resume=[&](P Expected)
            {
                Key(K::BackSpace);
                assert(!V.Active() && M.GiftCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                M.Story.Lead=Hero::Tsarev;
                O={};B={};M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.LineOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                if (!M.ChapterRole()) Key(K::Tab);
                Key(K::E);
                assert(V.Now==Expected && V.Progress()==O && V.Tape==Tape && !V.T);
                ++Loads;
            };
            M.BeginChapters();
            assert(B.Page==82 && !O.Active());
            M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
            Park(0.);if (M.ChapterRole()) Key(K::Tab);
            Key(K::E);assert(!V.Active() && !M.ChapterRole());
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(!M.ChapterRole() && !V.Active());
            }
            Key(K::Tab);assert(M.ChapterRole());
            Park(PosadkaLine::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::M);
            Key(K::E);
            assert(V.Now==P::Entry && V.Tape==Tape && Read()==Disk);
            assert(V.Sample==Sample);
            if (Pause)
            {
                Wait(10*Hz);Key(K::R);assert(V.Now==P::Entry && !V.T);
                Wait(9*Hz+3);Resume(P::Entry);
            }
            Wait(12*Hz);assert(V.Now==P::Choice && O.Valid(B) && !O.Pick);
            if (Pause) Resume(P::Choice);
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::E,K::I);
            if (!Tape) {Key(K::Three);assert(V.Now==P::Choice);}
            Key(K::One,K::Two);assert(V.Now==P::Choice);
            Key(Digit(Pick));assert(O.Pick==Pick && V.Now==P::Source);
            if (Pause)
            {
                Wait(9*Hz+38*Hz/10);Key(K::E);assert(V.Matched && !O.Matched);
                Resume(P::Source);assert(!V.Matched);
                Wait(21*Hz+Span);assert(V.Ready());Key(K::Tab);
                assert(V.Now==P::Choice && !O.Pick && !O.Heard);
                Key(Digit(Pick));
            }
            const int Clicks=M.GiftClicks;
            Wait(9*Hz);
            const int Start=(352*Hz+99)/100,End=42*Hz/10;
            const int Press=Trial==0 ? Start-1:Trial==1 ? Start:Trial==2 ? End-1:End;
            for (int I=0;I<Span;++I)
            {
                assert(V.Now==P::Listen && V.Window()==(I>=Start && I<End && !(I>Press && Press>=Start)));
                if (I==Press) Key(K::E);
                else if (I==Start+1) Key(K::E,K::Tab);
                else if (I==Start+2) Key(K::E,K::One);
                else Key(K::None);
            }
            const bool Hit=Trial==1 || Trial==2;
            assert(V.Now==P::After && V.Matched==Hit && M.GiftClicks==Clicks+Hit);
            if (Pause) Resume(P::After);
            Wait(12*Hz);
            assert(V.Ready() && V.Heard && V.Matched==Hit && V.Pick==Pick);
            if (Pause) {Resume(P::After);Wait(12*Hz);}
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::G);
            const auto Old=Read();
            const bool Fail=Pause && Hz==60 && Trial==1;
            IFileManager::Get().FailMove=Fail;
            Key(K::E);IFileManager::Get().FailMove=false;
            if (Fail)
            {
                assert(Read()==Old && !M.ChapterWarning.IsEmpty());++Failed;
                M.SaveChapters();assert(Read()==Old);M.ChapterWarning.clear();
                O={};B={};M.BeginChapters();Key(K::E);assert(V.Now==P::After);
                Wait(12*Hz);Key(K::E);
            }
            assert(!V.Active() && !O.Active() && B.Page==83 && B.GiftBeat==Hit);
            assert(M.GiftCues.empty() && B.Friendship()==Base+Hit);
            const auto Saved=Read();assert(Saved==B.Encode() && Saved.size()<=128);
            assert(Saved[Saved.size()-2]==(Hit ? 'a':'1')+Pick-1);
            B={};M.BeginChapters();assert(B.Encode()==Saved && B.GiftBeat==Hit && B.Choice[82]==Pick);
            assert((std::string_view(B.Recall()).find("Утюг")!=std::string_view::npos)==Hit);
            Csv<<Hz<<','<<Tape<<','<<Sample<<','<<Pick<<','<<Pause<<','<<Press
               <<','<<Hit<<','<<Loads-Before<<','<<Saved.size()<<','<<B.Friendship()-Base<<'\n';
            Key(K::I);Key(K::BackSpace);
            assert(B.Page==82 && !B.GiftBeat && B.LotTape==Tape && Read()==Disk);
            Key(K::BackSpace);assert(B.Page==81 && !B.Road81);
            ++Runs;Matched+=Hit;
        }
    }
    Csv.close();assert(Csv.good());
    assert(Runs==240 && Loads==600 && Matched==120 && Failed==10);
    std::printf("Gift: %d runs, %d restores, %d matches, %d rejected, %d failed moves\n",
                Runs,Loads,Matched,Bad,Failed);
}
