// №83. Проверяем обе границы окна, возврат с каждого стыка и старый журнал.
void WharfRuns(const fs::path& Root)
{
    namespace X=PosadkaWharf;
    using P=X::Phase;
    FPaths::Root=(Root/"wharf83").string();
    assert(fs::create_directories(Root/"wharf83"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"wharf-runs.csv");
    Csv<<"hz,tape,sample,pick,interrupt,trial,driver,choice82,press_frame,signal,loads,bytes,trust_delta\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Matched=0;
    for (double T:{2.24999,2.25,2.25001,4.64999,4.65,4.65001})
    {
        X::Take V;V.Cut(P::Listen);V.T=T;V.Passed=true;
        const bool On=T>=2.25 && T<4.65;
        assert(V.Window()==On);V.Advance(.09,0,true);
        assert(V.Matched==On);
    }
    {
        X::Take V;V.Cut(P::Listen);V.Advance(6.,0,false,true);
        assert(V.Now==P::Listen && V.Repeated && !V.T && !V.Passed && V.PassAt<0.);
        V.Advance(6.,0,false);
        assert(V.Now==P::After && !V.Matched);
    }
    for (bool Tape:{false,true}) for (bool Sample:{false,true})
    {
        const auto Book=WharfReview::Book(Tape,Sample,1+int(Tape)+int(Sample));
        const auto Disk=Book.Encode();
        const int Base=Book.Friendship();
        auto Hut=Book;
        assert(Hut.Undo() && Hut.Page==82);
        const auto Reject=[&](std::string S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.WharfOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Bad;
        };
        for (const char* Part:{"WH83/","WH83/100:","WH83/113/","WH83/201/","WH83/020/","WH83/411/","WH83/101/","WH83/010/","WH83/1x0/","WH83/x00/"})
            Reject(Part+Disk);
        Reject("WH83/110/"+Hut.Encode());Reject("WH83/000/"+Disk+"x");
        Reject("WH83/210/"+Disk.substr(0,Disk.size()-1));
        if (!Tape)
        {
            Reject("WH83/311/"+Disk);
            for (char C:std::string("3cf")) Reject(Disk.substr(0,Disk.size()-1)+C+'.');
        }
        for (int Pick=1;Pick<=2+Tape;++Pick)
        for (int Hz:{30,60,120}) for (bool Pause:{false,true})
        for (int Trial:{0,1,2,3,4,5})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.WharfOrder;auto& V=M.Motel.Wharf;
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
            const auto Park=[&](double D){M.Auto.At={100.*(PosadkaWharf::Venue.X+D),100.*PosadkaWharf::Venue.Y,0.};};
            const auto Resume=[&](P Expected)
            {
                Key(K::BackSpace);
                assert(!V.Active() && M.WharfCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                const auto Driver=M.Story.Lead;
                O={};B={};M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.LineOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterRole() && Driver==M.Story.Lead);
                Key(K::E);
                assert(V.Now==Expected && V.Progress()==O && V.Tape==Tape && !V.T);
                ++Loads;
            };
            M.BeginChapters();
            assert(B.Page==83 && !O.Active());
            M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
            Park(0.);assert(M.ChapterRole());
            const auto Driver=M.Story.Lead;
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Driver && !V.Active());
            }
            if (Pause) {Key(K::Tab);assert(M.Story.Lead!=Driver && M.ChapterRole());}
            const auto Seat=M.Story.Lead;
            Park(PosadkaWharf::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::M);
            if (!Pause && Trial==0)
            {
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(!V.Active() && M.bWharfMissing && !O.Active() && Read()==Disk);
                Key(K::E);assert(V.Active() && !M.bWharfMissing);
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.WharfCues.empty() && !O.Active() && Read()==Disk);
            }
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
            if (Trial==5)
            {
                Key(K::BackSpace);Key(K::BackSpace);
                assert(!V.Active() && !O.Active() && !M.Chapters.Open && B.Page==83 && Read()==Disk);
                Key(K::E);Wait(12*Hz);
                assert(V.Now==P::Choice);
            }
            if (!Tape) {Key(K::Three);assert(V.Now==P::Choice);}
            Key(K::One,K::Two);assert(V.Now==P::Choice);
            Key(Digit(Pick));assert(O.Pick==Pick && V.Now==P::Source);
            if (Pause)
            {
                Wait(10*Hz);Key(K::Tab);Wait(2*Hz);Key(K::E);assert(V.Matched && !O.Matched);
                Resume(P::Source);assert(!V.Matched && !V.Passed);
                Wait(27*Hz+Span);assert(V.Ready());Key(K::Tab);
                assert(V.Now==P::Choice && !O.Pick && !O.Heard);
                Key(Digit(Pick));
            }
            const int Clicks=M.WharfClicks;
            Wait(9*Hz);
            const int Start=(225*Hz+99)/100,End=(465*Hz+99)/100;
            const int Press=Trial==0 ? Start-1:Trial==1 ? Start:Trial==2 ? End-1:Trial==3 ? End:Start;
            for (int I=0;I<Span;++I)
            {
                assert(V.Now==P::Listen && V.Window()==(Trial<4 && I>=Start && I<End && !(I>Press && Press>=Start)));
                if (I==6*Hz/5 && Trial<4) Key(K::Tab);
                else if (I==Press) Key(K::E,Trial==5 ? K::Tab:K::None);
                else if (I==Start+1) Key(K::E,K::Tab);
                else if (I==Start+2) Key(K::E,K::One);
                else Key(K::None);
            }
            const bool Hit=Trial==1 || Trial==2;
            const int Signal=Hit ? 2:Trial<4 ? 1:0;
            assert(V.Passed==(Trial<4) && M.Story.Lead==Seat);
            assert(V.Now==P::After && V.Matched==Hit && M.WharfClicks==Clicks+Hit);
            if (Trial==0)
            {
                const auto Checkpoint=Read();
                M.Pursuit.Stars=1;Key(K::E);
                assert(!V.Active() && M.WharfCues.empty() && !B.WharfSignal && M.Story.Lead==Seat);
                Key(K::E);assert(!V.Active() && Checkpoint==Read());
                M.Pursuit.Stars=0;Key(K::E);
                assert(V.Now==P::After && !V.T && V.Passed && !V.Matched);
            }
            if (Pause) Resume(P::After);
            Wait(18*Hz);
            assert(V.Ready() && V.Heard && V.Matched==Hit && V.Pick==Pick);
            if (Pause) {Resume(P::After);Wait(18*Hz);}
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
                Wait(18*Hz);Key(K::E);
            }
            assert(!V.Active() && !O.Active() && B.Page==84 && B.WharfSignal==Signal);
            assert(M.WharfCues.empty() && B.Friendship()==Base);
            const auto Saved=Read();assert(Saved==B.Encode() && Saved.size()<=128);
            assert(Saved[Saved.size()-2]==(Hit ? 'd':Signal ? 'a':'1')+Pick-1);
            B={};M.BeginChapters();assert(B.Encode()==Saved && B.WharfSignal==Signal && B.Choice[83]==Pick);
            auto Next=B;
            assert(Next.Record(1,true) && Next.Friendship()==Base+Hit);
            Csv<<Hz<<','<<Tape<<','<<Sample<<','<<Pick<<','<<Pause<<','<<Trial<<','
               <<(Seat==Hero::Utyug ? "Utug":"Tsarev")<<','<<int(Book.Choice[82])<<','<<Press
               <<','<<Signal<<','<<Loads-Before<<','<<Saved.size()<<','<<Next.Friendship()-Base<<'\n';
            Key(K::I);Key(K::BackSpace);
            assert(B.Page==83 && !B.WharfSignal && B.ScaleMark==Tape && Read()==Disk);
            Key(K::BackSpace);assert(B.Page==82 && !B.GiftBeat);
            ++Runs;Matched+=Hit;
        }
    }
    Csv.close();assert(Csv.good());
    assert(Runs==360 && Loads==900 && Matched==120 && Failed==10);
    std::printf("Wharf: %d runs, %d restores, %d matches, %d rejected, %d failed moves\n",
                Runs,Loads,Matched,Bad,Failed);
}
