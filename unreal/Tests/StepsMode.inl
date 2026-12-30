// Живые обработчики TickChapters и TickSteps. Этапы журнала без перезаписи слотов.
void StepsRuns(const fs::path& Root)
{
    using PosadkaSteps::Phase;
    using PosadkaSteps::Foley::Event;
    FPaths::Root=(Root/"steps").string();
    assert(fs::create_directories(Root/"steps"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"steps-runs.csv");
    Csv<<"hz,echo,hurt,mix,style,hits,help,misses,late_mask,cue_count,together,solo30,pair31,bytes\n";
    int Runs=0,Solos=0;
    for (int Hz:{30,60,120}) for (bool Echo:{false,true}) for (bool Hurt:{false,true})
    for (int Mix=1;Mix<=(Echo ? 3:2);++Mix) for (int Style=0;Style<10;++Style)
    {
        auto R=DawnReview::History(1);
        assert(R.Record(1,true));
        R.Choice[21]=Hurt ? 2:1;
        R.DawnEcho=Echo;
        const auto Old=R.Encode();
        Store(Old);
        APosadkaMode M;
        M.BeginChapters();
        const auto& V=M.Motel.Steps;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K P){M.Key(P,Hz);};
        const auto Wait=[&](Phase P)
        {
            for (int I=0;I<10*Hz && V.Now!=P;++I) Key(K::None);
            assert(V.Now==P && Read()==Old && B.Page==29 && B.Encode()==Old);
        };
        assert(B.Page==29 && B.DawnEcho==Echo && M.ChapterWarning.IsEmpty());
        M.Story.Lead=Hero::Utyug;
        Key(K::E);assert(!M.Motel.Active() && M.PassKey());
        assert(M.Story.Lead==Hero::Tsarev);
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        assert(!V.Active());
        M.Stage=false;Key(K::E);M.Stage=true;assert(!M.Motel.Active());
        M.Walker=Style%2;
        Key(K::E);assert(V.Now==Phase::Start);
        M.Camera=false;Key(K::None);M.Camera=true;assert(!V.Active());
        Key(K::E);Key(K::Tab);assert(!V.Active() && M.Story.Lead==Hero::Tsarev);
        Key(K::E);Wait(Phase::Rise);Key(K::BackSpace);assert(!M.Motel.Active() && Read()==Old);
        Key(K::E);Wait(Phase::Wait);Key(K::D);assert(V.Now==Phase::Slip);
        M.StepsSounds.clear();
        Key(K::R);assert(V.Now==Phase::Start && V.Clock==0. && !V.Misses);
        Wait(Phase::Wait);
        assert(V.Hurt==Hurt && V.Echo==Echo && !V.Mix);
        int Hits=0,Help=0,Misses=0;
        unsigned Mask=0;
        for (int Step=0;Step<6;++Step)
        {
            const auto Correct=Step%2 ? K::D:K::A;
            const auto Wrong=Step%2 ? K::A:K::D;
            const bool Lean=Style==2 || (Style==6 && Step<3) || (Style==7 && Step<2);
            const bool Slip=Style==3 || (Style==4 && Step==1);
            const bool Late=Style==5 || Style==6 || Style==7 || (Style==8 && Step>=4) ||
                (Style==9 && Step>=3);
            const int Open=(Hurt ? 6:5)*Hz/10,Close=Open+Hz/2;
            assert(V.Now==Phase::Wait && V.Done==Step);
            if (Lean || Slip)
            {
                if (Slip)
                {
                    if (Style==3)
                    {
                        for (int I=0;I<Open-1;++I) Key(K::None);
                        Key(Correct);
                    }
                    else Key(Wrong);
                    assert(V.Now==Phase::Slip && V.Done==Step && V.Misses==++Misses);
                    Wait(Phase::Support);
                }
                else Key(K::E);
                Wait(Phase::Wait);
                Key(K::E);assert(V.Braced && V.Help==Help);
                ++Help;
            }
            else
            {
                const int Frames=Late ? Close:Style==1 ? Close-1:Open;
                for (int I=0;I<Frames;++I) Key(K::None);
                assert(V.Beat()==!Late);
                if (!Late) ++Hits;
                else Mask|=1u<<Step;
            }
            Key(Correct);
            const auto Foot=Lean || Slip ? (Step%2 ? Event::HelpRight:Event::HelpLeft):
                (Step%2 ? Event::Right:Event::Left);
            assert(V.Now==Phase::Stride && M.StepsSounds.back()==Foot);
            Wait(Step==5 ? Phase::Rail:Phase::Wait);
        }
        assert(V.Hits==Hits && V.Help==Help && V.Done==6 && V.Misses==Misses);
        Wait(Phase::Ready);Key(K::Three);assert(V.Now==Phase::Ready);
        Key(K::E);assert(V.Now==Phase::Verse);
        Wait(Phase::Choose);
        if (!Echo) {Key(K::Three);assert(V.Now==Phase::Choose);}
        Key(K::Two);assert(V.Now==Phase::Play && M.StepsSounds.back()==Event::Clean);
        Key(K::E);Wait(Phase::Review);
        Key(Mix==1 ? K::One:Mix==2 ? K::Two:K::Three);
        assert(V.Now==Phase::Play && V.Mix==Mix && V.Late==Mask && M.LastStepsMask==Mask);
        assert(M.StepsSounds.back()==(Mix==1 ? Event::Voice:Mix==2 ? Event::Clean:Event::Duet));
        Wait(Phase::Review);
        const bool Together=Mix!=2 && (Hits>=4 || Help>=3);
        assert(V.Together()==Together && M.StepsSounds.size()==11u+Help+Misses);
        Key(K::E);
        assert(B.Page==30 && !M.ChapterRole() && !M.Motel.Active() && Read()==B.Encode());
        assert(B.StepsTogether==Together && B.OptionsNow().Count()==2+int(Together) && B.Choice[29]==Mix);
        const auto Saved=Read();
        APosadkaMode Next;
        Next.BeginChapters();
        auto& Book=Next.Chapters.Book;
        assert(Next.ChapterWarning.IsEmpty() && Book.Encode()==Saved && Book.Page==30);
        assert(Next.PassKey() && Next.ChapterRole());
        assert(Book.StepsLate==(Mix==2 ? 0:Mask));
        Next.Key(K::I,Hz);
        assert(Next.StepsSounds.size()==1 && Next.StepsSounds.back()==M.StepsSounds.back());
        assert(Next.LastStepsMask==Book.StepsLate);
        Next.Key(K::E,Hz);
        assert(Next.StepsSounds.size()==2 && Book.Page==30 && Read()==Saved);
        const int PriorStops=Next.StepsStops;
        Next.Key(K::Three,Hz);
        if (!Together) {assert(Book.Page==30);Next.Key(K::Two,Hz);}
        assert(Book.Page==31 && Book.OptionsNow().Count()==2+int(Together));
        assert(Next.StepsStops==PriorStops+1);
        Csv<<Hz<<','<<Echo<<','<<Hurt<<','<<Mix<<','<<Style<<','<<Hits<<','<<Help<<','<<Misses<<','<<Mask<<','
           <<M.StepsSounds.size()<<','<<Together<<','<<Book.Extra(30)<<','<<(Book.OptionsNow().Count()==3)
           <<','<<Saved.size()<<'\n';
        Next.Key(K::BackSpace,Hz);assert(Book.Page==30 && Read()==Saved);
        Next.Key(K::BackSpace,Hz);assert(Book.Page==29 && !Book.StepsTogether && Read()==Old);
        ++Runs;Solos+=Together;
    }
    for (int Hz:{30,60,120}) for (int Trouble=0;Trouble<5;++Trouble)
    {
        const auto Rehearsal=StepsReview::Start();
        auto History=DawnReview::History(3);
        const auto Other=History.Encode();
        assert(History.Record(3,true));
        History.DawnEcho=true;
        Store(History.Encode());
        APosadkaMode M;
        M.BeginChapters();
        M.Key(K::E,Hz);
        assert(M.Motel.Steps.Echo==Rehearsal.Steps.Echo);
        for (int I=0;I<(Trouble==4 ? 31:27)*120;I+=120/Hz)
        {
            const auto Input=StepsReview::Keys(I,3);
            M.Key(Input.Left ? K::A:Input.Right ? K::D:Input.Act ? K::E:Input.Pick ? K::Three:K::None,Hz);
        }
        const auto& V=M.Motel.Steps;
        const int Stops=M.StepsStops;
        assert(V.Now==(Trouble==4 ? Phase::Review:Phase::Play));
        if (Trouble==0) M.Key(K::BackSpace,Hz);
        if (Trouble==1) {M.Story.Lead=Hero::Utyug;M.Key(K::None,Hz);}
        if (Trouble==2) {M.Pursuit.Stars=1;M.Key(K::None,Hz);}
        if (Trouble==3) M.Key(K::R,Hz);
        if (Trouble==4) {Store(Other);M.Key(K::E,Hz);}
        assert(M.StepsStops==Stops+1 && V.Active()==(Trouble==3));
        if (V.Active()) assert(V.Now==Phase::Start && V.T==0 && !V.Mix && !V.Late);
        assert(M.ChapterWarning.IsEmpty()==(Trouble!=4));
        assert(Read()==(Trouble==4 ? Other:History.Encode()));
    }
    std::printf("Steps: %d journeys, %d solos, retake, save, handover and rewind OK\n",Runs,Solos);
}
