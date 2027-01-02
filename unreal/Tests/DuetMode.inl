// №41. Клавиши игрового контроллера и журнал на диске. Камера и сцена имитируются.
void DuetRuns(const fs::path& Root)
{
    namespace S=PosadkaDuet;
    using P=S::Phase;
    using Cue=S::Event;
    FPaths::Root=(Root/"duet41").string();
    assert(fs::create_directories(Root/"duet41"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"duet-runs.csv");
    Csv<<"hz,plan,utug,pick,edit,method,miss_at,misses,first_frame,second_frame,third_frame,play_frames,"
          "call_frames,ready_frames,slot,joint_call,extra42\n";
    int Trials=0,Bad=0,Restores=0,Joint=0,Skipped=0,Helped=0;
    for (int Plan=1;Plan<=6;++Plan)
    {
        const auto B=DuetReview::Book(Plan);
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        const int Count=B.OptionsNow().Count();
        assert(B.Page==41 && Count==(Plan<=2 ? 2:3));
        for (const auto& Entry:std::vector<std::string>{"H41/","H41/110","H41/000/"+Original,
            "H41/120/"+Original,"H41/101/"+Original,"H41/113/"+Original,"H41/110-"+Original,
            "H41/110/"+Prev.Encode(),"H41/110/"+Next.Encode(),"H41/110/H41/110/"+Original,
            "H41/110/"+Original+".","H41/110/D40/7211/"+Prev.Encode(),
            std::string("H41/")+char('1'+Count)+"10/"+Original})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.DuetOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (bool Utug:{false,true}) for (int Pick=1;Pick<=Count;++Pick) for (int Edit:{1,2})
            for (int Method=0;Method<=(Pick==1 ? 0:2);++Method) for (int Hz:{30,60,120})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Showcase;
            auto& Book=M.Chapters.Book;
            auto& Order=M.DuetOrder;
            const auto Lead=Utug ? Hero::Utyug:Hero::Tsarev;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int N){assert(N>=0);for (int I=0;I<N;++I) Key(K::None);};
            const auto Frame=[&](){return int(std::lround(V.T*Hz));};
            const auto Last=[&](Cue Sound){assert(!M.DuetCues.empty() && M.DuetCues.back()==Sound);};
            const auto Until=[&](P Expected)
            {
                for (int I=0;I<Hz*10 && V.Now!=Expected;++I) Key(K::None);
                assert(V.Now==Expected && V.Active() && Book.Page==41 && M.Story.Lead==Lead);
            };
            const auto Resume=[&](bool Passed,int SavedEdit,P Expected,K Exit)
            {
                const auto Disk=std::string("H41/")+char('0'+Pick)+char('0'+Passed)+char('0'+SavedEdit)+"/"+Original;
                Key(Exit);
                assert(!V.Active() && M.DuetCues.empty() && Read()==Disk);
                Order={};M.BeginChapters();
                assert(Order.Active() && !M.ProofOrder.Active() && Book.Encode()==Original);
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::E);assert(V.Now==Expected && !V.T && Read()==Disk);
                assert(V.Progress()==Order && V.Partner==Utug && V.Masked==B.MaskedVoices && V.Pick==Pick);
                assert(V.Passed==Passed && V.Edit==SavedEdit && !V.Assist);
                ++Restores;
            };
            const auto Bay=S::Road::DK;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            M.Story.Lead=Utug ? Hero::Tsarev:Hero::Utyug;
            M.Steady=false;Key(K::Tab);Key(K::E);
            assert(!V.Active() && M.Story.Lead!=Lead);M.Steady=true;
            Key(K::Tab);assert(M.Story.Lead==Lead && M.ChapterRole());
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bDuetMissing);
            Key(K::I);assert(M.Chapters.Open);
            Key(Digit(Pick));assert(Book.Page==42 && Book.Choice[41]==Pick && !Book.JointCall);
            Key(K::BackSpace);assert(Book.Page==41 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Arrival && V.Partner==Utug && !M.bDuetMissing);Last(Cue::Arrival);
            Key(K::Tab);assert(M.Story.Lead==Lead);
            Until(P::Choose);
            if (Count<3) {Key(K::Three);assert(V.Now==P::Choose && !Order.Active());}
            Key(Digit(Pick));assert(V.Now==P::Brief && V.Pick==Pick);Last(Pick==1 ? Cue::Foyer:Cue::Stage);
            M.Camera=false;Key(K::None);M.Camera=true;
            assert(!V.Active() && Order.Active() && M.DuetCues.empty());
            Key(K::E);assert(V.Now==P::Brief);
            Resume(false,0,P::Brief,K::M);
            Wait(32*Hz/10);
            int Hits[3]={-1,-1,-1},Miss=0,Misses=0;
            if (Pick==1)
            {
                assert(V.Now==P::Play && !V.Hits && Order.Passed);
                assert(std::count(M.DuetCues.begin(),M.DuetCues.end(),Cue::Start)==0);
                ++Skipped;
            }
            else
            {
                assert(V.Now==P::Start);Last(Cue::Start);
                Key(K::E);Last(Cue::Miss);Key(K::One);Wait(23*Hz/10-1);
                assert(V.Now==P::Choose && M.DuetCues.empty() && !Order.Active());
                Key(Digit(Pick));Wait(32*Hz/10);
                Wait(Hz);Key(K::E);assert(V.Hits==1 && !Order.Passed && !V.Assist);
                Resume(false,0,P::Brief,K::BackSpace);Wait(32*Hz/10);
                assert(!V.Hits && V.Now==P::Start && !V.T);
                if (Method)
                {
                    Miss=1+(Plan+Pick+Edit+Utug)%3;
                    for (int I=0;I<Miss-1;++I)
                    {
                        Wait((10+13*I)*Hz/10-Frame());Key(K::E);assert(V.Hits==I+1);
                    }
                    const int Beat=(10+13*(Miss-1))*Hz/10;
                    if (Method==1) {Wait(Beat+3*Hz/10-1-Frame());assert(V.Window());Wait(1);}
                    else {Wait(Beat-2*Hz/10-1-Frame());assert(!V.Window());Key(K::E);}
                    assert(V.Now==P::Miss && V.Hits==Miss-1 && !Order.Passed);Last(Cue::Miss);
                    Key(Method==1 ? K::E:K::Two);
                    Wait(23*Hz/10-2);
                    assert(V.Now==P::Miss && V.Progress()==Order);Last(Cue::Miss);
                    Wait(1);
                    assert(V.Now==P::Start && !V.T && !V.Hits && V.Assist==(Method==2));Last(Cue::Start);
                    Helped+=V.Assist;
                }
                Misses=int(std::count(M.DuetCues.begin(),M.DuetCues.end(),Cue::Miss));
                assert(Misses==int(Method>0));
                for (int I=0;I<3;++I)
                {
                    const int Start=(8+13*I)*Hz/10;
                    const int Tap=Method==0 ? Start:Method==1 ? Start+Hz/2-1:(I+1)*6*Hz;
                    Wait(Tap-Frame());Hits[I]=Frame();
                    assert(V.Window() && Hits[I]==Tap && V.Hits==I && !Order.Passed);
                    Key(K::E);assert(V.Hits==I+1);
                }
                if (Method==2)
                {
                    Wait(9*Hz/10-2);
                    assert(V.Now==P::Start && !V.Window() && !Order.Passed);
                    Key(K::E);
                }
                else
                {
                    assert(V.Now==P::Start && !V.Window() && !Order.Passed);
                    Wait(48*Hz/10-1-Frame());Key(K::E);
                }
            }
            const Cue Outcome=Pick==1 ? Cue::Deal:Pick==2 ? Cue::Remix:
                Plan==4 ? Cue::Refund:Plan==3 ? Cue::Read:Cue::Receipts;
            assert(V.Now==P::Play && V.Passed && Order.Passed && !V.Edit);Last(Outcome);
            Wait(Hz);Resume(true,0,P::Play,K::I);Last(Outcome);
            const int Played=(Pick==1 ? 64:80)*Hz/10;
            Wait(Played-1);assert(V.Now==P::Play && V.Part()==3);Wait(1);
            assert(V.Now==P::Call && !V.T);Last(Cue::Call);
            const int Call=32*Hz/10;
            Wait(Call-1);Key(Digit(Edit));assert(!V.Edit && Frame()==Call && V.Now==P::Call);
            Key(Digit(Edit));assert(V.Now==P::Close && V.Edit==Edit && !Book.JointCall);Last(Cue::Close);
            Resume(true,Edit,P::Close,K::BackSpace);Last(Cue::Close);
            const auto Slot=Read();
            APosadkaMode Copy;Copy.BeginChapters();Copy.Auto.At=M.Auto.At;
            assert(Copy.DuetOrder.Edit==Edit && Copy.Story.Lead==Hero::Tsarev);
            if (Utug)
            {
                Copy.Key(K::E,Hz);assert(Copy.Motel.Showcase.Now==P::Close && !Copy.Motel.Showcase.Partner);
                Copy.Key(K::R,Hz);assert(Copy.Motel.Showcase.Now==P::Arrival && !Copy.DuetOrder.Active());
                assert(Copy.DuetCues.size()==1 && Copy.DuetCues.front()==Cue::Arrival);
            }
            else Copy.Key(K::BackSpace,Hz);
            assert(Read()==Original);Store(Slot);
            Until(P::Review);Key(K::One);
            assert(V.Now==P::Choose && !V.Hits && !Order.Active() && Read()==Original);
            Key(K::BackSpace);Store(Slot);M.BeginChapters();Key(K::E);Until(P::Review);
            Key(K::E);assert(!V.Ready() && Book.Page==41 && Read()==Slot);
            Wait(8*Hz/10-1);
            const int Ready=Frame();
            assert(V.Ready() && Ready==8*Hz/10);
            Key(K::E);assert(!V.Active() && M.DuetCues.empty() && Book.Page==42 && Book.Choice[41]==Pick);
            assert(!Order.Active() && !Book.Choice[42] && Read()==Book.Encode() && !Book.Encode().starts_with("H41/"));
            assert(M.Story.Lead==Lead && Book.JointCall==(Edit==1));
            M.BeginChapters();
            const bool Third=Book.OptionsNow().Count()==3;
            assert(Third==Book.JointCall && Third==(Edit==1) && M.ChapterRole()==Utug);
            assert(Book.ScaleMark==B.ScaleMark && Book.MaskedVoices==B.MaskedVoices);
            const auto Answered=Book.Encode();
            Key(K::I);assert(M.Chapters.Open);
            if (!Utug)
            {
                Key(K::One);assert(Book.Page==42);
                // №42 принимает ключи через собственный обработчик на стоянке.
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                Key(K::I);assert(M.Chapters.Open);
            }
            assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
            if (!Third) {Key(K::Three);assert(Book.Page==42);}
            Key(Third ? K::Three:K::One);
            assert(Book.Page==43 && Book.Choice[42]==(Third ? 3:1));
            S::Reading Check;assert(Check.Decode(Read()) && Check.JointCall==Third);
            Key(K::BackSpace);assert(Book.Page==42 && Read()==Answered && Book.JointCall==Third);
            Key(K::BackSpace);assert(Book.Page==41 && !Book.JointCall && Read()==Original);
            Csv<<Hz<<','<<Plan<<','<<Utug<<','<<Pick<<','<<Edit<<','<<Method<<','<<Miss<<','<<Misses<<','
               <<Hits[0]<<','<<Hits[1]<<','<<Hits[2]<<','<<Played<<','<<Call<<','<<Ready<<','<<Slot.size()<<','
               <<Third<<','<<(Check.Choice[42]==3)<<'\n';
            ++Trials;Joint+=Third;
        }
    }
    assert(Trials==432 && Bad==78 && Restores==4*Trials-Skipped && Skipped==72 && Helped==120 && Joint==216 && Csv);
    std::printf("DuetMode: %d trials, %d rejected, %d resumes, %d foyer, %d assisted, %d letters at #42\n",
                Trials,Bad,Restores,Skipped,Helped,Joint);
}
