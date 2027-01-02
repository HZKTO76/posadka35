// №71. Журнал на диске и настоящие методы режима глав. Камера и пилот из ChapterMode.
void RelayRuns(const fs::path& Root)
{
    namespace X=PosadkaRelay;
    using P=X::Phase;
    FPaths::Root=(Root/"relay71").string();
    assert(fs::create_directories(Root/"relay71"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Button=[](int Band){assert(Band>=1 && Band<=3);return Band==1 ? K::One:Band==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"relay-runs.csv");
    Csv<<"hz,city,told,notice,stub,code,method,pick,radio_mark,window72_ms,loads,slot_bytes\n";
    int Runs=0,Loads=0,Bad=0,Failed=0;
    for (int Plan=1;Plan<=6;++Plan)
    {
        const bool City=Plan%2, Told=Plan<=3;
        const int Code=1+int(!City)+int(!Told);
        auto Book=MidnightReview::Book(Told ? Plan==2 ? 2:1:Plan==5 ? 3:4);
        assert(Book.Record(City ? 1:2,true));
        Book.ShowNotice=(Plan-1)%3;
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.RelayOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Prefix:{"R71/","R71/00000/","R71/11011/","R71/10110/","R71/10002/",
            "R71/11001/","R71/11113/","R71/12101/","R71/11100-","R71/100x0/"})
            Reject(Prefix+Disk);
        Reject("R71/10000/"+MidnightReview::Book(1).Encode());
        for (int Method:{1,2,3}) for (int Pick:{1,2}) for (int Hz:{30,60,120})
        {
            auto After=Book;
            assert(After.Record(Pick,true));
            After.RadioMark=Method!=3;
            const int Cue=Book.FlightStub ? 350:Method==3 ? 650:500;
            const int Start=Loads,Beat=12*Hz/5;
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Relay;
            auto& O=M.RelayOrder;
            const auto Load=[&]()
            {
                O={};B={};
                M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(B.Encode()==Disk && M.ChapterWarning.IsEmpty() && !M.MidnightOrder.Active());
                assert(!B.RadioMark && B.ShowNotice==Book.ShowNotice && B.FlightStub==Book.FlightStub);
                assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);
            };
            const auto Restore=[&]()
            {
                const auto Was=O;
                assert(!V.Active() && M.RelayCues.empty());
                assert(O.Valid(B) && Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Utyug;Load();
                assert(O==Was);++Loads;
            };
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const bool Active=V.Active();
                const auto Pos=M.Auto.At;
                if (!M.TickChapters(1.f/Hz))
                {
                    assert(!Active && !V.Active());M.TickDuo();
                }
                M.User.Key=M.User.Chord=K::None;
                assert(Pos.X==M.Auto.At.X && Pos.Y==M.Auto.At.Y && Pos.Z==M.Auto.At.Z);
                assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
            const auto Watch=[&](){assert(V.Parts() && !V.T);Wait(V.Parts()*Beat);};
            Load();
            M.Auto.At={100.*PosadkaMidnight::Venue.X,100.*PosadkaMidnight::Venue.Y,0.};
            Key(K::E);
            M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            Key(K::Tab);assert(!M.ChapterRole());Key(K::E);Key(K::E,K::Tab);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=true;Key(K::Tab);assert(M.ChapterRole());
            M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
            M.Steady=false;Key(K::E);M.Steady=true;
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
            M.Walker=true;Key(K::E);M.Walker=false;
            M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
            M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
            BankChords(M,Hz,V,O);
            for (K Leave:{K::F,K::G,K::M,K::F6,K::PageDown,K::I})
                for (K Other:{K::E,K::Tab,K::BackSpace,K::R})
                    BankChord(M,Hz,V,O,Leave,Other);
            assert(!M.MotelStarts && !V.Active() && Read()==Disk);
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bRelayMissing && M.RelayCues.empty());
            Key(K::E);assert(V.Now==P::Entry && !M.bRelayMissing && V.Code==Code);
            Wait(4*Beat-1);Key(K::M);assert(!V.Active() && !O.Active() && Read()==Disk);
            Key(K::E);assert(V.City==City && V.Told==Told && V.Notice==B.ShowNotice);
            Watch();assert(V.Now==P::Dial && O.Entered);
            BankChords(M,Hz,V,O);assert(V.Now==P::Dial);
            Key(Button(Code));Wait(Hz);M.Camera=false;Key(K::None);M.Camera=true;
            Restore();
            M.Auto.At.Y-=500.;Key(K::E);assert(!V.Active());M.Auto.At.Y+=500.;
            Key(K::E);assert(V.Now==P::Dial);
            Key(Button(Code));Key(K::R);assert(V.Now==P::Entry && !O.Active() && Read()==Disk);
            Watch();
            if (Method!=1)
            {
                Key(Button(1+Code%3));
                assert(V.Now==P::Listen && V.Band!=Code);
                if (Method==2) {Wait(9*Hz/5-1);assert(!V.Window());Key(K::E);}
                else Wait(3*Hz);
                assert(V.Now==P::Miss && O.Missed && !O.Locked);
                Wait(Beat-1);Key(K::Tab);assert(V.CanRetry() && M.ChapterRole());
                Key(K::BackSpace);Restore();Key(K::E);assert(V.Now==P::Miss);Watch();
                BankChords(M,Hz,V,O);assert(V.Now==P::Miss && M.ChapterRole());
                if (Method==2) {Key(K::E);assert(V.Now==P::Dial);}
            }
            if (Method==3)
            {
                Key(K::Tab);assert(V.Auto && V.Band==Code && M.ChapterRole());
                Wait(9*Hz/5-1);assert(!V.Locked);Key(K::None);
            }
            else
            {
                Key(Button(Code));assert(V.Now==P::Listen && !V.Auto && V.Band==Code);
                Wait(Method==1 ? 8*Hz/5:2*Hz);
                assert(V.Window());Key(K::E);
            }
            assert(V.Now==P::Find && O.Locked && O.Assisted==(Method==3) && M.ChapterRole());
            Wait(Beat);Key(K::I);Restore();Key(K::E);
            assert(V.Now==P::Find && V.Band==Code);Watch();assert(V.Now==P::Choose);
            BankChords(M,Hz,V,O);Key(K::Three);assert(V.Now==P::Choose);
            Key(Button(3-Pick));Watch();assert(V.Ready() && B.Page==71);
            Key(K::Tab);assert(V.Now==P::Choose && !O.Pick && M.ChapterRole());
            Key(Button(Pick));Wait(6*Beat-1);Key(K::BackSpace);Restore();
            Key(K::E);assert(V.Now==P::Answer && O.Pick==Pick);Watch();
            BankChords(M,Hz,V,O);assert(V.Ready() && M.RelayCues.empty() && B.Page==71);
            M.Camera=false;Key(K::E);M.Camera=true;
            Restore();Key(K::E);Watch();assert(V.Ready());
            if (Hz==60)
            {
                const auto Prev=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(!M.ChapterWarning.IsEmpty() && B.Encode()==After.Encode());
                M.SaveChapters();assert(Read()==Prev);
                M.ChapterWarning.clear();Load();assert(O.Pick==Pick && O.Locked);
                Key(K::E);Watch();assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(!V.Active() && !O.Active() && M.RelayCues.empty() && M.ChapterWarning.IsEmpty());
            assert(B.Page==72 && !M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
            assert(std::abs(M.Chapters.CueStart()*1000.-Cue)<1.e-6);
            Csv<<Hz<<','<<City<<','<<Told<<','<<B.ShowNotice<<','<<B.FlightStub<<','<<Code<<','
               <<Method<<','<<Pick<<','<<B.RadioMark<<','<<Cue<<','<<Loads-Start<<','<<Read().size()<<'\n';
            Key(K::Tab);assert(M.ChapterRole());Key(K::I);assert(M.Chapters.Open);
            Key(K::Enter);assert(M.Chapters.Running());
            Wait(Hz/2);Key(K::E);
            if (Cue>500) {assert(B.Page==72);Wait(Hz/5);Key(K::E);}
            assert(B.Page==73 && B.First(72) && B.RadioMark==After.RadioMark);
            assert(B.OptionsNow().Count()==(!City && Book.ShowNotice ? 2:1));
            Key(K::BackSpace);assert(B.Page==72 && Read()==After.Encode());
            Key(K::BackSpace);assert(B.Page==71 && !B.RadioMark && Read()==Disk);
            Key(K::I);Key(K::Tab);assert(M.ChapterRole());Key(K::E);Watch();
            Key(K::BackSpace);assert(O.Active() && !V.Active());
            Key(K::Tab);Key(K::BackSpace);assert(!M.ChapterRole() && O.Active() && Read()==O.Save(B,""));
            Key(K::Tab);Key(K::BackSpace);
            assert(!O.Active() && Read()==Disk && B.Page==71);++Runs;
        }
    }
    assert(Runs==108 && Loads==504 && Bad==66 && Failed==36 && Csv.good());
    std::printf("Relay: %d runs, %d restores, %d malformed journals, %d save failures\n",Runs,Loads,Bad,Failed);
}
