// Продолжение ThroughMotel на том же контроллере и реальном журнале.
// Стенд подаёт стоянки и состояние посадки. Управление и выборы идут через TickChapters.
void ThroughDawn(APosadkaMode& M,int Hz,int Path,int& Reloads,std::ofstream& Stops,const auto& Step)
{
    using Dawn=PosadkaDawn::Phase;
    using Balcony=PosadkaSteps::Phase;
    using Club=PosadkaDelights::Phase;
    const auto& B=M.Chapters.Book;
    const auto& Trip=M.Motel.Trip;
    const auto& Feet=M.Motel.Steps;
    const auto& Act=M.Motel.Show;
    const bool Brace=Path==1,Echo=Path==2;
    const int Route=Echo ? 3:Brace ? 1:4;
    const auto Stop=[&](int Page,const char* Label)
    {
        APosadkaMode Cold;
        Cold.BeginChapters();
        const auto& Saved=Cold.Chapters.Book;
        assert(B.Page==Page && B.Encode()==Saved.Encode() && M.ChapterDisk==Cold.ChapterDisk);
        assert(Cold.ChapterWarning.IsEmpty() && !Cold.Chapters.Open && !Cold.Motel.Active());
        assert(Saved.DawnEcho==B.DawnEcho && Saved.StepsLate==B.StepsLate &&
               Saved.StepsTogether==B.StepsTogether && Saved.DelightsPass==B.DelightsPass);
        if (Page==28)
        {
            const auto& Copy=Cold.Motel.Trip;
            assert(Copy.Now==Trip.Now && Copy.Route==Route && Copy.Hurt==Brace &&
                   Copy.Hidden==Brace && Copy.Voice==(Path==0));
        }
        else assert(!Cold.Motel.Trip.Active());
        const bool Partner=M.Story.Lead==Hero::Utyug;
        assert(M.Car->Pilot->HasRole(Partner));
        ++Reloads;
        Stops<<Path<<','<<Hz<<','<<Page<<','<<Label<<','<<(Partner ? "Утюг":"Царёв")<<','
             <<M.Car->At.X*.01<<','<<M.Car->At.Y*.01<<",,0,"<<M.ChapterDisk<<'\n';
    };
    const auto Wait=[&](const auto& Take,auto Phase)
    {
        for (int I=0;I<18*Hz && Take.Now!=Phase;++I) Step(K::None);
        assert(Take.Now==Phase);
    };
    const auto Together=[&](K L,K R)
    {
        const auto Saved=M.ChapterDisk;
        M.User.Chord=R;
        Step(L);
        M.User.Chord=K::None;
        assert(Saved==M.ChapterDisk);
    };
    const auto Park=[&](int Target)
    {
        const auto P=PosadkaDawn::Road::Target(Target);
        M.Car->At={P.X*100.,P.Y*100.,0.};
    };
    // Мировой актёр каталки удаляется UpdateRiverWorld при выходе из №22.
    M.WardRun.Ready=false;
    assert(M.Walker && B.Page==28 && M.Story.Lead==Hero::Utyug && M.ChapterRole());
    Step(K::E);
    Together(K::One,K::Two);
    assert(Trip.Now==Dawn::Offer && !Trip.Route);
    Step(Brace ? K::One:K::Three);
    assert(Trip.Route==Route && Trip.Now==Dawn::Outbound);
    Stop(28,"путь за лекарствами");
    Step(K::F);
    M.Walker=false;
    Step(K::Tab);
    assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
    Park(Route);
    Step(K::E);
    assert(Trip.Now==Dawn::Collect);
    Together(K::One,K::Two);
    assert(Trip.Now==Dawn::Collect && !Trip.Wait);
    Step(Echo ? K::One:Brace ? K::Two:K::Three);
    assert(Trip.Now==Dawn::Home);
    Stop(28,"коробка");
    Park(2);
    Step(K::E);
    Wait(Trip,Dawn::Ask);
    Together(K::One,K::Two);
    assert(Trip.Now==Dawn::Ask);
    Step(Brace ? K::Two:K::One);
    for (int F=1;F<2*Hz;++F)
        Step(!Brace && (F==Hz*2/3 || (Echo && F==Hz*3/2)) ? K::E:K::None);
    Wait(Trip,Dawn::Review);
    assert(Trip.Silent==Brace && Trip.Duet()==Echo && Trip.Missed==(Path==0));
    Together(K::E,K::R);
    assert(Trip.Ready());
    Step(K::E);
    assert(B.Page==29 && B.DawnEcho==Echo && !M.ChapterRole());
    Step(K::Tab);
    assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
    Stop(29,"передача Царёву");
    Step(K::E);
    assert(Feet.Echo==Echo && Feet.Hurt==Brace);
    for (int I=0;I<6;++I)
    {
        Wait(Feet,Balcony::Wait);
        if (Brace && I<3)
        {
            Step(K::E);
            Wait(Feet,Balcony::Wait);
            assert(Feet.Braced);
        }
        else
        {
            const int Frames=Echo && I==4 ? Hz*6/5:Hz*4/5;
            for (int J=0;J<Frames;++J) Step(K::None);
        }
        Step(I%2 ? K::D:K::A);
        assert(Feet.Now==Balcony::Stride);
    }
    Wait(Feet,Balcony::Ready);
    Step(K::E);
    Wait(Feet,Balcony::Choose);
    Together(K::One,K::Two);
    assert(!Feet.Mix && Feet.Now==Balcony::Choose);
    Step(Echo ? K::Three:Brace ? K::Two:K::One);
    Wait(Feet,Balcony::Review);
    assert(Feet.Mix==Path+1 && Feet.Help==3*int(Brace) && Feet.Hits==(Brace ? 3:Echo ? 5:6));
    Step(K::E);
    assert(B.Page==30 && B.StepsTogether==!Brace && B.StepsLate==(Echo ? 16u:0u));
    Step(K::Tab);
    assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
    Stop(30,"передача Утюгу");
    Step(K::E);
    Wait(Act,Club::Ready);
    Step(K::E);
    assert(Act.Mix==Path+1 && M.ClubMask==B.StepsLate);
    for (int F=1;F<6*Hz;++F)
    {
        bool Tap=false;
        for (int I=0;I<(Brace ? 5:6);++I)
        {
            const int Ms=920+760*I+(Echo && I==4 ? 165:0);
            Tap|=F==(Ms*Hz+500)/1000;
        }
        Step(Tap ? K::E:K::None);
    }
    Wait(Act,Club::Choose);
    Together(K::One,K::Two);
    assert(!Act.Choice && Act.Hits==(Brace ? 31u:63u) && Act.Solo()==!Brace);
    Step(Echo ? K::Three:Brace ? K::One:K::Two);
    Wait(Act,Club::Review);
    Step(K::E);
    assert(B.Page==31 && B.DelightsPass==Echo && (B.OptionsNow().Count()==3)==Echo);
    Stop(31,"кассир");
}
