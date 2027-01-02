// №66. Реальные методы контроллера, чтение и запись журнала в отдельном профиле.
void ScoreRuns(const fs::path& Root)
{
    namespace X=PosadkaScore;
    namespace H=PosadkaHeir;
    using P=X::Phase;
    FPaths::Root=(Root/"score66").string();
    assert(fs::create_directories(Root/"score66"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"score-runs.csv");
    Csv<<"hz,heir65,waiver,pass_first,help,tell66,loads,trust_before,trust_after,slot_bytes\n";
    int Runs=0,Restores=0,Bad=0,Failed=0;
    for (int Copy:{1,2,3}) for (bool Seal:{false,true})
    {
        auto River=AdvanceReview::Book(1);
        while (River.Page<65) assert(River.Record(1,true));
        River.CinemaCopy=Copy==1 ? 0:Copy;
        River.Waiver=Seal;
        auto Book=River;
        assert(Book.Record(Copy,true));
        const auto Disk=Book.Encode();
        for (const char* Prefix:{"S66/","S66/0000/","S66/1001/","S66/2100/","S66/3010/","S66/3300/",
            "S66/1020/","S66/3102/","S66/3000-","S66/4000/","S66/1x00/","S66/1111/"})
        {
            const auto Broken=Prefix+Disk;
            Store(Broken);
            APosadkaMode Invalid;Invalid.BeginChapters();
            assert(!Invalid.ChapterWarning.IsEmpty() && !Invalid.ScoreOrder.Active() && !Invalid.Chapters.Book.Page);
            Invalid.SaveChapters();assert(Read()==Broken);++Bad;
        }
        for (int Pick:{1,2})
        {
            auto After=Book;
            assert(After.Record(Pick,true));
            for (bool PassFirst:{false,true}) for (bool Auto:{false,true}) for (int Hz:{30,60,120})
            {
                Store(River.Encode());
                APosadkaMode M;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Score;
                auto& O=M.ScoreOrder;
                const int Start=Restores,Beat=12*Hz/5;
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
                const auto Watch=[&](){assert(V.Parts() && !V.T);Wait(V.Parts()*Beat);};
                const auto Restore=[&](P Phase,K Stop)
                {
                    const auto Old=O;
                    const auto File=Read();
                    assert(O.Valid(B) && File==O.Save(B,"") && File.size()<=128 && File.ends_with(Disk));
                    Key(Stop);assert(!V.Active() && M.ScoreCues.empty() && Read()==File);
                    O={};B={};M.Story.Lead=Hero::Tsarev;M.BeginChapters();
                    assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk && O==Old && !M.HeirOrder.Active());
                    assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                    BankChords(M,Hz,V,O);
                    Key(K::Tab);assert(!M.ChapterRole());
                    Key(K::BackSpace);assert(O.Active() && Read()==File && !M.Chapters.Open);
                    Key(K::Tab);assert(M.ChapterRole());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && V.Progress()==O && M.Motel.Number==66);
                    ++Restores;
                };
                // Завершаем №65 за Царёва на берегу. За рулём к боксу едет Утюг.
                M.Auto.At={100.*H::Venue.X,100.*H::Venue.Y,0.};
                M.Walker.At={100.*H::Meet.X,100.*H::Meet.Y,0.};M.Walker=true;
                Key(K::E);Wait(3*Beat);assert(M.Motel.Heir.Now==H::Phase::Desk);
                Key(K::E);Wait(Beat-1);Key(K::E);Wait(5*Beat);
                assert(M.Motel.Heir.Now==H::Phase::Choose);
                Key(Copy==1 ? K::One:Copy==2 ? K::Two:K::Three);Wait(5*Beat);
                assert(M.Motel.Heir.Ready() && M.HeirOrder.Valid(B));Key(K::E);
                assert(B.Page==66 && !M.HeirOrder.Active() && M.HeirCues.empty() && Read()==Disk);
                M.Walker=false;
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(!M.ChapterRole());Key(K::E);assert(!V.Active());
                Key(K::Tab,K::E);assert(!M.ChapterRole() && !V.Active());
                Key(K::Tab);assert(M.ChapterRole());
                M.Walker=true;Key(K::E);M.Walker=false;
                M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                BankChords(M,Hz,V,O);
                Key(K::E,K::R);Key(K::E,K::One);
                assert(M.MotelStarts==1 && !V.Active() && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(!V.Active() && M.bScoreMissing && M.ScoreCues.empty());
                Key(K::E);assert(V.Now==P::Entry && V.Copy==Copy && V.Waiver==Seal && !M.bScoreMissing);
                assert(std::string_view(V.Say().Id)==(Copy==1 ? "m66_voice":Copy==2 ? "m66_pocket":"m66_copy"));
                assert(std::string_view(V.Say(2).Id)==(Seal ? "m66_seal":"m66_sheet"));
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.ScoreCues.empty() && Read()==Disk);
                Key(K::E);Watch();assert(V.Now==P::Desk);
                BankChords(M,Hz,V,O);
                Key(K::Three);Key(K::One,K::Two);Key(K::E,K::Two);assert(V.Now==P::Desk);
                Key(K::Two);Watch();assert(V.Now==P::Miss && O.Missed);
                Restore(P::Desk,K::M);
                Key(K::R);assert(!O.Active() && Read()==Disk && V.Now==P::Entry);Watch();
                const auto Pass=[&]()
                {
                    Key(K::One);assert(V.Now==P::Pass);
                    assert(std::string_view(V.Say(2).Id)==(PassFirst ? "m66_show":"m66_sent"));
                    Watch();assert(O.Seen==(PassFirst ? 1:3));
                };
                if (PassFirst) {Pass();Restore(P::Desk,K::BackSpace);}
                // Слишком раннее E не засчитывается повторно в том же проходе.
                Key(K::Two);Key(K::E);assert(V.Pressed && !V.Hit);
                Wait(Beat-2);Key(K::E);Wait(Beat);
                assert(V.Now==P::Miss && O.Missed && !V.Hit);Watch();
                Restore(P::Desk,K::F6);
                Key(Auto ? K::Three:K::Two);assert(V.Now==P::Sweep && V.Assist==Auto);
                Wait(Beat-1);assert(V.Window() && !V.Hit);
                Key(Auto ? K::None:K::E);
                assert(V.Hit && !V.Window() && std::abs(V.Lock-2.4)<1.e-5);
                const auto Sounds=M.ScoreCues.size();
                Key(K::Tab,K::R);assert(V.Hit && M.ScoreCues.size()==Sounds);
                Wait(Beat-1);assert(V.Now==P::Joint && O.Missed);
                assert(std::string_view(V.Say(2).Id)==(PassFirst ? "m66_who":"m66_number"));
                Watch();assert(!O.Missed && O.Help==Auto && O.Seen==(PassFirst ? 3:2));
                if (!PassFirst) {Restore(P::Desk,K::BackSpace);Pass();}
                assert(V.Now==P::Plan && O.Seen==3);
                Restore(P::Plan,K::I);Watch();assert(V.Now==P::Choose);
                // Неудачный повтор не стирает уже осмотренный шов.
                const auto Collected=Read();
                Key(K::Tab);Key(K::Two);Watch();assert(V.Now==P::Miss && !V.Missed);
                Watch();Key(K::Tab);assert(V.Now==P::Choose && Read()==Collected);
                BankChords(M,Hz,V,O);
                Key(K::One,K::Two);Key(K::Three);Key(K::R,K::One);
                assert(V.Now==P::Choose && !O.Pick);
                Key(Pick==1 ? K::Two:K::One);Watch();assert(V.Ready() && O.Pick==3-Pick);
                Key(K::Tab);assert(V.Now==P::Choose && !O.Pick && Read()==Collected);
                Key(Pick==1 ? K::One:K::Two);assert(V.Now==P::Answer && O.Pick==Pick);
                Restore(P::Answer,K::PageDown);
                assert(std::string_view(V.Say().Id)==(Pick==1 ? "m66_call":"m66_down"));
                Watch();Key(K::E,K::Tab);Key(K::E,K::R);
                BankChords(M,Hz,V,O);
                assert(V.Ready() && M.ScoreCues.empty() && O.Pick==Pick && B.Page==66 && M.ChapterRole());
                if (Hz==60 && PassFirst && !Auto)
                {
                    // Сбой переименования при подтверждении. Продолжаем с прежнего файла.
                    const auto File=Read();
                    IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                    assert(!M.ChapterWarning.IsEmpty() && B.Page==67 && Read()==File);
                    M.SaveChapters();assert(Read()==File);
                    M.ChapterWarning.clear();B={};M.BeginChapters();
                    assert(B.Page==66 && M.ChapterRole() && O.Pick==Pick && O.Valid(B));
                    Key(K::E);assert(V.Now==P::Answer);Watch();assert(V.Ready());
                    ++Failed;
                }
                Key(K::E);
                assert(!V.Active() && !O.Active() && M.ScoreCues.empty() && M.ChapterWarning.IsEmpty());
                assert(B.Page==67 && M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
                assert(B.Friendship()==Book.Friendship()+(Pick==1 ? 1:-1));
                assert(B.History().GarageDollars==Book.History().GarageDollars);
                Csv<<Hz<<','<<Copy<<','<<Seal<<','<<PassFirst<<','<<Auto<<','<<Pick<<','<<Restores-Start
                   <<','<<Book.Friendship()<<','<<B.Friendship()<<','<<Read().size()<<'\n';
                Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
                assert(B.Page==66 && !O.Active() && Read()==Disk);
                Key(K::I);Key(K::E);Watch();Key(K::One);Watch();
                Key(K::BackSpace);assert(!V.Active() && O.Seen==1);
                Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                ++Runs;
            }
        }
    }
    assert(Runs==144 && Restores==720 && Bad==72 && Failed==12 && Csv.good());
    std::printf("Score: %d runs, %d restores, %d malformed journals, %d save failures\n",Runs,Restores,Bad,Failed);
}
