// №64. Подлинный обработчик главы и диск, замены машины, клавиатуры и камеры.
void CinemaRuns(const fs::path& Root)
{
    namespace X=PosadkaCinema;
    using P=X::Phase;
    FPaths::Root=(Root/"cinema64").string();
    assert(fs::create_directories(Root/"cinema64"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"cinema-runs.csv");
    Csv<<"hz,concert,utug_first,copy,assist,clean,loads,roma_choices,bytes\n";
    int Runs=0,Restores=0,Bad=0,Help=0,Pairs=0;
    for (int Sale:{1,2,3}) for (bool Mic:{false,true})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<63) assert(Book.Record(1,true));
        Book.TicketStub=true;
        assert(Book.Record(Sale,true));Book.SharedMic=Mic;
        const auto Disk=Book.Encode();
        for (const char* Prefix:{"C64/","C64/00000/","C64/30030/","C64/33220/","C64/31x10/",
            "C64/11011/","C64/20130/","C64/32101/","C64/33030-","C64/10009/","C64/13000/"})
        {
            const auto Broken=Prefix+Disk;
            Store(Broken);
            APosadkaMode Invalid;Invalid.BeginChapters();
            assert(!Invalid.ChapterWarning.IsEmpty() && !Invalid.CinemaOrder.Active() && !Invalid.Chapters.Book.Page);
            Invalid.SaveChapters();assert(Read()==Broken);++Bad;
        }
        for (bool Other:{false,true}) for (int Pick:{1,2,3}) for (bool Auto:{false,true})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Disk);
                APosadkaMode M;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Cinema;
                auto& O=M.CinemaOrder;
                const int Start=Restores;
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
                const auto Watch=[&](){assert(V.Parts() && V.Now!=P::Play);Wait(V.Parts()*12*Hz/5);};
                const auto Restore=[&](P Phase,K Stop)
                {
                    const auto Before=O;
                    const auto File=Read();
                    assert(Before.Valid(B) && File==O.Save(B,"") && File.size()<=128);
                    Key(Stop);assert(!V.Active() && M.CinemaCues.empty() && Read()==File);
                    BankChords(M,Hz,V,O);
                    assert(Read()==File);
                    O={};B={};M.BeginChapters();
                    assert(B.Encode()==Disk && O==Before);
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && V.Progress()==O);
                    ++Restores;
                };
                const auto Choice=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
                const auto Locked=[&]()
                {
                    BankChords(M,Hz,V,O);
                    for (K Leave:{K::F,K::G,K::M,K::F6,K::PageDown,K::I})
                        for (K OtherKey:{K::E,K::Tab,K::BackSpace,K::R})
                            BankChord(M,Hz,V,O,Leave,OtherKey);
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                if (Other) Key(K::Tab);
                const auto Driver=M.Story.Lead;
                assert(Other==(Driver==Hero::Utyug));
                M.Auto.At.Y-=221.;Key(K::E);M.Auto.At.Y+=221.;
                M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Walker=true;Key(K::E);M.Walker=false;M.Steady=false;Key(K::E);M.Steady=true;
                Key(K::E,K::One);assert(!V.Active() && Read()==Disk);
                Locked();
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(M.bCinemaMissing && !V.Active() && M.CinemaCues.empty());
                Key(K::E);assert(V.Now==P::Entry && V.Friend==Other && V.Shared==(Mic || Sale==3));
                M.Camera=false;Key(K::None);M.Camera=true;assert(!V.Active() && Read()==Disk);
                Key(K::E);Key(K::R);Watch();assert(V.Now==P::Desk);
                Locked();
                Key(K::One);Key(K::E,K::Tab);Key(K::Three);assert(!O.Active() && V.Now==P::Desk);
                Key(K::E);assert(V.Now==P::Play);
                Key(K::E,K::One);assert(!V.Hit);
                Wait(24*Hz/5-1);assert(V.Now==P::Miss && O.Missed==V.Bit());
                Restore(P::Desk,K::BackSpace);
                Key(K::BackSpace);Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                Key(K::E);Watch();
                const auto Find=[&](bool Assisted)
                {
                    const int Bit=V.Bit(),Prior=V.Seen;
                    const int Centre=Hz*(V.Friend ? 18:6)/5;
                    Key(Assisted ? K::One:K::E);
                    assert(V.Now==P::Play && V.Assist==Assisted && M.CinemaCues.size()==1);
                    Wait(Centre-4);
                    BankChord(M,Hz,V,O,K::E,K::R);
                    BankChord(M,Hz,V,O,K::E,K::Enter);
                    BankChord(M,Hz,V,O,K::E,K::BackSpace);
                    assert(V.Window() && !V.Pressed);
                    Key(Assisted ? K::None:K::E);
                    assert(V.Hit && V.Seen==Prior && M.CinemaCues.size()==2);
                    Wait(Hz*24/5-Centre-1);
                    assert(V.Now==P::Play && V.Seen==Prior && M.CinemaCues.size()==2);
                    Key(K::None);assert(V.Now==P::Found && O.Seen==(Bit|Prior) && !O.Missed);
                    Watch();assert(V.Now==P::Desk && M.CinemaCues.empty());
                };
                if (Auto)
                {
                    Key(K::E);Wait(24*Hz/5);assert(V.Now==P::Miss);Watch();
                }
                Find(Auto);
                assert(O.Clean==(Auto ? 0:V.Bit()));
                Key(K::Tab);assert(V.Friend!=Other && M.Story.Lead==Driver);
                Key(K::E);Wait(Hz);Restore(P::Desk,K::F6);
                assert(V.Friend!=Other && O.Seen==(Other ? 2:1));
                Find(false);Restore(P::Desk,K::M);
                if (Auto)
                {
                    Key(K::Three);assert(!V.Pick && V.Now==P::Desk);
                    if (Pick==3) {Key(K::Tab);Find(false);}
                }
                Locked();
                const auto AtDesk=Read();
                for (auto Mix:{K::Tab,K::E,K::One})
                {
                    Key(K::R,Mix);
                    assert(V.Now==P::Desk && O.Seen==3 && Read()==AtDesk);
                }
                Key(K::One,K::Two);assert(!O.Pick);
                Key(Choice);assert(V.Now==P::Export && O.Pick==Pick);
                Restore(P::Export,K::I);Watch();assert(V.Ready());
                Key(K::Tab);assert(V.Now==P::Desk && !O.Pick && O.Seen==3);
                const int Clean=O.Clean;
                Key(Choice);Watch();Key(K::E,K::Tab);assert(V.Ready());
                Locked();
                Key(K::E);assert(!V.Active() && !O.Active() && M.CinemaCues.empty());
                assert(M.Story.Lead==Driver && B.Page==65 && B.CinemaCopy==Pick && B.Encode()==Read());
                Key(K::I);assert(M.Chapters.Open && M.ChapterRole()==!Other && *B.Recall());Key(K::I);
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read() && M.ChapterWarning.IsEmpty());
                X::Reading Result;
                assert(Result.Decode(Read()) && Result.CinemaCopy==Pick && Result.SharedMic==Mic);
                assert(Result.OptionsNow().Count()==(Pick==3 ? 3:2));
                assert(Result.Undo() && Result.Encode()==Disk && !Result.CinemaCopy);
                Csv<<Hz<<','<<Disk[Disk.size()-2]<<','<<Other<<','<<Pick<<','<<Auto<<','<<Clean<<','
                    <<Restores-Start<<','<<B.OptionsNow().Count()<<','<<Read().size()<<'\n';
                ++Runs;Pairs+=Pick==3;Help+=Auto;
            }
        }
    }
    assert(Runs==216 && Pairs==72 && Restores==864 && Bad==66 && Help==108);
    std::printf("Cinema: %d runs, %d synced, %d with assist, %d restores, %d malformed journals\n",
        Runs,Pairs,Help,Restores,Bad);
}
