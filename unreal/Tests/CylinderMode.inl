// №61. Тиковый обработчик из игры, вождение по оси кольца, журнал на диске.
void CylinderRuns(const fs::path& Root)
{
    namespace X=PosadkaCylinder;
    using X::Event;
    FPaths::Root=(Root/"film61").string();
    assert(fs::create_directories(Root/"film61"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"cylinder-runs.csv");
    Csv<<"hz,knock,rent_first,own_frames,rent_frames,clip,dollars,choices,bytes\n";
    int Loads=0,Protected=0,Passed=0,Conflicts=0,Tails=0;
    for (bool Echo:{false,true})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<61) assert(Book.Record(1,true));
        Book.SuiteKnock=Echo;
        const auto Disk=Book.Encode();
        const auto Protect=[&](const std::string& Text)
        {
            Store(Text);APosadkaMode Broken;Broken.BeginChapters();
            assert(!Broken.ChapterWarning.IsEmpty() && !Broken.CylinderOrder.Active());
            Broken.SaveChapters();assert(Read()==Text);++Protected;
        };
        for (auto* Prefix:{"C61/00/","C61/08","C61/8x/","C61/98/","C61/19/","C61/0/","C61/0-/"})
            Protect(Prefix+Disk);
        auto Prev=Book;assert(Prev.Undo());Protect("C61/88/"+Prev.Encode());
        auto Next=Book;assert(Next.Record(1,true));Protect("C61/88/"+Next.Encode());
        Protect(Disk.substr(0,Disk.size()-1)+"13.");
        for (int Hz:{30,60,120})
        {
            Store(Disk);APosadkaMode M;M.BeginChapters();M.WithOutput=true;
            auto& V=M.CylinderRun;
            auto& O=M.CylinderOrder;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&]()
            {
                for (int I=0;I<6*Hz && V.Left>0.;++I) Key(K::None);
                assert(V.Left==0. && !M.VoiceTail.End);
            };
            const auto Chords=[&]()
            {
                const K Keys[]={K::One,K::Two,K::Three,K::E,K::Enter,K::BackSpace,K::R,K::Tab,
                                K::PageDown,K::G,K::F,K::F6,K::I,K::M};
                const auto Saved=O;
                const auto* Car=M.Car;
                const auto* Own=M.CylinderOwn;
                const auto Before=V;
                const auto Journal=Read();
                for (K A:Keys) for (K C:Keys) if (A<C)
                {
                    M.User.Key=A;M.User.Chord=C;
                    assert(M.TickChapters(1.f/Hz));
                    M.User.Key=M.User.Chord=K::None;
                    assert(V.Running()==Before.Running() && V.Pick==Before.Pick && V.Shot==Before.Shot);
                    assert(V.Desk==Before.Desk && V.Compare==Before.Compare && V.Seen==Before.Seen && V.Good==Before.Good);
                    assert(M.Car==Car && M.CylinderOwn==Own && M.Story.Lead==Hero::Tsarev);
                    assert(O==Saved && !M.Chapters.Open && M.Chapters.Book.Page==61 && !V.Reconsider);
                    ++Conflicts;
                }
                assert(Journal==Read());
            };
            M.Auto.At={100.*X::Home.X,100.*X::Home.Y};
            Chords();
            Key(K::E);Wait();Chords();
            Key(K::Two);assert(V.Playing==Event::Rent && M.CylinderOwn);
            // Отказ контроллера при отмене не теряет дубль. Уход с маршрута
            // в последние 80 мс первой реплики не прерывает её воспроизведение.
            M.RestoreOK=false;Key(K::PageDown);
            assert(V.Running() && V.ReturnFailed && M.Car==&M.Leased && V.Left>0.);
            M.RestoreOK=true;
            for (int I=0;I<3*Hz && M.VoiceTail.Held<=0.;++I) Key(K::None);
            assert(M.VoiceTail.Held>0.);
            M.Leased.At.X+=1500;Key(K::None);
            assert(!V.Running() && V.BadPending && V.Playing==Event::Rent && V.Left>0.);
            for (int I=0;I<Hz && V.BadPending;++I) Key(K::None);
            assert(!V.BadPending && V.Playing==Event::Bad && M.VoiceTail.End>0.);
            ++Tails;
            M.Leased.At=M.Auto.At;Key(K::E);
            assert(M.CylinderOwn && V.Playing==Event::Bad);
            Wait();Key(K::E);
            assert(!M.CylinderOwn && V.Desk && !O.Active());
            Key(K::Two);Chords();
            assert(V.Left<2.8 && V.Flash<1.5);
            // Любое начало погони останавливает съёмку, в том числе в кадре
            // с заблокированной кнопкой. Нельзя выдать или вернуть машину.
            M.Pursuit.Stars=3;Key(K::G);
            assert(!V.Running() && M.CylinderOwn && !V.Left && !M.VoiceTail.End);
            M.Leased.Overturned=true;
            M.User.Chord=K::Tab;Key(K::R);M.User.Chord=K::None;
            assert(M.Leased.Overturned && M.Pursuit.Stars==3);
            Key(K::R);assert(!M.Leased.Overturned && M.CylinderOwn && M.Pursuit.Stars==3);
            M.Pursuit.Stars=0;Key(K::E);
            assert(!M.CylinderOwn && V.Desk && Read()==Disk);
            O.Keep(1,7);O.Keep(2,3);M.SaveChapters();
            Key(K::Three);assert(V.Compare);Chords();
            Key(K::Two);
            for (int I=0;I<3*Hz && M.VoiceTail.Held<=0.;++I) Key(K::None);
            assert(M.VoiceTail.Held>0.);
            Key(K::BackSpace);assert(V.Shot==2 && V.Reconsider && V.Left>0.);
            ++Tails;
            Wait();assert(V.Compare && !V.Shot && !V.Reconsider);
            Key(K::One);Wait();Chords();
            assert(V.Shot==1 && O.Both() && Read()==O.Save(Book,""));
        }
        for (bool RentFirst:{false,true}) for (int Own:{0,7}) for (int Rent:{3,7}) for (int Pick:{1,2})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Disk);APosadkaMode M;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.CylinderRun;
                auto& O=M.CylinderOrder;
                auto Key=[&](K Press){M.Key(Press,Hz);};
                const auto Wait=[&](){for (int N=0;N<3*Hz;++N) Key(K::None);};
                const auto Val=[](int I){return I==1 ? K::One:K::Two;};
                M.Auto.At={X::Home.X*100.,X::Home.Y*100.};
                M.Steady=false;Key(K::E);assert(!V.Desk);M.Steady=true;
                M.Pursuit.Stars=2;Key(K::E);assert(!V.Desk);M.Pursuit.Stars=0;
                M.Story.Lead=Hero::Utyug;Key(K::E);assert(!V.Desk);M.Story.Lead=Hero::Tsarev;
                const auto Start=[&]()
                {
                    Key(K::E);assert(V.Desk && V.Playing==Event::Intro);
                    Wait();
                    if (Echo) {assert(V.Playing==Event::Song);Wait();}
                    assert(V.Left==0.);
                };
                Start();
                M.LeaseOK=false;Key(K::Two);assert(!M.CylinderOwn && V.Failed && M.Car==&M.Auto);
                M.LeaseOK=true;Key(K::Two);assert(M.CylinderOwn && V.Running());
                Key(K::Tab);Key(K::G);Key(K::F);Key(K::I);assert(M.Story.Lead==Hero::Tsarev && !M.Chapters.Open);
                M.Leased.At.X+=45000;Key(K::E);assert(!V.Running() && !O.Active());
                M.Pursuit.Stars=2;Key(K::R);assert(M.CylinderOwn);
                M.Leased.Overturned=true;Key(K::R);
                assert(!M.Leased.Overturned && M.Leased.At.X==M.Auto.At.X+45000 && M.CylinderOwn &&
                    M.Pursuit.Stars==2 && !V.Running() && Read()==Disk);
                M.Pursuit.Stars=0;Key(K::R);assert(!M.CylinderOwn && !V.Desk && Read()==Disk);
                Start();
                const auto Lap=[&](int Which,int Mask)
                {
                    const auto Before=Read();
                    Key(Val(Which));
                    assert(V.Pick==Which && (M.CylinderOwn!=nullptr)==(Which==2));
                    assert(M.Car==(Which==1 ? &M.Auto:&M.Leased));
                    assert(V.Playing==(Which==1 ? Event::Own:Event::Rent));
                    M.Steady=false;
                    M.Car->Forward={1.,0.};M.Car->Speed={1000.,0.};
                    const double Length=X::Arc().back();
                    for (int I=1;I<=int(std::ceil(Length*Hz/10.));++I)
                    {
                        const auto P=X::Along(10.*I/Hz);
                        M.Car->At={100.*P.X,100.*P.Y};
                        const bool Press=V.Framed() && (Mask & (1<<V.Next()));
                        Key(Press ? K::E:K::None);
                        assert(V.Running());
                    }
                    assert(V.Good==Mask && V.Seen==7 && V.Finish() && Read()==Before);
                    M.Car->Speed={};M.Steady=true;
                    if (Which==2)
                    {
                        M.RestoreOK=false;Key(K::E);
                        assert(V.Running() && V.ReturnFailed && V.Good==Mask && Read()==Before);
                        M.RestoreOK=true;
                    }
                    Key(K::E);
                    assert(M.Car==&M.Auto && !M.CylinderOwn && V.Desk && !V.Running());
                    assert(X::Gap({.01*M.Auto.At.X,.01*M.Auto.At.Y})<.001);
                    assert(V.Playing==(Mask==7 ? Event::Whole:Event::Done));
                    assert(V.Blooper==(Before==Disk && Mask==0));
                    const auto Saved=O;
                    assert(Read()==O.Save(B,"") && Read().size()<=128);
                    B={};V={};O={};M.BeginChapters();++Loads;
                    assert(O==Saved && B.Page==61 && B.SuiteKnock==Echo && !M.CylinderOwn);
                    Key(K::I);assert(!M.Chapters.Open);
                    Start();
                };
                Lap(RentFirst ? 2:1,RentFirst ? Rent:Own);
                Key(K::Three);assert(!V.Compare && !O.Both());
                Lap(RentFirst ? 1:2,RentFirst ? Own:Rent);
                assert(O.Own==Own && O.Rent==Rent);
                const auto Best=O;
                if (Rent==7 && !Own) {Lap(2,1);assert(O==Best);}
                Key(K::Three);assert(V.Compare);
                Key(Val(3-Pick));Key(K::BackSpace);
                assert(V.Reconsider && V.Shot==3-Pick && V.Left>0.);
                Wait();assert(!V.Shot && V.Compare && !V.Reconsider);
                Key(K::BackSpace);assert(V.Desk && !V.Compare);
                Key(K::Three);Key(Val(Pick));Key(K::E);assert(B.Page==61 && V.Shot==Pick);
                Wait();Key(K::E);assert(B.Page==62 && !V.Desk && !O.Active());
                const bool Full=Best.Mask(Pick)==7;
                assert(B.Choice[61]==Pick && B.FullReel==Full && B.OptionsNow().Count()==2+int(Full));
                assert(B.History().GarageDollars==Book.History().GarageDollars-(Pick==2 ? 100000:0));
                assert(M.Story.Lead==Hero::Tsarev && !M.ChapterRole() && Read()==B.Encode());
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected);
                auto Check=Book;assert(Check.Decode(Read()) && Check.FullReel==Full);
                if (Full) {assert(Check.Record(3,true) && Check.Decode(Check.Encode()) && Check.Extra(62));assert(Check.Undo());}
                assert(Check.Undo() && !Check.FullReel && Check.Encode()==Disk);
                Csv<<Hz<<','<<Echo<<','<<RentFirst<<','<<Best.Frames(1)<<','<<Best.Frames(2)<<','<<Pick<<','
                   <<B.History().GarageDollars<<','<<B.OptionsNow().Count()<<','<<Read().size()<<'\n';
                ++Passed;
            }
        }
    }
    assert(Passed==96 && Loads==216 && Protected==20 && Conflicts==2730 && Tails==12);
    std::printf("Cylinder: %d pairs, %d restores, %d malformed saves protected, %d chords, %d tails\n",
        Passed,Loads,Protected,Conflicts,Tails);
}
