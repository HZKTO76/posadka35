// Продолжение FirstShift. Не меняем журнал, роли и выборы напрямую.
// Координаты контрольных остановок подставляются вместо вождения и стриминга UE.
void ToHospital(APosadkaMode& M,int Hz,int Path,int& Reloads,std::ofstream& Stops,const auto& Step)
{
    using namespace PosadkaRiver;
    const auto& B=M.Chapters.Book;
    auto& V=M.River;
    auto& Song=M.BeatRide;
    const auto Save=[&](int Page,const char* Place)
    {
        assert(B.Page==Page && !M.Chapters.Open);
        APosadkaMode Cold;
        Cold.BeginChapters();
        assert(Cold.ChapterWarning.IsEmpty() && Cold.ChapterDisk==M.ChapterDisk);
        assert(Cold.Chapters.Book.Encode()==B.Encode());
        if (Page>=18)
        {
            assert(Cold.Story.Lead==Hero::Utyug && Cold.Car->Pilot->HasRole(true));
            assert(Cold.BeatRide.Taken==Song.Taken && Cold.BeatRide.Line==Song.Line);
            assert(Cold.BeatRide.Answers==Song.Answers && !Cold.BeatRide.Playing());
        }
        ++Reloads;
        Stops<<Path<<','<<Hz<<','<<Page<<','<<Place<<','
             <<(M.Story.Lead==Hero::Utyug ? "Утюг":"Царёв")<<','
             <<M.Car->At.X*.01<<','<<M.Car->At.Y*.01<<",,0,"<<M.ChapterDisk<<'\n';
    };
    const auto Wait=[&](int Frames){while (Frames-- >0) Step(K::None);};
    const auto Together=[&](K First,K Second)
    {
        M.User.Chord=Second;
        Step(First);
        M.User.Chord=K::None;
    };
    const auto DriveTo=[&](Site Mark,double Ahead)
    {
        const double C=std::cos(Mark.Yaw),S=std::sin(Mark.Yaw);
        const double X=Mark.X+Ahead*C,Y=Mark.Y+Ahead*S;
        M.Car->At={100.*X,100.*Y,167.};
        M.Car->Forward={C,S};
        V.Road(X,Y,C,S);
        V.Ready=true;
    };
    const auto WalkTo=[&](Site Mark)
    {
        M.Walker=true;
        V.Foot(Mark.X+1.45*std::cos(Mark.Yaw),Mark.Y+1.45*std::sin(Mark.Yaw),
            Mark.Yaw+3.141592653589793,true,B.Page);
        Together(K::E,K::One);
        Together(K::E,K::Enter);
        assert(!V.Open());
        Step(K::E);
    };

    DriveTo(Bus,-10.);
    assert(V.Stopped && V.EndM>32.);
    Together(K::Three,K::Enter);
    assert(!V.Open());
    if (!Path)
    {
        Step(K::E);
        assert(V.Now==Beat::Battery);
        Wait(2*Hz);
        Step(K::E);
        M.User.HoldingE=true;
        Wait(13*Hz/10-1);
        M.User.HoldingE=false;
        Step(K::None);
        assert(V.Moving);
        Wait(24*Hz/10);
    }
    else if (Path==1)
    {
        Step(K::Three);
        assert(!V.Open());
        DriveTo(Parking,0.);
        Step(K::E);
        assert(V.Now==Beat::Bypass);
        Wait(14*Hz/10);
    }
    else
    {
        Step(K::Three);
        assert(V.Now==Beat::Call);
        Wait(27*Hz/10);
    }
    assert(V.Now==Beat::Review && V.Pick==Path+1);
    Step(K::E);
    Save(16,"после автобуса");
    DriveTo(Parking,0.);
    WalkTo(Bank);
    assert(V.Now==Beat::Locker && V.NearDoor);
    for (int I=1;I<=5*Hz;++I)
        Step(I==3*Hz || (Path!=1 && I==33*Hz/10) ? K::E:K::None);
    assert(V.Now==Beat::Review && V.Pick==(Path==1 ? 1:2));
    Step(K::E);
    Save(17,"ячейки");
    if (Path==2) Step(K::Tab);
    WalkTo(Landing);
    assert(V.Now==Beat::Ramp && V.AtRamp);
    for (int I=1;I<=4*Hz;++I) Step(I==195*Hz/100 ? K::E:K::None);
    assert(V.Now==Beat::Review && V.Pick==(Path==1 ? 2:1));
    Step(K::E);
    Save(18,"трап");
    if (Path!=2)
    {
        Together(K::E,K::Tab);
        assert(M.Story.Lead==Hero::Tsarev);
        Step(K::Tab);
    }
    assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
    M.Walker=false;
    Together(K::E,K::Two);
    Together(K::E,K::Tab);
    assert(!Song.Taken && M.ChapterRole());
    Step(K::E);
    assert(Song.Taken);
    Save(18,"стоянка");
    M.Steady=false;
    const auto& Bay=PosadkaBeat::Bay;
    int Answers=0;
    for (int Line=0;Line<3;++Line)
    {
        const double Mark=Line==0 ? 729.:Line==1 ? 484.:234.;
        M.Car->At={(Bay.X-Mark)*100.,Bay.Y*100.,-27.};
        Step(K::None);
        assert(Song.Playing() && Song.T==0.);
        const bool Join=Path==0 || (Path==2 && Line!=0);
        for (int I=1;I<=52*Hz/10;++I)
        {
            if (I==26*Hz/10) Together(K::Tab,K::E);
            else if (I==28*Hz/10) Together(K::One,K::E);
            else Step(I==3*Hz && Join ? K::E:K::None);
            if (I==29*Hz/10)
                assert(!Song.Hit && std::abs(Song.T-2.9)<1.e-5 && M.ChapterRole());
        }
        Answers+=Join;
        assert(Song.Line==Line+1 && Song.Answers==Answers && !Song.Playing());
        Save(18,"припев");
    }
    M.Steady=true;
    M.Car->At={Bay.X*100.,Bay.Y*100.,-27.};
    M.Car->Forward={1.,0.};
    Step(K::Tab);
    assert(M.Story.Lead==Hero::Utyug && B.Page==18);
    Step(K::E);
    assert(!Song.Taken && B.Choice[18]==(Answers>=2 ? 2:1));
    Save(19,"црб");
    auto Later=B;
    for (int I=19;I<=21;++I) assert(Later.Record(1,true));
    assert((Later.OptionsNow().Count()==3)==(Answers>=2));
}
