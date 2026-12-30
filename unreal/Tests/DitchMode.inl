// Действительный TickChapters и ввод с заменителем контроллера. Один каталог на дубль.
void CheckDitch(const fs::path& Root)
{
    using PosadkaDitch::Search;
    using PosadkaChapters::Reading;
    Search S;
    Reading B;
    PosadkaCafe::Trip Cafe;
    PosadkaFreight::Trip F;
    for (auto File:{"D1/","D1/0/P35C1/11111.","D1/3/P35C1/11111.","D1/1/P35C1/11112.",
                   "D1/2/P35C1/1111.","D1/2/P35C1/111111.","D1/1/F1/220/P35C1/111."})
        assert(!S.Load(File,B,F,Cafe) && !B.Page && !S.Called && !S.Freed);
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Road:{1,2}) for (int Letter:{1,2,3})
        for (int Choice:{1,2,3}) for (bool HelpBus:{true,false})
    {
        if (Choice==3 && Letter!=3) continue;
        FPaths::Root=(Root/("ditch-"+std::to_string(++Runs))).string();
        APosadkaMode M;
        auto& D=M.Ditch;
        auto& Journal=M.Chapters.Book;
        for (int N:{1,1,1,Road,Letter}) assert(Journal.Record(N,true));
        assert(std::string_view(M.ChapterPoint())=="дк");
        M.SaveChapters();
        auto Check=[&]()
        {
            APosadkaMode New;
            New.BeginChapters();
            assert(New.ChapterWarning.IsEmpty() && New.Chapters.Book.Encode()==Journal.Encode());
            assert(New.Ditch.Called==D.Called && New.Ditch.Freed==D.Freed && !New.Ditch.Pull);
        };
        auto Key=[&](K Input){M.Key(Input,Hz);};
        D.Ear.Ready=true;
        D.Ear.M=75.001;
        Key(K::Three);
        assert(!D.Called);
        D.Ear.M=75.;
        M.Story.Lead=Hero::Utyug;
        Key(K::Three);
        assert(!D.Called);
        M.Story.Lead=Hero::Tsarev;
        if (Choice==3 || Letter!=3) Key(K::Three);
        assert(D.Called==(Choice==3));
        Check();
        if (D.Called)
        {
            Key(K::I); Key(K::One);
            assert(M.Chapters.Open && Journal.Page==5 && D.Called);
            Key(K::I);
        }
        Key(K::E);
        assert(!D.Pull);
        M.Walker=true;
        D.Ear.Standing=true;
        D.Ear.Door=.801;
        Key(K::E);
        assert(!D.Pull);
        D.Ear.Door=.015;
        D.Ear.M=1.4;
        Key(K::E);
        assert(D.Pull);
        M.Pursuit.Stars=1;
        Key(K::E);
        M.Pursuit.Stars=0;
        assert(!D.Pull && !D.Freed);
        Key(K::E);
        D.Ear.Standing=false;
        Key(K::E);
        assert(!D.Pull);
        D.Ear.Standing=true;
        D.Ear.Door=.63;
        Key(K::E);
        auto Hold=[&](bool Down)
        {
            M.User.HoldingE=Down;
            Key(K::None);
            M.User.HoldingE=false;
        };
        for (int I=0;I<Hz;++I) Hold(true);
        assert(D.Retry && !D.Pull);
        for (int Release:{Hz,3*Hz,5*Hz,2*Hz})
        {
            const auto Place=PosadkaDitch::NearClub(Road==1);
            D.Ear.Door=.79;
            Key(K::E);
            assert(D.Pull && !D.Retry);
            Check();
            for (int I=1;I<=4*Hz;++I)
            {
                const double Step=D.Ear.Door*Place.StepFraction(D.Ear.Door,1./Hz);
                assert(Step>=0 && Step<=1.18/Hz+1.e-7);
                D.Ear.Door-=Step;
                if (I>=Hz) assert(D.Ear.Door<.001);
                Hold(I<Release);
                assert(D.Pull==(I<4*Hz));
            }
            assert(D.Freed==(Release==2*Hz) && D.Retry!=D.Freed);
            Check();
        }
        assert(M.Pulls==7 && M.Releases==7);
        if (Choice==3)
        {
            Key(K::Two);
            assert(Journal.Page==5);
        }
        Key(Choice==3 ? K::E:Choice==1 ? K::One:K::Two);
        assert(Journal.Page==6 && Journal.Choice[5]==Choice && !D.Freed && !D.Called);
        Check();
        while (Journal.Page<25) assert(Journal.Record(Journal.Page==15 && !HelpBus ? 2:1,true));
        assert(bool(Journal.OptionsNow().C)==(HelpBus && Choice==3));
        if (!HelpBus)
            assert(std::string_view(Journal.Recall()).find(Choice==3 ? "показания":Choice==1 ? "страшно":"новостях")!=std::string_view::npos);
        const int Evidence=Journal.OptionsNow().C ? 3:2;
        assert(Journal.Record(Evidence,true));
        while (Journal.Page<33) assert(Journal.Record(1,true));
        assert(std::string_view(Journal.Recall()).find(Evidence==3 ? "Сани":"радио")!=std::string_view::npos);
        M.SaveChapters();
        Check();
    }
    std::printf("Ditch: %d recoveries with retries, 7 invalid saves, testimony in chapters 1 and 2 OK\n",Runs);
}
