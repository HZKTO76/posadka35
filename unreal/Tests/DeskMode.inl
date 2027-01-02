// №91. Точка на площади, допрос, принятое решение и переход в конвой.
// Проверяем TickChapters с действительными сериализатором и записью журнала.
void DeskRuns(const fs::path& Root)
{
    namespace X=PosadkaDesk;
    using P=X::Phase;
    FPaths::Root=(Root/"desk91").string();
    assert(fs::create_directories(Root/"desk91"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"desk-runs.csv");
    Csv<<"hz,plan,roma,called,copy,rhythm,pick,answered,trial,restores,trust_before,trust_after,bytes\n";
    int Runs=0,Loads=0,Longest=0,Bad=0,Failures=0;
    for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        const auto D=DeskReview::Path(Plan);
        const auto Base=DeskReview::Book(Plan);
        const auto Disk=Base.Encode();
        const auto Pick=D.Pick==1 ? K::One:D.Pick==2 ? K::Two:K::Three;
        for (int Hz:{30,60,120}) for (int Trial:{0,1,2})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.DeskOrder;auto& V=M.Motel.Desk;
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
                if (V.Active()) assert(Seat.Partner && M.Story.Lead==Hero::Utyug && !M.Chapters.Open);
            };
            const auto Wait=[&](int Count){while (Count-->0) Key(K::None);};
            const auto Choose=[&]()
            {
                Key(Pick);
                if (V.PendingPick)
                {
                    assert(V.Now==P::Choice && O.Now==P::Answer && O.Pick==D.Pick);
                    assert(Read()==O.Save(B,Disk) && O.Valid(B));
                }
                for (int I=0;I<Hz && V.PendingPick;++I) Key(K::None);
                assert(V.Now==P::Answer && V.Pick==D.Pick && !V.PendingPick);
            };
            const auto Hold=[&](int Count){M.User.HoldingE=true;Wait(Count);M.User.HoldingE=false;};
            const auto Park=[&](double Offset){M.Auto.At={100.*(PosadkaPardon::Venue.X+Offset),100.*PosadkaPardon::Venue.Y,0.};};
            const auto Resume=[&](P Phase)
            {
                assert(V.Now==Phase && V.Progress()==O && V.Roma==D.Roma && V.CopyHeld==D.CopyHeld);
                if (Trial!=1) return;
                const auto Was=O;
                const auto Saved=O.Save(B,Disk);
                Key(K::BackSpace);assert(!V.Active() && !M.PipeSound && M.DeskCues.empty() && Read()==Saved);
                O={};B={};M.Story.Lead=Hero::Tsarev;Seat.Partner=false;
                M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.PardonOrder.Active());
                Seat.Partner=M.Story.Lead==Hero::Utyug;
                assert(Seat.Partner);
                Key(K::E);
                assert(V.Now==Phase && V.Progress()==O && !V.T && V.Turn==(Phase==P::Exit || Phase==P::Review));
                ++Loads;
            };
            M.BeginChapters();assert(B.Page==91 && !O.Active() && M.Story.Lead==Hero::Utyug);
            Park(0.);Seat.Partner=true;
            Key(K::Tab);assert(!Seat.Partner);Key(K::E);assert(!V.Active());
            Key(K::Tab,K::E);assert(!Seat.Partner && !V.Active());
            Key(K::Tab);assert(Seat.Partner);
            Park(PosadkaPardon::Radius+.2);Key(K::E);assert(!V.Active());Park(0.);
            M.Steady=false;Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bDeskMissing && !O.Active() && Read()==Disk);
            Key(K::E);Resume(P::Entry);
            if (Trial==2)
            {
                Wait(Hz);Key(K::R);assert(!V.T && V.Now==P::Entry);
                Key(K::BackSpace);Key(K::BackSpace);assert(Read()==Disk && !O.Active());
                Key(K::E);M.VoiceTail.Arm(18.);
            }
            Wait(18*Hz);
            if (Trial==2)
            {
                assert(M.VoiceTail.Held>0. && V.Now==P::Entry);
                Wait(Hz/5);assert(!M.VoiceTail.End);
            }
            Resume(P::Choice);
            Key(K::One,K::Two);Key(K::Tab,K::Three);Key(K::E,K::Enter);
            assert(V.Now==P::Choice && !V.Reply.Active() && !V.Pick);
            Key(K::Enter);
            if (D.CopyHeld)
            {
                Resume(P::Copy);
                Key(K::Enter);assert(V.Now==P::Choice);
                Key(K::Enter);Key(K::Three);Wait(9*Hz-1);
                Resume(P::Choice);
            }
            else
            {
                assert(V.Now==P::Choice);
                Key(K::Three);assert(!V.Pick && V.Hint>0.);
            }
            Key(K::E);
            if (D.Rhythm)
            {
                assert(M.PipeSound==1);Wait(4*Hz/5);
                Key(K::E);Key(K::E);
                assert(!V.Matched && V.SoundCue==4 && M.PipeSound==1);
                Wait(Hz/10-1);
                assert(M.PipeSound==2 && V.ImpactCue==2);
                Wait(Hz/3);
                assert(M.PipeSound==4 && !V.Matched);
                if (D.Matched)
                {
                    Key(K::E);Wait(4*Hz/5);Key(K::E);Wait(Hz/3-1);Key(K::E);
                    assert(V.Matched && V.Reply.Matched() && V.SoundCue==3 && M.PipeSound==2);
                    Wait(Hz/10);
                    assert(M.PipeSound==3 && V.ImpactCue==3);
                    Resume(P::Choice);assert(V.Reply.Matched());
                    if (D.CopyHeld)
                    {
                        Key(K::Enter);
                        if (V.PendingCopy)
                            assert(O.Now==P::Copy && O.Valid(B) && Read()==O.Save(B,Disk));
                        for (int I=0;I<Hz && V.PendingCopy;++I) Key(K::None);
                        Resume(P::Copy);assert(V.Matched);
                        if (Trial==1) Wait(9*Hz); else Key(K::Enter);
                        Resume(P::Choice);assert(V.Matched && V.Reply.Matched());
                    }
                }
            }
            else assert(!V.Reply.Active() && !M.PipeSound);
            Choose();Resume(P::Answer);
            assert(V.Pick==D.Pick && V.Matched==D.Matched && !M.PipeSound);
            Wait(12*Hz);Resume(P::Paper);
            Hold(Hz/2);assert(V.Turn>.49 && V.Turn<.51);
            Wait(Hz/3);assert(!V.Turn);
            if (Trial==2)
            {
                Key(K::Tab);assert(!V.Pick && !V.Matched && V.Now==P::Choice);
                Key(K::Two);Wait(12*Hz);Hold(Hz);Wait(9*Hz);
                assert(V.Ready() && V.Pick==2 && B.Encode()==Disk);
                Key(K::Tab);assert(V.Now==P::Choice && !V.Pick);
                if (D.Matched) {Key(K::E);Wait(4*Hz/5);Key(K::E);Wait(Hz/3-1);Key(K::E);}
                Choose();Wait(12*Hz);assert(V.Now==P::Paper && V.Matched==D.Matched);
            }
            Hold(Hz-1);assert(V.Now==P::Paper && V.Turn<1.);
            Hold(1);Resume(P::Exit);Wait(9*Hz);Resume(P::Review);
            assert(V.Pick==D.Pick && B.Encode()==Disk && !B.Answered);
            const auto Last=Read();
            if (Trial==2)
            {
                M.Camera=false;Key(K::E);
                assert(!V.Active() && B.Page==91 && O.Ready() && Read()==Last);
                M.Camera=true;Key(K::E);assert(V.Ready());++Failures;
            }
            Key(K::E,K::R);assert(V.Ready() && Read()==Last);
            Key(K::E);
            assert(!V.Active() && !O.Active() && B.Page==92 && B.Choice[91]==D.Pick && Read()==B.Encode());
            assert(Seat.Partner && M.ChapterRole() && B.Answered==D.Matched && M.DeskCues.empty());
            assert(M.PipeSound==(D.Matched ? 3:0));
            auto Expected=Base;assert(Expected.Record(D.Pick,true));Expected.Answered=D.Matched;
            assert(B.Encode()==Expected.Encode() && B.Friendship()==Expected.Friendship());
            APosadkaMode Cold;Cold.BeginChapters();
            auto After=Cold.Chapters.Book;
            assert(After.Encode()==Read() && After.Undo() && After.Encode()==Disk);
            Csv<<Hz<<','<<Plan<<','<<D.Roma<<','<<D.Called<<','<<D.CopyHeld<<','<<D.Rhythm<<','<<D.Pick
               <<','<<D.Matched<<','<<Trial<<','<<Loads-Before<<','<<Base.Friendship()<<','<<B.Friendship()<<','<<Read().size()<<'\n';
            ++Runs;
        }
    }
    for (char Family:std::string("CA")) for (char Call:std::string("12ab"))
    {
        const auto Disk=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+"abc223"+Call+".";
        PosadkaChapters::Reading B;
        assert(Disk.size()==125 && B.Decode(Disk) && B.Page==91);
        for (char Code:X::Order::Codes)
        {
            const auto S=std::string("91")+Code+Disk;
            Store(S);APosadkaMode M;M.BeginChapters();
            if (M.ChapterWarning.IsEmpty())
            {
                assert(M.DeskOrder.Active() && M.Chapters.Book.Encode()==Disk);
                assert(M.DeskOrder.Save(B,Disk)==S && M.Story.Lead==Hero::Utyug);
                ++Longest;
            }
            else {assert(!M.DeskOrder.Active());++Bad;}
            M.SaveChapters();assert(Read()==S && S.size()==128);
        }
    }
    Csv.close();assert(Csv.good() && Runs==216 && Loads>450 && Longest+Bad==168 && Failures==72);
    std::cout<<"Desk: "<<Runs<<" runs, "<<Loads<<" restores, "<<Longest<<" longest, "<<Bad
             <<" rejected, "<<Failures<<" failed cameras\n";
}
