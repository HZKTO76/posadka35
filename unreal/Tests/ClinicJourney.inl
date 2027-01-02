// После ToHospital. Стоянки и шаги задаёт стенд, за рулём скорой работаем
// только газом, тормозом, рулём и сиреной через настоящий TickChapters.
void ToMotel(APosadkaMode& M,int Hz,int Path,int& Reloads,std::ofstream& Stops,const auto& Step)
{
    using YardStep=PosadkaSmoke::Step;
    using PosadkaWest::Stage;
    const auto& B=M.Chapters.Book;
    auto& Yard=M.AshYard;
    auto& Ward=M.WardRun;
    auto& Van=M.WestRun;
    const auto Save=[&](int Page,const char* Place)
    {
        assert(B.Page==Page && !M.Chapters.Open && M.ChapterRole());
        assert(M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        APosadkaMode Cold;
        Cold.BeginChapters();
        assert(Cold.ChapterWarning.IsEmpty() && Cold.ChapterDisk==M.ChapterDisk);
        assert(Cold.Chapters.Book.Encode()==B.Encode() && Cold.ChapterRole());
        assert(Cold.Story.Lead==Hero::Utyug && Cold.Car->Pilot->HasRole(true));
        assert(Cold.AshYard.Now==YardStep::Street && Cold.AshYard.Bag==Yard.Bag);
        assert(Cold.AshYard.Safe==Yard.Safe && Cold.AshYard.Outcome==Yard.Outcome);
        assert(!Cold.WardRun.Open() && !Cold.WestRun.Active());
        assert(Cold.WestNote.Pick==M.WestNote.Pick && Cold.WestNote.Jolts==M.WestNote.Jolts);
        assert(Cold.WestNote.Strapped==M.WestNote.Strapped && Cold.WestNote.Loud==M.WestNote.Loud);
        ++Reloads;
        const auto& Road=PosadkaWest::Path();
        const auto Point=Road.Interpolate(Page==23 ? Road.Length():Van.At);
        const bool Ambulance=Page==23 || Van.Active();
        Stops<<Path<<','<<Hz<<','<<Page<<','<<Place<<",Утюг,"
             <<(Ambulance ? Point.X:M.Car->At.X*.01)<<','<<(Ambulance ? Point.Y:M.Car->At.Y*.01)
             <<",,0,"<<M.ChapterDisk<<'\n';
    };
    const auto Wait=[&](int Frames){while (Frames-- >0) Step(K::None);};
    const auto Together=[&](K First,K Second)
    {
        M.User.Chord=Second;
        Step(First);
        M.User.Chord=K::None;
    };
    const auto Park=[&](PosadkaRiver::Site At,double Height)
    {
        M.Walker=false;
        M.Car->At={100.*At.X,100.*At.Y,Height};
        M.Car->Forward={std::cos(At.Yaw),std::sin(At.Yaw)};
    };

    // №19. Номер Михи доступен только после выступления и дуэта.
    assert(B.Page==19 && B.HasCrewNumber()==(Path!=1));
    Park(PosadkaSmoke::PullIn,11.);
    Yard.Ready=true;
    Together(K::E,K::One);
    assert(Yard.Now==YardStep::Street);
    Step(K::E);
    assert(Yard.Parked && Yard.Now==YardStep::Call);
    Together(K::One,K::Two);
    assert(!Yard.Pick);
    if (Path==1) {Step(K::Three);assert(!Yard.Pick);}
    const int Call=Path==0 ? 3:Path==1 ? 1:2;
    Step(Call==1 ? K::One:Call==2 ? K::Two:K::Three);
    assert(Yard.Now==YardStep::Reply && Yard.Pick==Call);
    Wait(48*Hz/10);
    assert(Yard.Now==YardStep::Review);
    Step(K::E);
    assert(B.Choice[19]==Call);
    Save(20,"звонок");

    // №20. Одинаковые 1,6 с дают промах в одиночку и успех с соседями.
    Yard.Ready=M.Walker=true;
    constexpr double Pi=3.141592653589793;
    const auto Walk=[&](PosadkaRiver::Site At,double Along,double Side,double Facing,bool Still=true)
    {
        const double C=std::cos(At.Yaw),S=std::sin(At.Yaw);
        Yard.Walk(PosadkaSmoke::PullIn,At.X+Along*C-Side*S,At.Y+Along*S+Side*C,At.Yaw+Facing,true,Still);
    };
    const auto TakeBag=[&]()
    {
        Walk(PosadkaSmoke::PullIn,-.65,1.42,-Pi/2);
        Step(K::E);
        assert(Yard.Now==YardStep::Bag);
        Wait(14*Hz/10);
        assert(Yard.Bag && Yard.Now==YardStep::Street);
        Save(20,"сумка");
    };
    if (Path==2) TakeBag();
    Walk(PosadkaSmoke::Wicket,1.72,.45,Pi);
    Step(K::E);
    assert(Yard.Now==YardStep::Listen);
    Wait(Hz/2);
    Step(K::E);
    assert(Yard.Now==YardStep::Hold);
    M.User.HoldingE=true;
    Wait(Path==0 ? Hz:16*Hz/10);
    M.User.HoldingE=false;
    Step(K::None);
    if (Path==1)
    {
        assert(!Yard.Outcome && Yard.Now==YardStep::Miss);
        Step(K::One);
    }
    const int Outcome=Path==1 ? 1:Yard.Bag ? 2:3;
    assert(Yard.Outcome==Outcome && Yard.Now==YardStep::Swing);
    Save(20,"калитка");
    Wait(4*Hz/5);
    assert(Yard.Now==YardStep::Lead);
    for (int I=0;I<7*Hz && !Yard.Safe;++I)
    {
        Walk(PosadkaSmoke::Outside,std::min(0.,Yard.Along-9.),0.,0.,false);
        assert(Yard.Walking);
        Step(K::None);
    }
    assert(Yard.Safe && Yard.Now==YardStep::Clear && Yard.AtExit);
    Save(20,"соседка");
    Wait(25*Hz/10);
    if (Path!=2) TakeBag();
    Step(K::None);
    assert(Yard.Now==YardStep::Ward);
    Wait(3*Hz);
    assert(Yard.Now==YardStep::Finish);
    Step(K::E);
    assert(B.Choice[20]==Outcome && !Yard.Safe && !Yard.Bag && !Yard.Outcome);
    Save(21,"вызов из ЦРБ");

    // №21. Поздний захват каталки на 4,4 с спасает только ответный стук.
    const auto& Spot=PosadkaWard::PullOver;
    Park(Spot,-25.3);
    M.Walker=Ward.Ready=true;
    const auto& P=PosadkaBeat::Cot;
    Ward.Foot(P.X+1.65*std::sin(P.Yaw),P.Y-1.65*std::cos(P.Yaw),Spot.Yaw,true,true);
    assert(Ward.AtGrip);
    Step(K::E);
    assert(Ward.Open() && Ward.Parked);
    const int Grip=Path==2 ? 7*Hz/2:44*Hz/10;
    for (int I=0;I<7*Hz;++I)
    {
        M.User.HoldingE=I>=Grip;
        Step(I==Grip || (Path==0 && I==3*Hz/2) ? K::E:K::None);
    }
    M.User.HoldingE=false;
    assert(Ward.Review() && Ward.Caught==(Path!=1) && Ward.Knock==(Path==0));
    Step(K::E);
    assert(B.First(21)==(Path!=1));
    Save(22,"каталка");

    // №22. Тихий объезд, разгон напрямик без ремня и объезд с сиреной.
    const auto Board=[&]()
    {
        M.Walker=Van.Ready=Van.InPlace=Van.Near=true;
        Step(K::E);
    };
    Board();
    assert(Van.Now==Stage::Loading && Van.Hurt==(Path==1) && Van.Duet==(Path!=1));
    Wait(2*Hz);
    if (Path!=1) Step(K::E);
    for (int I=0;I<7*Hz && Van.Now==Stage::Loading;++I) Step(K::None);
    assert(Van.Running() && Van.Strapped==(Path!=1));
    const auto Drive=[&]()
    {
        int Frames=0;
        assert(Van.Running());
        while (Van.Running() && Frames<1200*Hz)
        {
            K Button=K::None;
            if (Path!=1 && Van.Next>=0. && Van.Next<85.)
            {
                if (Van.Signal) Button=Van.Signal<0 ? K::A:K::D;
                else if (Path==2 && !Van.Siren) Button=K::H;
                else if (!Path && Van.Speed>6.55) Button=K::S;
            }
            else if (Van.Siren) Button=K::H;
            M.User.WestGas=Button!=K::S;
            Step(Button);
            ++Frames;
            assert(Van.Speed>=0. && Van.Speed<=21.51 && Van.At<=Van.Stop+.001);
        }
        M.User.WestGas=false;
        assert(Frames>Hz && Frames<1200*Hz && !Van.Speed && !Van.Siren && !Van.Remaining());
    };
    Drive();
    assert(Van.Now==Stage::Question && !Van.NeedHelp());
    Wait(24*Hz/10);
    assert(Van.NeedHelp());
    Together(K::One,K::Two);
    assert(!Van.Pick);
    if (Path==1) {Step(K::Three);assert(!Van.Pick);}
    const int Choice=Path==0 ? 3:Path==1 ? 2:1;
    Step(Choice==1 ? K::One:Choice==2 ? K::Two:K::Three);
    assert(Van.Now==Stage::Reply && Van.Pick==Choice && M.WestNote.Pick==Choice);
    assert(M.ChapterDisk.starts_with("W22/"));
    Save(22,"съезд");
    Step(K::BackSpace);
    assert(!Van.Active());
    Board();
    assert(Van.Now==Stage::Reply && Van.Pick==Choice && Van.At==Van.Stop);
    Wait(4*Hz);
    Drive();
    assert(Van.Now==Stage::Finish && Van.Jolts+Van.Avoided==int(std::size(PosadkaWest::Bays)));
    const int Pass=Van.Pass();
    Step(K::E);
    assert(!Van.Active() && !M.WestNote.Pick && B.WestPass==Pass && B.Choice[22]==Choice);
    assert(B.QuietRun()==(Path!=2) && B.SoftRun()==(Path!=1) && B.BagSecured()==(Path!=1));
    Save(23,"Старлет");

    // Проверка отложенных возможностей на копии, без правок живого журнала.
    auto Later=B;
    assert(Later.Record(1,true));
    assert((Later.OptionsNow().Count()==3)==(Path==0));
    assert(Later.Record(Path==0 ? 3:1,true));
    while (Later.Page<28) assert(Later.Record(1,true));
    assert((Later.OptionsNow().Count()==3)==(Path==0));
    while (Later.Page<34) assert(Later.Record(1,true));
    assert((Later.OptionsNow().Count()==3)==(Path==0));
}
