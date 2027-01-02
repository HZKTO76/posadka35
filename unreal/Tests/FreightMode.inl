// Тот же TickFreight, что используется при поездке, с тестовыми контроллером и POI.
void FreightInputs(int Hz,int Route,bool Slip,bool Truth,int Marks)
{
    using State=PosadkaVerse::Recording::State;
    using Leg=PosadkaFreight::Trip::Leg;
    APosadkaMode M;
    auto& B=M.Chapters.Book;
    auto& F=M.Freight;
    auto& V=M.Verse;
    for (int I=0;I<3;++I) assert(B.Record(Route==2 ? 3:1,true));
    M.SaveChapters();
    auto Confirm=[&]()
    {
        APosadkaMode New;
        New.BeginChapters();
        assert(New.ChapterWarning.IsEmpty() && !New.Verse.Live());
        assert(New.Chapters.Book.Encode()==B.Encode());
        assert(New.Freight.Next==F.Next && New.Freight.Route==F.Route && New.Freight.Bumped==F.Bumped);
        assert(New.Freight.Crate.Loose==F.Crate.Loose);
        if (B.Page<=4) assert(std::string_view(New.ChapterPoint())==M.ChapterPoint());
    };
    auto Key=[&](K Button){M.Key(Button,Hz);};
    M.Story.Lead=Hero::Utyug;
    Key(K::E);
    assert(!F.Offer);
    M.Story.Lead=Hero::Tsarev;
    M.Car->At.X=4501;
    Key(K::E);
    assert(!F.Offer);
    M.Car->At.X=4500;
    Key(K::E);
    assert(F.Offer);
    Key(K::One);
    assert(F.Moving());
    Key(K::BackSpace);
    assert(!F.Moving());
    Confirm();
    Key(K::E);
    Key(Route==1 ? K::One:K::Two);
    assert(F.Next==Leg::Half && std::string_view(M.ChapterPoint())==(Route==1 ? "дк":"стадион"));
    Confirm();
    M.Car->At.X=4501;
    Key(K::E);
    assert(F.Next==Leg::Half);
    M.Car->At.X=4500;
    M.Story.Lead=Hero::Utyug;
    Key(K::E);
    M.Story.Lead=Hero::Tsarev;
    M.Pursuit.Stars=1;
    Key(K::E);
    M.Pursuit.Stars=0;
    assert(F.Next==Leg::Half);
    M.Steady=false;
    if (Slip)
    {
        for (int I=0;I<2;++I)
        {
            F.Crate.Step(18,0,0,1./120);
            F.Crate.Step(0,0,0,1./120);
            assert(F.Crate.Loose);
            Key(K::E);
            assert(F.Next==Leg::Half && F.Bumped && F.Crate.Loose);
            Confirm();
            M.Steady=true;
            Key(K::E);
            assert(!F.Crate.Loose && F.Next==Leg::Half);
            Confirm();
            M.Steady=false;
        }
    }
    Key(K::None);
    assert(F.Next==Leg::Pump && std::string_view(M.ChapterPoint())=="азс");
    Confirm();
    Key(K::E);
    assert(B.Page==3);
    M.Steady=true;
    Key(K::E);
    assert(B.Page==4 && B.Choice[3]==Route && F.Next==Leg::Done && B.DemoDamaged==Slip);
    Key(K::I);
    Key(K::Three);
    assert(B.Page==4 && M.Chapters.Open==Slip && (V.Now==State::Choose)==!Slip);
    Key(Slip ? K::I:K::BackSpace);
    Confirm();
    Key(K::E);
    Key(K::One);
    assert(V.Live());
    Key(K::BackSpace);
    assert(!V.Live() && M.Takes==M.Stops);
    Key(K::E);
    Key(K::Two);
    V.T=8.-.5/Hz;
    M.Camera=false;
    Key(K::None);
    assert(V.Now==State::Idle && M.Stops==M.Takes);
    M.Camera=true;
    Confirm();
    Key(K::E);
    Key(Truth ? K::One:K::Two);
    assert(V.Live() && V.Roof==(Route==2) && V.Clean!=Slip);
    V.T=2.30;
    Key(K::E);
    assert(V.Hits==1);
    Key(K::R);
    assert(V.Hits==0 && V.T<.04);
    for (int I=1;I<8*Hz;++I) Key((V.Window()&Marks) ? K::E:K::None);
    assert(M.Stops==M.Takes && V.Now==State::Review && V.Hits==Marks && B.Page==4);
    Confirm();
    Key(K::E);
    const bool Demo=Truth && !Slip && Marks==3;
    assert(B.Page==5 && B.Choice[4]==(!Truth ? 2:Demo ? 3:1) && !M.Chapters.Open);
    Key(K::I);
    assert(M.Chapters.Open);
    assert(B.Friendship()==(Truth ? 1:-1) && (B.OptionsNow().Count()==3)==Demo);
    Confirm();
    Key(K::Three);
    assert(B.Page==(Demo ? 6:5));
    if (Demo) assert(std::string_view(B.Recall()).find("Скорая")!=std::string_view::npos);
    if (Demo) Key(K::BackSpace);
    Key(K::BackSpace);
    assert(B.Page==4 && F.Next==Leg::Idle);
    assert(B.DemoDamaged==Slip && (B.OptionsNow().Count()==2)==Slip);
    Confirm();
    Key(K::I);
    Key(K::E);
    Key(K::One);
    assert(V.Live() && V.Clean==!Slip);
    Key(K::BackSpace);
    M.Stage=false;
    Key(K::E);
    Key(K::One);
    assert(M.Chapters.Open && !V.Live() && M.Takes==M.Stops && B.Page==4);
    Key(K::Two);
    assert(B.Page==5 && B.OptionsNow().Count()==2);
    Confirm();
    while (B.Page<9) assert(B.Record(1,true));
    PosadkaCafe::Trip Return;
    Return.Next=PosadkaCafe::Stop::Lot;
    PosadkaChapters::Reading Loaded;
    PosadkaCafe::Trip Again;
    assert(Again.Load(Return.Save(B),Loaded) && Loaded.DemoDamaged==Slip && Again.Active());
    while (!Loaded.Finished()) assert(Loaded.Record(1,true));
    assert(Loaded.Encode().size()<128 && Loaded.Decode(Loaded.Encode()) && Loaded.DemoDamaged==Slip);
    while (Loaded.Page>3) assert(Loaded.Undo());
    assert(!Loaded.DemoDamaged && Loaded.Encode().starts_with("P35C1/"));
}

void CheckFreight(const fs::path& Root)
{
    PosadkaChapters::Reading Book;
    PosadkaFreight::Trip F;
    PosadkaCafe::Trip C;
    for (auto Bad:{"F1/","F1/200/P35C1/111.","F1/139/P35C1/1111.","F1/310/P35C1/111.",
                   "F1/232/P35C1/1112.","F1/130/P35C1/1112.","F1/110/P35C1/11.",
                   "F1/110/K1/1/P35C1/111.","F1/111/P35C1/1111.","P35C2/1/111.","P35C2/1/11113.",
                   "F1/131/P35C1/1111.","F1/130/P35C2/1/1111.","P35C2/2/1111."})
        assert(!F.Load(Bad,Book,C) && !Book.Page && !F.Moving() && !C.Active());
    int N=0;
    for (int Hz:{30,60,120}) for (int Route:{1,2}) for (bool Slip:{true,false})
        for (bool Truth:{true,false}) for (int Marks=0;Marks<4;++Marks)
        {
            FPaths::Root=(Root/("freight-"+std::to_string(++N))).string();
            FreightInputs(Hz,Route,Slip,Truth,Marks);
        }
    std::printf("Freight mode: %d routes and verses, checkpoint reloads and 14 invalid journals OK\n",N);
}
