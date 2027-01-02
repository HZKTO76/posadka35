// №25. Ввод через реальный TickChapters и TickBulletin. Подменены только
// камера, компоненты сцены и очередь звука. Файл журнала настоящий.
void BulletinRuns(const fs::path& Root)
{
    using PosadkaBulletin::Phase;
    using PosadkaBulletin::Foley::Event;
    FPaths::Root=(Root/"bulletin").string();
    assert(fs::create_directories(Root/"bulletin"/"SaveGames"));
    const auto Store=[](const std::string& Slot)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Slot;
    };
    const auto Read=[]()
    {
        std::string Slot;
        assert(ReadChapters(Slot));
        return Slot;
    };
    const auto Prior=[](int Bus,bool Witness,bool Hurt,int Finding)
    {
        PosadkaChapters::Reading R;
        R.DemoDamaged=!Witness && Hurt && Finding!=3;
        while (R.Page<23)
        {
            int Pick=1;
            if (Witness && (R.Page==4 || R.Page==5)) Pick=3;
            if (Bus==3 && (R.Page==7 || R.Page==8 || R.Page==11)) Pick=3;
            if (R.Page==15) Pick=Bus;
            if (R.Page==21 && Hurt) Pick=2;
            assert(R.Record(Pick,true));
        }
        if (Finding==3) R.WestPass=15;
        assert(R.Record(Hurt ? 2:1,true) && R.Record(Finding,true));
        return R.Encode();
    };

    std::ofstream Csv(Root/"bulletin-runs.csv");
    Csv<<"hz,bus15,witness5,hurt21,finding24,offset,attempt,mark_frame,replays,rejects,matched,answer25,sounds\n";
    int Cases=0,Aligned=0,Rejected=0,Mixes=0,Replays=0;
    for (int Hz:{30,60,120}) for (int Bus:{1,2,3}) for (bool Witness:{false,true})
    for (bool Hurt:{false,true}) for (int Finding:{1,2,3}) for (int Try=0;Try<=(Bus==2 ? 1:5);++Try)
    {
        const bool Match=Bus!=2 && Try!=0;
        const int First=(3*Hz+3)/4,End=6*Hz/5;
        const auto Disk=Prior(Bus,Witness,Hurt,Finding);
        for (int Answer=1;Answer<=(Match && Witness ? 3:2);++Answer)
        {
            Store(Disk);
            APosadkaMode M;M.BeginChapters();
            auto& N=M.Broadcast;
            auto& B=M.Chapters.Book;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int Count){for(int I=0;I<Count;++I) Key(K::None);};
            const auto Until=[&](Phase Target)
            {
                for (int I=0;I<9*Hz && N.Now!=Target;++I) Key(K::None);
                assert(N.Now==Target);
            };
            const auto Last=[&](Event Cue,int Offset=0)
            {
                assert(!M.NewsSounds.empty() && M.NewsSounds.back()==std::make_pair(Cue,Offset));
            };
            assert(M.ChapterWarning.IsEmpty() && B.Page==25 && B.Encode()==Disk);
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
            assert(M.PassKey() && M.Story.Lead==Hero::Tsarev && M.Car->Pilot->HasRole(false));
            Key(K::E);assert(!M.ChapterRole() && !N.Active() && M.PassKey());
            M.Walker=Finding==2;
            Key(K::E);
            const int Offset=Bus==2 ? 0:Bus==3 ? -4:Hurt ? 5:3;
            assert(N.Now==Phase::Lead && N.Offset==Offset && N.Bus==(Bus!=2) && N.Witness==Witness);
            assert(N.Knows==(Finding!=2) && !N.Matched && !N.CanMix());
            Last(Event::Air);
            Wait(3*Hz-1);assert(N.Now==Phase::Lead);
            Key(K::One);assert(N.Now==Phase::Faces && !N.Choice);Last(Event::Names);
            Wait(24*Hz/10);assert(N.Now==Phase::Reaction && *PosadkaBulletin::Line(N));
            Wait(28*Hz/10);assert(N.Now==Phase::Desk && M.NewsSounds.size()==2);
            Key(K::Three);assert(!N.Choice && N.Now==Phase::Desk);
            int Frame=0;
            if (Try && Bus==2)
            {
                Key(K::E);assert(N.Now==Phase::Lead && !N.Replays);Last(Event::Air);
                Until(Phase::Desk);assert(!N.Mark);
            }
            if (Match)
            {
                const auto MarkAt=[&](int At,bool Hit)
                {
                    Key(K::E);assert(N.Now==Phase::Replay);Last(Event::Replay);
                    M.User.HoldingE=true;
                    Wait(At-1);
                    assert(std::abs(N.T*Hz-At)<1.e-5 && !N.Mark && N.InWindow()==Hit);
                    M.User.HoldingE=false;
                    Key(K::E);
                    assert(N.Mark==Hit);
                    Wait(24*Hz/10-At-1);
                    assert(N.Now==(Hit ? Phase::Align:Phase::Desk));
                };
                if (Try==3 || Try==4) MarkAt(Try==3 ? First-1:End,false);
                Frame=Try==2 ? End-1:First;
                MarkAt(Frame,true);Last(Event::Align,Offset);
                assert(N.Replays==1+int(Try==3 || Try==4));
                Key(K::Three);assert(!N.Choice && !N.Matched);
                if (Try==5)
                {
                    for (int Sign:{-1,1})
                    {
                        for (int I=0;I<14;++I)
                        {
                            const int Expected=std::clamp(N.Offset+Sign,-6,6);
                            Key(Sign>0 ? K::D:K::A);
                            assert(N.Offset==Expected);
                            Last(Event::Align,Expected);
                        }
                        assert(N.Offset==Sign*6);
                        Wait(3*Hz);Key(K::H);Last(Event::Align,N.Offset);
                        assert(N.T<.04 && N.Offset==Sign*6);
                        Key(K::E);Last(Event::Missed);
                        assert(N.Now==Phase::Reject && !N.Matched);
                        Until(Phase::Desk);
                        Key(K::Three);assert(!N.Choice && N.Mark);
                        Key(K::E);assert(N.Now==Phase::Align && N.Offset==Sign*6);
                    }
                }
                for (int I=0;I<6 && N.Offset;++I) Key(N.Offset>0 ? K::A:K::D);
                assert(!N.Offset && !N.Matched);Last(Event::Align);
                Wait(3*Hz);Key(K::H);Last(Event::Align);
                assert(N.T<.04 && !N.Offset);
                Key(K::E);assert(N.Now==Phase::Proof && N.Matched);Last(Event::Matched);
                Until(Phase::Desk);
                Key(K::E);assert(N.Now==Phase::Proof);Last(Event::Matched);
                Until(Phase::Desk);
                assert(N.CanMix()==Witness && N.Misses==(Try==5 ? 2:0));
                if (!Witness) {Key(K::Three);assert(N.Now==Phase::Desk && !N.Choice);}
            }
            assert(!N.Choice && N.Matched==Match && Read()==Disk);
            Key(Answer==1 ? K::One:Answer==2 ? K::Two:K::Three);
            assert(N.Now==Phase::Answer && N.Choice==Answer && *PosadkaBulletin::Line(N));
            Last(Answer==1 ? Event::Save:Answer==2 ? Event::Radio:Event::Mix);
            Key(K::E);Until(Phase::Review);
            const double Before=N.Clock;
            Wait(Hz);
            assert(N.Clock>Before+.99 && N.T>=.99 && N.Choice==Answer);
            assert(N.Ready() && B.Page==25 && Read()==Disk);
            APosadkaMode Resume; Resume.BeginChapters();
            assert(Resume.Story.Lead==Hero::Utyug && Resume.ChapterRole() && Resume.Car->Pilot->HasRole(true));
            assert(Resume.Chapters.Book.Encode()==Disk && !Resume.Broadcast.Active());
            Csv<<Hz<<','<<Bus<<','<<Witness<<','<<Hurt<<','<<Finding<<','<<Offset<<','<<Try<<','
                <<Frame<<','<<N.Replays<<','<<N.Misses<<','<<Match<<','<<Answer<<','<<M.NewsSounds.size()<<'\n';
            ++Cases;Aligned+=Match;Rejected+=N.Misses;Mixes+=Answer==3;Replays+=N.Replays;
            Key(K::E);
            assert(!N.Active() && M.NewsStarts==1 && M.NewsStops==1 && M.NewsSilences==1);
            assert(B.Page==26 && B.Choice[25]==Answer && Read()==B.Encode() && M.ChapterDisk==B.Encode());
            APosadkaMode Next;Next.BeginChapters();
            assert(Next.Story.Lead==Hero::Utyug && Next.ChapterRole() && Next.Car->Pilot->HasRole(true));
            assert(Next.ChapterWarning.IsEmpty() && Next.Chapters.Book.Encode()==B.Encode());
            assert((Next.Chapters.Book.OptionsNow().Count()==3)==(Hurt && Finding!=2));
        }
    }
    int Cancelled=0,Retries=0;
    for (int Hz:{30,60,120})
    {
        const auto Disk=Prior(3,true,false,3);
        Store(Disk);
        APosadkaMode M;M.BeginChapters();
        auto& N=M.Broadcast;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int Count){for(int I=0;I<Count;++I) Key(K::None);};
        const auto Start=[&]()
        {
            Key(K::E);
            assert(N.Now==Phase::Lead && !N.Choice && !N.Matched && !N.Mark && N.Offset==-4);
        };
        const auto ToAlign=[&]()
        {
            Wait(82*Hz/10);
            assert(N.Now==Phase::Desk);
            Key(K::E);Wait(Hz-1);Key(K::E);Wait(14*Hz/10-1);
            assert(N.Now==Phase::Align && N.Mark);
            for (int I=0;I<4;++I) Key(K::D);
            assert(!N.Offset);
        };
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        M.Car->Overturned=true;Key(K::E);M.Car->Overturned=false;
        assert(!M.NewsStarts && !N.Active());
        M.Stage=false;Key(K::E);M.Stage=true;
        assert(!N.Active() && M.NewsStarts==1 && M.NewsStops==1 && M.NewsSounds.empty());
        for (K Cancel:{K::BackSpace,K::I,K::M,K::G,K::F,K::F6,K::Tab,K::PageDown})
        {
            Start();ToAlign();
            const int Previous=M.NewsSilences;
            Key(Cancel);
            assert(!N.Active() && !M.Chapters.Open && M.NewsSilences==Previous+1 && Read()==Disk);
            ++Cancelled;
        }
        Start();
        for (int Stage=0;Stage<3;++Stage)
        {
            ToAlign();
            if (Stage) {Key(K::E);assert(N.Matched);}
            if (Stage==2) {Wait(3*Hz);Key(K::Three);Wait(4*Hz);assert(N.Ready());}
            const int Previous=M.NewsSilences;
            Key(K::R);
            assert(N.Now==Phase::Lead && !N.Clock && !N.Choice && !N.Matched && !N.Mark && N.Offset==-4);
            assert(!N.Replays && !N.Misses && Read()==Disk && M.NewsSilences==Previous+1);
            ++Retries;
        }
        Wait(9*Hz);Key(K::Two);Wait(4*Hz);assert(N.Ready());
        M.Camera=false;Key(K::E);M.Camera=true;
        assert(!N.Active() && B.Page==25 && Read()==Disk);
        Start();M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        assert(!N.Active() && Read()==Disk);
        Start();
        assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
        Key(K::E);
        assert(!N.Active() && Read()==Disk && M.PassKey());
        // В читке сохраняется старое условие по двум источникам, без QTE.
        Key(K::I);assert(M.Chapters.Open);
        Key(K::Three);assert(B.Page==26 && B.Extra(25) && Read()==B.Encode() && !N.Active());
        Key(K::BackSpace);assert(B.Page==25 && Read()==Disk);
        Key(K::I);assert(!M.Chapters.Open);
        Start();Wait(9*Hz);Key(K::One);Wait(4*Hz);assert(N.Ready());
        const auto Other=Prior(1,false,true,1);
        Store(Other);
        Key(K::E);
        assert(!M.ChapterWarning.IsEmpty() && Read()==Other && !N.Active());
    }
    std::printf("Bulletin: %d cancellations, %d resets, camera failure and journal conflict OK\n",Cancelled,Retries);
    std::printf("Bulletin: %d runs, %d replays, %d rejected offsets, %d matched, %d anonymised mixes OK\n",
        Cases,Replays,Rejected,Aligned,Mixes);
}
