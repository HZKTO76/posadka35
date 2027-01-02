// №13–14. Проверяем сам TickChapters вместе с записью, выбором героя и границами.
void CheckRow(const fs::path& Root)
{
    using PosadkaRow::Part;
    int Cases=0,Pickup=0,Recorded=0,Declined=0;
    for (int Hz:{30,60,120}) for (int Lead:{0,1}) for (int Release:{1,2,3})
    for (int Material:{1,3}) for (int Pick:{1,2,3}) for (bool Hit:{false,true})
    for (int Phone:{1,2,3}) for (bool Caught:{false,true})
    {
        const bool Eligible=Release!=2 && Material==3;
        if ((Pick==3 && !Eligible) || (Phone==3 && !(Pick==3 && Hit)) || (Caught && Phone!=3)) continue;
        FPaths::Root=(Root/("row-"+std::to_string(++Cases))).string();
        APosadkaMode M;
        auto& V=M.RowScene;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K Input,K Chord=K::None)
        {
            M.User.Chord=Chord;
            M.Key(Input,Hz);
            M.User.Chord=K::None;
        };
        const auto Choose=[&](int N){Key(N==1 ? K::One:N==2 ? K::Two:K::Three);};
        const auto Reload=[&]()
        {
            APosadkaMode Other;
            Other.BeginChapters();
            assert(Other.ChapterWarning.IsEmpty() && Other.Chapters.Book.Encode()==B.Encode());
            assert(!Other.RowScene.Open() && !Other.Remix.Open());
        };
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,Material,Release}) assert(B.Record(N,true));
        M.Story.Lead=Lead ? Hero::Utyug:Hero::Tsarev;
        M.SaveChapters();
        M.Car->At.X=4500.1;
        assert(B.Page==13 && std::string_view(M.ChapterPoint())=="дк" && B.TwoMics()==Eligible);
        Key(K::E); assert(!V.Open());
        M.Car->At.X=4500.;
        M.Stage=false;
        Key(K::E,K::One); assert(!V.Open());
        Key(K::E);
        Key(K::One,K::Two);
        Key(K::Two,K::E);
        assert(V.Now==Part::Menu);
        Key(K::One);
        assert(!V.Open() && V.NoStage && B.Page==13);
        M.Stage=true;
        Key(K::E); Key(K::One); assert(V.Live());
        M.Camera=false; Key(K::None); M.Camera=true;
        assert(!V.Open() && B.Page==13 && V.NoStage);
        Key(K::E); Key(K::One); Key(K::F6); assert(!V.Open());
        if (Pick==3)
        {
            Key(K::I); assert(M.Chapters.Open);
            Key(K::Three); assert(!M.Chapters.Open);
        }
        else
        {
            Key(K::E);
            if (!Eligible) { Key(K::Three);assert(V.Now==Part::Menu); }
            Choose(Pick);
        }
        const bool Refusal=Pick==1 && Release==2;
        assert(V.Live() && V.Scene.Friend==bool(Lead) && V.Scene.Refusal==Refusal);
        Key(K::E); Key(K::R);
        assert(!V.Scene.Hit);
        for (int I=1;I<12*Hz;++I)
        {
            if (I==6*Hz-1) Key(K::E,K::Three);
            else Key(I==6*Hz && Hit ? K::E:I==2*Hz ? K::Tab:K::None);
            assert(B.Page==13);
            if (I==8*Hz) Reload();
        }
        assert(V.Now==Part::Review && V.Scene.Hit==(Hit && !Refusal));
        assert(M.RowEchoes==int(Hit && !Refusal) && V.Scene.Answers()==(Pick==1 && (Hit || Refusal)));
        Pickup+=M.RowEchoes;
        Declined+=Refusal;
        Key(K::E,K::One);
        assert(B.Page==13 && V.Now==Part::Review);
        Key(K::E);
        assert(B.Page==14 && !V.Open() && B.Choice[13]==(Refusal || Hit ? Pick:2));
        if (Refusal) assert(std::string_view(B.Recall()).find("удалил")!=std::string_view::npos);
        assert(M.Story.Lead==(Lead ? Hero::Utyug:Hero::Tsarev));
        Reload();
        if (Lead)
        {
            Key(K::E);
            assert(!V.Open() && !M.ChapterRole());
            assert(M.PassKey() && M.ChapterRole());
        }
        Key(K::E);
        Key(K::One,K::Two);
        Key(K::Three,K::E);
        assert(V.Now==Part::Menu);
        Key(K::One); Key(K::M); assert(!V.Open() && B.Page==14);
        if (Phone==3) Key(K::I); else Key(K::E);
        Choose(Phone);
        assert(!M.Chapters.Open && V.Now==Part::Phone);
        const int Echoes=M.RowEchoes;
        for (int I=0;I<10*Hz;++I)
        {
            if (I==6*Hz-1) Key(K::E,K::Two);
            else Key(I==6*Hz && Caught ? K::E:K::None);
            if (I==8*Hz) Reload();
            assert(B.Page==14);
        }
        assert(V.Now==Part::Review && M.RowEchoes==Echoes+int(Caught));
        Key(K::E,K::Three);
        assert(B.Page==14 && V.Now==Part::Review);
        Key(K::E);
        assert(!V.Open() && B.Page==15 && B.Choice[14]==(Phone==3 && !Caught ? 2:Phone));
        Recorded+=B.Extra(14);
        Reload();
        const auto When=B.Encode();
        assert(B.Record(1,true));
        if (Caught) assert(std::string_view(B.Recall()).find("Витя")!=std::string_view::npos);
        assert(B.Undo() && B.Encode()==When);
    }
    std::printf("Row: %d paired scenes, %d cues, %d refusals, %d recordings OK\n",Cases,Pickup,Declined,Recorded);
}
