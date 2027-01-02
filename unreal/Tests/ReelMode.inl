// №80. Оба окна, прерывания у каждого стыка, откат через №79.
void ReelRuns(const fs::path& Root)
{
    namespace X=PosadkaReel;
    using P=X::Phase;
    FPaths::Root=(Root/"reel80").string();
    assert(fs::create_directories(Root/"reel80"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"reel-runs.csv");
    Csv<<"hz,stub,pick,interrupt,find,photo,find_frame,photo_frame,letter_ok,order_ok,loads,bytes,trust_delta\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Joint=0,Photos=0,Letters=0;
    for (P Phase:{P::Search,P::Flash})
    {
        const double Start=Phase==P::Flash ? 1.2:1.;
        for (double T:{Start-.00001,Start,Start+.00001,Start+.79999,Start+.8,Start+.80001})
        {
            X::Take V;V.Cut(Phase);V.T=T;
            const bool On=T>=Start && T<Start+.8;
            assert(V.Window()==On);V.Advance(.09,0,true);
            assert((Phase==P::Search ? V.Caught:V.Shot)==On);
        }
        X::Take V;V.Cut(Phase);V.Advance(3.,0,false);
        assert(V.Now==Phase && V.Repeated && !V.T);
        V.Advance(3.7,0,false);
        assert(V.Now!=Phase && !V.Caught && !V.Shot);
    }
    for (bool Stub:{false,true})
    {
        const auto Book=ReelReview::Book(Stub);
        const auto Disk=Book.Encode();
        const int Base=Book.Friendship();
        auto Hut=Book;
        assert(Hut.Undo() && Hut.Page==79);
        const auto Reject=[&](std::string S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.ReelOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Bad;
        };
        for (const char* Part:{"RL80/","RL80/10:","RL80/42/","RL80/20","RL80/02/","RL80/1x/","RL80/x0/"})
            Reject(Part+Disk);
        Reject("RL80/10/"+Hut.Encode());Reject("RL80/00/"+Disk+"x");
        Reject("RL80/20/"+Disk.substr(0,Disk.size()-1));
        if (!Stub)
        {
            Reject("RL80/31/"+Disk);
            for (char C:std::string("3ilo")) Reject(Disk.substr(0,Disk.size()-1)+C+'.');
        }
        for (int Pick=1;Pick<=2+Stub;++Pick)
        for (int Hz:{30,60,120}) for (bool Pause:{false,true})
        for (int Find:{0,1,2,3}) for (int Snap:{0,1,2,3})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.ReelOrder;auto& V=M.Motel.Reel;
            const int Before=Loads,Span=36*Hz/10;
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
            const auto Park=[&](double D){M.Auto.At={100.*(X::Venue.X+D),100.*X::Venue.Y,0.};};
            const auto Resume=[&](P Expected)
            {
                Key(K::BackSpace);
                assert(!V.Active() && M.ReelCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                M.Story.Lead=Hero::Utyug;
                O={};B={};M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.HaltOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                if (!M.ChapterRole()) Key(K::Tab);
                Key(K::E);
                assert(V.Now==Expected && V.Progress()==O && V.Stub==Stub && !V.T);
                ++Loads;
            };
            const auto Try=[&](P Phase,int Trial)
            {
                assert(V.Now==Phase && !V.T);
                const int Start=Phase==P::Search ? Hz:12*Hz/10,End=Start+8*Hz/10;
                const int Press=Trial==0 ? Start-1:Trial==1 ? Start:Trial==2 ? End-1:End;
                for (int I=0;I<Span;++I)
                {
                    assert(V.Now==Phase && V.Window()==(I>=Start && I<End && !(I>Press && Press>=Start)));
                    if (I==Press) Key(K::E);
                    else if (I==Start+1) Key(K::E,K::Tab);
                    else if (I==Start+2) Key(K::E,K::One);
                    else Key(K::None);
                }
                return Press;
            };
            M.BeginChapters();
            assert(B.Page==80 && !O.Active());
            M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
            Park(0.);if (M.ChapterRole()) Key(K::Tab);
            Key(K::E);assert(!V.Active() && !M.ChapterRole());
            Key(K::Tab);assert(M.ChapterRole());
            Park(X::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::M);
            Key(K::E);
            assert(V.Now==P::Entry && V.Stub==Stub && Read()==Disk);
            if (Pause)
            {
                Wait(10*Hz);Key(K::R);assert(V.Now==P::Entry && !V.T);
                Wait(9*Hz+3);Resume(P::Entry);
            }
            Wait(9*Hz);
            const int FindAt=Try(P::Search,Find);
            const bool Found=Find==1 || Find==2,Shot=Snap==1 || Snap==2;
            assert(V.Now==P::Choice && O.Valid(B) && O.Caught==Found && !O.Pick);
            if (Pause) Resume(P::Choice);
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::E,K::I);
            if (!Stub) {Key(K::Three);assert(V.Now==P::Choice);}
            Key(K::One,K::Two);assert(V.Now==P::Choice);
            Key(Digit(Pick));assert(O.Pick==Pick && V.Now==P::Source);
            if (Pause)
            {
                Wait(9*Hz+13*Hz/10);Key(K::E);assert(V.Shot);
                Resume(P::Source);assert(!V.Shot);
                Wait(21*Hz+Span);assert(V.Ready());Key(K::Tab);
                assert(V.Now==P::Choice && !O.Pick && O.Caught==Found);
                Key(Digit(Pick));
            }
            const int Clicks=M.ReelClicks;
            Wait(9*Hz);
            const int ShotAt=Try(P::Flash,Snap);
            assert(V.Now==P::After && V.Shot==Shot && M.ReelClicks==Clicks+Shot);
            Wait(12*Hz);
            assert(V.Ready() && V.Caught==Found && V.Shot==Shot && V.Pick==Pick);
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::G);
            const auto Old=Read();
            const bool Fail=Pause && Hz==60 && Snap==0;
            IFileManager::Get().FailMove=Fail;
            Key(K::E);IFileManager::Get().FailMove=false;
            if (Fail)
            {
                assert(Read()==Old && !M.ChapterWarning.IsEmpty());++Failed;
                M.SaveChapters();assert(Read()==Old);M.ChapterWarning.clear();
                O={};B={};M.BeginChapters();Key(K::E);assert(V.Now==P::Source);
                Wait(21*Hz+Span);Key(K::E);
            }
            assert(!V.Active() && !O.Active() && B.Page==81 && B.LetterIntact==Found && B.ExitOrder==Shot);
            assert(M.ReelCues.empty() && B.Friendship()==Base+(Pick==3));
            const auto Saved=Read();assert(Saved==B.Encode() && Saved.size()<=128);
            B={};M.BeginChapters();assert(B.Encode()==Saved && B.LetterIntact==Found && B.ExitOrder==Shot);
            for (int Way:{1,2})
            {
                const bool Hint=Way==1 ? Shot:Found;
                const auto Has=[](std::string_view Line,const char* Part){return Line.find(Part)!=std::string_view::npos;};
                assert(Has(B.OptionsNow().Label(Way),Way==1 ? "поста 3":"Антона")==Hint);
                auto Next=B;assert(Next.Record(Way,true) && Next.Page==82);
                X::Reading Check;assert(Check.Decode(Next.Encode()));
                assert(Has(Check.Recall(),Way==1 ? "Шлагбаум":"просил Антон")==Hint);
                assert(Check.Undo() && Check.Encode()==Saved);
            }
            Csv<<Hz<<','<<Stub<<','<<Pick<<','<<Pause<<','<<Find<<','<<Snap<<','<<FindAt<<','<<ShotAt
               <<','<<Found<<','<<Shot<<','<<Loads-Before<<','<<Saved.size()<<','<<B.Friendship()-Base<<'\n';
            Key(K::I);Key(K::BackSpace);
            assert(B.Page==80 && !B.LetterIntact && !B.ExitOrder && B.SteadyLift==Stub && Read()==Disk);
            Key(K::BackSpace);assert(B.Page==79 && !B.SteadyLift);
            ++Runs;Letters+=Found;Photos+=Shot;Joint+=Pick==3;
        }
    }
    Csv.close();assert(Csv.good());
    assert(Runs==480 && Loads==720 && Joint==96 && Failed==20 && Photos==240 && Letters==240);
    std::printf("Reel: %d runs, %d restores, %d photos, %d letters, %d joint, %d rejected, %d failed moves\n",
                Runs,Loads,Photos,Letters,Joint,Bad,Failed);
}
