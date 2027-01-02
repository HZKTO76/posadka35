// №23–24. Настоящие TickChapters и TickStarlet. Компоненты камеры и звука
// заменены счётчиками, исходы проверяются после холодной загрузки журнала.
void StarletRuns(const fs::path& Root)
{
    using PosadkaStarlet::Step;
    using PosadkaStarlet::Foley::Event;
    FPaths::Root=(Root/"starlet").string();
    assert(fs::create_directories(Root/"starlet"/"SaveGames"));
    const auto Store=[](const std::string& Disk)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
    };
    const auto Read=[]()
    {
        std::string Disk;
        assert(ReadChapters(Disk));
        return Disk;
    };
    const auto Pick=[](int Value){return Value==1 ? K::One:Value==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"starlet-runs.csv");
    Csv<<"hz,west_pass,hurt,duet,attempt,result23,first_item,voice,result24,option26,sounds23,sounds24\n";
    int Cases=0,Help=0,VoiceNotes=0,Desk26=0;
    for (int Hz:{30,60,120}) for (int Pass:{0,8,9,10,11,12,13,14,15})
    for (int Try=0;Try<=6;++Try) for (int First:{1,2})
    {
        const bool Voice=(Pass&5)==5;
        const bool Hurt=(Try+First)%2!=0;
        const bool Duet=Try%2!=0;
        PosadkaChapters::Reading Past;
        Past.DemoDamaged=First==2;
        while (Past.Page<18) assert(Past.Record(1,true));
        for (int Choice:{Duet ? 2:1,1,1,Hurt ? 2:1,Duet ? 3:First}) assert(Past.Record(Choice,true));
        Past.WestPass=Pass;
        const auto Before=Past.Encode();
        for (int Answer=1;Answer<=(Voice ? 3:2);++Answer)
        {
            Store(Before);
            APosadkaMode M;M.BeginChapters();
            auto& B=M.Chapters.Book;
            auto& N=M.Motel;
            const auto Key=[&](K Kbd){M.Key(Kbd,Hz);};
            const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
            const auto Until=[&](Step Target)
            {
                for (int I=0;I<6*Hz && N.Now!=Target;++I) Key(K::None);
                assert(N.Now==Target);
            };
            assert(M.ChapterWarning.IsEmpty() && B.Page==23 && B.Encode()==Before);
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
            assert(M.PassKey() && M.Story.Lead==Hero::Tsarev && !M.ChapterRole());
            Key(K::E);assert(!N.Active() && !M.MotelStarts && M.PassKey());
            M.Walker=First==2;
            Key(K::E);assert(N.Now==Step::Desk && N.Duet==Duet && N.Hurt==Hurt);
            assert(N.Loud==bool(Pass && !(Pass&1)) && N.Carry==bool(Pass&4));
            Key(K::Three);assert(N.Now==Step::Desk && !N.Choice);
            Key(Try ? K::Two:K::One);
            std::vector<Event> Sounds;
            if (Hurt)
            {
                assert(N.Now==Step::Wrap);
                Sounds.push_back(Event::Bandage);
            }
            // 0 — позвонить. 1 — на открытии, 2 — на последнем возможном кадре.
            // 3 — слишком рано, 4 — отпустить, 5 — на кадр позже, 6 — пропуск.
            const bool Helped=Try==1 || Try==2;
            if (Try)
            {
                Until(Step::Wire);
                Sounds.push_back(Event::Repair);
                const int Start=Try==2 || Try==5 ? 14*Hz/10+int(Try==5):
                    (55*Hz+99)/100-int(Try==3);
                for (int I=0;I<Start+2 && N.T<1.*Start/Hz-1.e-6;++I) Key(K::None);
                assert(N.InWindow()==(Try!=3));
                if (Try!=6)
                {
                    Key(K::E);
                    M.User.HoldingE=true;
                    Wait(Hz/2);
                    if (Try==4) {M.User.HoldingE=false;Key(K::None);assert(!N.Held);}
                }
                Until(Step::Key);
                M.User.HoldingE=false;
            }
            else Until(Step::Key);
            assert(N.Choice==1+int(Helped) && N.Helped==Helped);
            Sounds.push_back(Helped ? Event::Key:Event::Bell);
            Key(K::E);assert(N.Now==Step::Key);
            Wait(Hz);Key(K::E);assert(N.Now==Step::Bed && !PosadkaStarlet::SpeakingUtug(N));
            Until(Step::Guard);assert(PosadkaStarlet::SpeakingUtug(N));
            Until(Step::Review);
            Sounds.push_back(Event::Knock);Sounds.push_back(Event::Answer);
            assert(M.MotelSounds==Sounds && B.Page==23 && Read()==Before);
            Wait(Hz);
            Key(K::E);
            assert(!N.Active() && !M.Chapters.Open && B.Page==24 && B.Choice[23]==1+int(Helped));
            assert(M.MotelStarts==1 && M.MotelStops==1 && M.MotelSilences==1 && B.WestPass==Pass);
            const auto Middle=Read();
            assert(Middle==B.Encode() && Middle==M.ChapterDisk);
            Key(K::E);
            assert(N.Now==Step::Bag && N.Number==24 && N.Voice==Voice && N.Helped==Helped);
            Key(K::E);assert(N.Now==Step::Unzip);
            Sounds.push_back(Event::Zip);
            Until(Step::Search);
            Key(K::Three);assert(N.Now==Step::Search && !N.Seen);
            for (int Item:{First,First,3-First})
            {
                Key(Pick(Item));assert(N.Now==Step::Study && N.Item==Item && N.First==First);
                Sounds.push_back(Item==1 ? Event::Bronze:Event::Disk);
                Wait(Hz);Key(K::E);assert(N.Now==Step::Study);
                Wait(Hz/5);Key(K::E);
                assert(N.Now==(Item==First ? Step::Search:Step::Decide) && N.Seen==(Item|First));
            }
            if (!Voice) {Key(K::Three);assert(N.Now==Step::Decide && !N.Choice);}
            Key(Pick(Answer));
            assert(N.Now==Step::Word && N.Choice==Answer && PosadkaStarlet::SpeakingUtug(N));
            Sounds.push_back(Answer==3 ? Event::Record:Event::Hush);
            Wait(23*Hz/10);
            assert(!PosadkaStarlet::SpeakingUtug(N));
            const std::string_view Reply=PosadkaStarlet::Line(N);
            assert(Reply.empty()==(Answer!=1));
            if (Answer==1) assert(Reply.starts_with(First==2 ? "Диск":"Тридцать"));
            Key(K::E);Until(Step::Review);
            assert(M.MotelSounds==Sounds && N.Ready() && B.Page==24 && Read()==Middle);
            APosadkaMode Resume;Resume.BeginChapters();
            assert(Resume.Story.Lead==Hero::Utyug && Resume.ChapterRole() && Resume.Car->Pilot->HasRole(true));
            assert(!Resume.Motel.Active() && Resume.Chapters.Book.Encode()==Middle);
            Key(K::E);
            assert(!N.Active() && !M.Chapters.Open && B.Page==25 && B.Choice[24]==Answer);
            assert(M.MotelStops==2 && M.MotelSilences==2 && Read()==B.Encode());
            APosadkaMode Next; Next.BeginChapters();
            assert(Next.Story.Lead==Hero::Utyug && Next.ChapterRole() && Next.Car->Pilot->HasRole(true));
            auto& Future=Next.Chapters.Book;
            assert(Next.ChapterWarning.IsEmpty() && Future.Encode()==B.Encode() && Future.WestPass==Pass);
            assert(Future.Record(1,true));
            const bool Option26=Helped && Answer!=2;
            assert((Future.OptionsNow().Count()==3)==Option26 && Future.Record(3,true)==Option26);
            const int Num23=2+int(Try!=0)+int(Hurt)+1;
            Csv<<Hz<<','<<Pass<<','<<Hurt<<','<<Duet<<','<<Try<<','<<int(B.Choice[23])<<','
                <<First<<','<<Voice<<','<<Answer<<','<<Option26<<','<<Num23<<','<<Sounds.size()-Num23<<'\n';
            ++Cases;Help+=Helped;VoiceNotes+=Answer==3;Desk26+=Option26;
        }
    }
    int Stops=0,Files=0;
    for (int Hz:{30,60,120}) for (int Page:{23,24})
    {
        const auto Old="P35C1/"+std::string(Page,'1')+".";
        Store(Old);
        APosadkaMode M;
        M.BeginChapters();
        auto& B=M.Chapters.Book;
        auto& N=M.Motel;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto PickUp=[&]()
        {
            Key(K::E);Key(Page==23 ? K::Two:K::E);
            assert(N.Now==(Page==23 ? Step::Wire:Step::Unzip));
        };
        assert(B.Page==Page && M.ChapterRole() && M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        M.Car->Overturned=true;Key(K::E);M.Car->Overturned=false;
        assert(!M.MotelStarts);
        M.Stage=false;Key(K::E);M.Stage=true;
        assert(!N.Active() && M.MotelStarts==1 && M.MotelStops==1);
        for (K Exit:{K::I,K::BackSpace,K::M,K::G,K::F,K::F6,K::Tab,K::PageDown})
        {
            PickUp();
            const int OldStops=M.MotelSilences;
            Key(K::R);
            assert(N.Now==(Page==23 ? Step::Desk:Step::Bag) && !N.T && !N.Choice && !N.Held && !N.Seen);
            assert(M.MotelSilences==OldStops+1);
            Key(Exit);
            assert(!N.Active() && !M.Chapters.Open && M.MotelSilences==OldStops+2 && Read()==Old);
            ++Stops;
        }
        if (Page==24)
        {
            for (K Abort:{K::R,K::BackSpace})
            {
                PickUp();
                for (int I=0;I<2*Hz;++I) Key(K::None);
                for (K Item:{K::One,K::Two})
                {
                    Key(Item);
                    for (int I=0;I<2*Hz;++I) Key(K::None);
                    Key(K::E);
                }
                Key(K::E);Key(K::D);
                assert(N.Now==Step::Compare && !N.Compared && N.Item==2);
                for (int I=1;I<Hz*2/5;++I) Key(K::None);
                assert(N.Compared==2);
                Key(K::A);
                for (int I=1;I<Hz*2/5;++I) Key(K::None);
                assert(N.SameMark() && !N.Choice && Read()==Old);
                Key(Abort);
                if (Abort==K::R)
                {
                    assert(N.Now==Step::Bag && !N.Seen && !N.Compared);
                    Key(K::BackSpace);
                }
                assert(!N.Active() && !N.Compared && Read()==Old);
            }
        }
        PickUp();
        M.Camera=false;Key(K::None);M.Camera=true;
        assert(!N.Active() && Read()==Old);
        PickUp();
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        assert(!N.Active() && Read()==Old);
        PickUp();
        assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
        Key(K::E);
        assert(!N.Active() && Read()==Old && M.PassKey());
        Key(K::I);assert(M.Chapters.Open);
        Key(K::Two);assert(B.Page==Page+1 && B.Choice[Page]==2 && Read()==B.Encode());
        Key(K::BackSpace);assert(B.Page==Page && Read()==Old);
        Key(K::I);assert(!M.Chapters.Open);
    }
    for (const auto& S:std::vector<std::string>{"P35C1/"+std::string(23,'1')+"3.",
        "P35C2/1/"+std::string(24,'1')+"3.","P35C3/0G/"+std::string(24,'1')+"3.",
        "P35C3/0H/"+std::string(23,'1')+"2213.","P35C3/0H/"+std::string(23,'1')+"113."})
    {
        Store(S);
        APosadkaMode M;M.BeginChapters();
        assert(!M.ChapterWarning.IsEmpty() && !M.Chapters.Book.Page && !M.Motel.Active());
        M.SaveChapters();assert(Read()==S);
        ++Files;
    }
    std::printf("Starlet: %d interrupted restarts, %d bad files OK\n",Stops,Files);
    std::printf("Starlet: %d runs, %d lights fixed, %d voice notes, %d extra options at 26 OK\n",
        Cases,Help,VoiceNotes,Desk26);
}
