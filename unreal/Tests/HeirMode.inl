// №65. Сохраняем реальные действия контроллера и восстанавливаем с диска.
void HeirRuns(const fs::path& Root)
{
    namespace X=PosadkaHeir;
    using P=X::Phase;
    FPaths::Root=(Root/"heir65").string();
    assert(fs::create_directories(Root/"heir65"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"heir-runs.csv");
    Csv<<"hz,copy,choice,help,loads,trust_before,trust_after,slot_bytes\n";
    int Runs=0,Restores=0,Bad=0;
    for (int Copy:{0,1,2,3})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<65) assert(Book.Record(1,true));
        Book.CinemaCopy=Copy;
        const auto Disk=Book.Encode();
        for (const char* Prefix:{"H65/","H65/0000/","H65/1111/","H65/0021/","H65/1002/",
            "H65/110x/","H65/1000-","H65/3000/","H65/0201/","H65/0100/"})
        {
            const auto Broken=Prefix+Disk;
            Store(Broken);
            APosadkaMode Invalid;Invalid.BeginChapters();
            assert(!Invalid.ChapterWarning.IsEmpty() && !Invalid.HeirOrder.Active() && !Invalid.Chapters.Book.Page);
            Invalid.SaveChapters();assert(Read()==Broken);++Bad;
        }
        for (int Pick=1;Pick<=Book.OptionsNow().Count();++Pick) for (bool Auto:{false,true})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Disk);
                APosadkaMode M;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Heir;
                auto& O=M.HeirOrder;
                const int Start=Restores;
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
                const auto Watch=[&](){assert(V.Parts());Wait(V.Parts()*12*Hz/5);};
                const auto Restore=[&](P Phase,K Stop)
                {
                    const auto Before=O;
                    const auto File=Read();
                    assert(Before.Valid(B) && File==O.Save(B,"") && File.size()<=128);
                    Key(Stop);assert(!V.Active() && M.HeirCues.empty() && Read()==File);
                    BankChords(M,Hz,V,O);
                    assert(Read()==File);
                    O={};B={};M.BeginChapters();
                    assert(B.Encode()==Disk && O==Before);
                    M.Walker=false;Key(K::I);assert(!M.Chapters.Open);M.Walker=true;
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
                // Мимо стыка, встречное направление, погоня и тихий ход без шутки.
                M.HeirBump={};M.Auto.At={-27500.,-31000.,0.};
                M.Auto.Speed.X=1200.;Key(K::None);
                M.Auto.Speed.X=-500.;Key(K::None);
                M.Auto.Speed.X=-1200.;M.Auto.At.Y+=900.;Key(K::None);M.Auto.At.Y-=900.;
                M.Pursuit.Stars=3;Key(K::None);M.Pursuit.Stars=0;
                assert(!M.HeirBump.Shown);
                Key(K::Tab);Key(K::None);assert(!M.HeirBump.Shown);
                Key(K::Tab);Key(K::None);assert(M.HeirBump.Left>2.3 && Read()==Disk);
                M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;Key(K::None);
                assert(M.HeirBump.Shown && M.HeirBump.Left==0.);
                M.Auto.Speed.X=0.;
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                M.Walker.At={100.*X::Meet.X,100.*X::Meet.Y,0.};
                Locked();
                Key(K::E);assert(!V.Active());
                Key(K::Tab);assert(!M.ChapterRole());M.Walker=true;
                Key(K::E);assert(!V.Active());M.Walker=false;Key(K::Tab);
                assert(M.ChapterRole());M.Walker=true;
                M.Auto.At.X-=221.;Key(K::E);M.Auto.At.X+=221.;
                M.Walker.At.Y-=70.;Key(K::E);M.Walker.At.Y+=70.;
                M.Walker.At.X-=156.;Key(K::E);M.Walker.At.X+=156.;
                M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                // Возврат false передал бы Tab следующему обработчику TickDuo.
                M.User.Key=K::E;
                for (K Chord:{K::Tab,K::One,K::R})
                {
                    M.User.Chord=Chord;
                    assert(M.TickChapters(1.f/Hz));
                    assert(!V.Active() && M.ChapterRole() && Read()==Disk);
                }
                M.User.Key=M.User.Chord=K::None;
                Locked();
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(M.bHeirMissing && !V.Active() && M.HeirCues.empty());
                Key(K::E);assert(V.Now==P::Entry && !M.bHeirMissing && V.Copy==Copy);
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && Read()==Disk && M.HeirCues.empty());
                Key(K::E);Watch();assert(V.Now==P::Desk);
                Key(K::One);assert(V.Now==P::Desk);
                Key(K::E);Key(K::E);Wait(24*Hz/5-1);
                assert(V.Now==P::Miss && O.Missed);
                Restore(P::Desk,K::M);
                Key(K::E);Key(K::R);assert(!O.Active() && Read()==Disk);
                Watch();Key(K::E);Watch();assert(V.Now==P::Miss && V.Missed);Watch();
                Key(Auto ? K::One:K::E);
                Wait(12*Hz/5-4);
                BankChord(M,Hz,V,O,K::E,K::R);
                BankChord(M,Hz,V,O,K::E,K::Enter);
                BankChord(M,Hz,V,O,K::E,K::BackSpace);
                assert(V.Window() && !V.Pressed);
                Key(Auto ? K::None:K::E);
                assert(V.Hit && std::abs(V.Lock-2.4)<1.e-5);
                const auto Cues=M.HeirCues.size();
                Key(K::R,K::Tab);assert(V.Now==P::Play && V.Hit && M.HeirCues.size()==Cues);
                Wait(12*Hz/5-1);assert(V.Now==P::Found && V.Heard && V.Help==Auto);
                Watch();assert(V.Now==P::Choose);
                Key(K::Tab);Key(K::E);Watch();assert(V.Now==P::Miss && V.Heard && !V.Missed);
                Watch();Key(K::Tab);assert(V.Now==P::Choose);
                Restore(P::Choose,K::BackSpace);
                Locked();
                Key(K::One,K::Two);Key(K::R,K::One);assert(!O.Pick);
                if (Copy!=3) {Key(K::Three);assert(V.Now==P::Choose && !V.Pick);}
                Key(Choice);assert(V.Now==P::Copying && O.Pick==Pick);
                Watch();assert(V.Now==P::Call);
                Restore(P::Copying,K::F6);
                Watch();Watch();assert(V.Ready() && B.Page==65);
                Key(K::Tab);assert(!O.Pick && V.Now==P::Choose);
                Key(Choice);Watch();Watch();Restore(P::Copying,K::I);
                Watch();Watch();Key(K::E,K::Tab);assert(V.Ready() && O.Pick==Pick);
                Locked();
                Key(K::E);
                auto After=Book;assert(After.Record(Pick,true));
                assert(!V.Active() && !O.Active() && Read()==After.Encode() && Read()==B.Encode());
                assert(B.Page==66 && !M.ChapterRole() && B.CinemaCopy==Copy && M.HeirCues.empty());
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected && B.Friendship()==Book.Friendship()+int(Pick==3));
                Csv<<Hz<<','<<Copy<<','<<Pick<<','<<Auto<<','<<Restores-Start<<','<<Book.Friendship()
                   <<','<<B.Friendship()<<','<<Read().size()<<'\n';
                M.Walker=false;
                Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
                assert(B.Page==65 && !O.Active() && B.Encode()==Disk);
                Key(K::I);M.Walker=true;Key(K::E);Watch();Key(K::E);Watch();
                Key(K::BackSpace);assert(O.Active());M.Walker=false;
                Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                ++Runs;
            }
        }
    }
    assert(Runs==54 && Restores==216 && Bad==40);
    std::printf("Heir: %d runs, %d restores, %d malformed journals\n",Runs,Restores,Bad);
}
