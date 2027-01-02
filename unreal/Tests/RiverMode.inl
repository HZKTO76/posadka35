// Живые №15–17 с настоящим TickChapters и файлом журнала. Стенд заменяет
// владение персонажем и сообщает, где он остановился. Геометрия проверяется отдельно.
void CheckRiver(const fs::path& Root)
{
    using PosadkaRiver::Beat;
    using PosadkaRiver::Cue;
    int Cases=0,Restores=0,Rescued=0,Found=0,Helped=0,Called=0;
    // Все сценарии по очереди используют один профиль, созданный только для теста.
    FPaths::Root=(Root/"river").string();
    assert(fs::create_directory(Root/"river"));
    assert(fs::create_directory(Root/"river"/"SaveGames"));
    for (int Hz:{30,60,120}) for (bool Friend:{false,true}) for (bool Gig:{false,true})
    for (int Phone:{1,2,3}) for (int Way:{1,2,3}) for (bool Signal:{false,true})
    for (int Timing:{0,1,2})
    {
        if (!Gig && (Phone==3 || Way==3)) continue;
        // Старые журналы на входе в №15. С отдельным флагом повреждения флешки и без него.
        const std::string Prefix=Gig ? "P35C1/11113313311313":
            Friend ? "P35C2/1/11111111111111":"P35C1/11111111111111";
        const auto Saved=Prefix+char('0'+Phone)+".";
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Saved;
        APosadkaMode M;
        M.BeginChapters();
        auto& B=M.Chapters.Book;
        auto& V=M.River;
        auto& Sounds=M.RiverAudio;
        const auto Key=[&](K Input,K Chord=K::None)
        {
            M.User.Chord=Chord;
            M.Key(Input,Hz);
            M.User.Chord=K::None;
        };
        const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
        const auto Reload=[&](int Page)
        {
            assert(M.ChapterWarning.IsEmpty() && B.Page==Page && M.ChapterDisk==B.Encode());
            APosadkaMode Again;
            Again.BeginChapters();
            assert(Again.ChapterWarning.IsEmpty() && Again.Chapters.Book.Encode()==B.Encode());
            assert(!Again.River.Open() && !Again.River.WasDown && !Again.River.Count &&
                   !Again.Chapters.Open && Again.RiverAudio.empty());
            ++Restores;
        };
        assert(B.Page==15 && B.Encode()==Saved && B.OptionsNow().Count()==(Gig ? 3:2));
        if (Friend) assert(M.PassKey());
        const Hero Driver=Friend ? Hero::Utyug:Hero::Tsarev;
        assert(M.Story.Lead==Driver && M.ChapterRole());
        Key(K::E);
        V.Ready=V.Stopped=true;
        M.Steady=false; Key(K::E); M.Steady=true;
        M.Walker=true; Key(K::E); M.Walker=false;
        M.Pursuit.Stars=1; Key(K::E); M.Pursuit.Stars=0;
        M.Auto.Overturned=true; Key(K::E); M.Auto.Overturned=false;
        if (!Gig) Key(K::Three);
        Key(K::E,K::Three);
        Key(K::One,K::Three);
        assert(!V.Open() && Sounds.empty());
        // Команда из читки должна вести к тому же вызову БПАН.
        V.BusM=46.;
        Key(K::I); Key(K::Three);
        assert(M.Chapters.Open && !V.Open() && B.Page==15);
        V.BusM=0.;
        V.Stopped=false; Key(K::Three);
        assert(M.Chapters.Open && !V.Open() && B.Page==15);
        V.Stopped=true; Key(K::Three);
        if (Gig)
        {
            assert(!M.Chapters.Open && V.Now==Beat::Call);
            Key(K::BackSpace);
        }
        else
        {
            assert(M.Chapters.Open && !V.Open() && B.Page==15);
            Key(K::I);
        }
        assert(!M.Chapters.Open && !V.Open());
        Key(K::E); assert(V.Now==Beat::Battery);
        M.Steady=false; Key(K::None); M.Steady=true;
        assert(!V.Open());
        V.Stopped=Way!=2;
        V.EndM=Way==2 ? 12.01:217.;
        V.BusM=Way==2 ? 205.:0.;
        if (Way==2)
        {
            Key(K::E); assert(!V.Open());
            V.EndM=12.;
        }
        const K Begin=Way==3 ? K::Three:K::E;
        Key(K::E,K::Three); assert(!V.Open());
        Key(Begin); Key(K::BackSpace); assert(!V.Open());
        Sounds.clear();
        if (Way==3 && Friend) Key(K::I);
        Key(Begin);
        if (Way==1)
        {
            // Первое E не считается удержанием. Сначала отпускаем раньше,
            // затем держим слишком долго, наконец запускаем мотор в окне.
            for (int Frames:{Hz,2*Hz,Hz*4/3})
            {
                assert(V.Now==Beat::Battery && !V.WasDown && !V.Retry && V.T==0.);
                Wait(Hz); Key(K::E); assert(!V.WasDown);
                Wait(Hz-3);
                const double Before=V.T;
                Key(K::E,K::One);
                assert(!V.WasDown && V.T>Before);
                Key(K::E);
                assert(V.WasDown && V.T==0.);
                M.User.HoldingE=true; Wait(Frames-1);
                M.User.HoldingE=false; Key(K::None);
                Reload(15);
                if (Frames==Hz || Frames==2*Hz)
                {
                    assert(V.Retry && !V.Moving && Sounds==std::vector<Cue>({Cue::Weak,Cue::Cable}));
                    const double Released=V.T;
                    Wait(2*Hz);
                    assert(V.Retry && V.T==Released && (V.T<1.1)==(Frames==Hz));
                    Sounds.clear();
                    Key(K::R);
                }
            }
            assert(!V.Retry && V.Moving && Sounds==std::vector<Cue>({Cue::Weak,Cue::Cable,Cue::Start}));
            Wait(12*Hz/5);
            ++Helped;
        }
        else
        {
            assert(V.Now==(Way==2 ? Beat::Bypass:Beat::Call));
            assert(Way==2 ? Sounds.empty():Sounds==std::vector<Cue>{Cue::Warning});
            const int Frames=(Way==2 ? 14:27)*Hz/10;
            Wait(Frames);
            assert(V.Now==Beat::Review);
            Key(K::R); assert(V.Now==(Way==2 ? Beat::Bypass:Beat::Call));
            Wait(Frames);
            Called+=Way==3;
        }
        assert(V.Now==Beat::Review && V.Pick==Way && M.Story.Lead==Driver);
        Reload(15);
        Key(K::E,K::Three);
        assert(V.Now==Beat::Review && B.Page==15);
        Key(K::E);
        assert(!V.Open() && B.Choice[15]==Way && B.DriverWitness()==(Way!=2));
        Reload(16);

        // Царёв идёт к ячейке. Водителя менять можно только у машины.
        V.Stopped=false;
        V.EndM=7.;
        Key(K::E); assert(!V.Open());
        M.Walker=true; V.NearDoor=true;
        if (Friend)
        {
            Key(K::E); assert(!V.Open() && !M.ChapterRole());
            M.Walker=false; assert(M.PassKey()); M.Walker=true;
        }
        assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
        Key(K::E); assert(V.Now==Beat::Locker);
        V.NearDoor=false; Key(K::None); assert(!V.Open());
        V.NearDoor=true;
        Key(K::E); Key(K::Tab); assert(!V.Open());
        Key(K::E); Wait(3*Hz); Key(K::E);
        assert(V.Count==1);
        Reload(16);
        Sounds.clear();
        Key(K::R); assert(!V.Count && V.T==0.);
        const int KnockAt=3*Hz;
        const int WarnAt=(Phone==3 ? 18:21)*Hz/10;
        for (int I=1;I<5*Hz;++I)
        {
            const bool Tap=I==Hz/2 || I==KnockAt || I==KnockAt+(Signal ? Hz/4:3*Hz/5);
            Key(Tap ? K::E:K::None);
            if (I==Hz) assert(Sounds==std::vector<Cue>({Cue::Locker,Cue::Keys}));
            if (I==WarnAt-1) assert(Sounds.size()==2);
            if (I==WarnAt && Phone!=2) assert(Sounds.size()==3 && Sounds.back()==Cue::Warning);
        }
        assert(std::count(Sounds.begin(),Sounds.end(),Cue::Warning)==int(Phone!=2));
        assert(std::count(Sounds.begin(),Sounds.end(),Cue::Tap)==2);
        assert(V.Now==Beat::Review && V.Pick==(Signal ? 2:1));
        Reload(16);
        Key(K::E);
        assert(!V.Open() && B.Choice[16]==(Signal ? 2:1));
        Found+=Signal;
        Reload(17);

        // Одинаковая реакция через 0,95 с успевает только с учётом
        // помощи у автобуса и условного сигнала из камеры хранения.
        M.Walker=false;
        if (Friend) assert(M.PassKey());
        M.Walker=true;
        V.NearDoor=false;
        Key(K::E); assert(!V.Open());
        V.AtRamp=true;
        Key(K::E); assert(V.Now==Beat::Ramp);
        Wait(Hz); Key(K::E); assert(V.Moving);
        Key(K::M); assert(!V.Open());
        Reload(17);
        Sounds.clear();
        Key(K::E);
        const bool Catch=Timing==1 || (Timing==2 && (Way==1 || (Way==3 && Signal)));
        for (int I=1;I<=38*Hz/10;++I)
        {
            const int PressAt=Timing==1 ? 5*Hz/4:Timing==2 ? 195*Hz/100:Hz/2;
            Key(I==PressAt ? K::E:K::None);
        }
        assert(Sounds==std::vector<Cue>{Cue::Ambush} && V.Now==Beat::Review && V.Pick==(Catch ? 1:2));
        Reload(17);
        Key(K::E);
        assert(B.Choice[17]==(Catch ? 1:2) && !V.Open());
        assert(M.Story.Lead==Driver && M.ChapterRole()==Friend);
        Rescued+=Catch;
        Reload(18);
        // В №25 показания с двух источников зависят от помощи в №5 и №15.
        auto Future=B;
        while (Future.Page<25) assert(Future.Record(1,false));
        assert((Future.OptionsNow().Count()==3)==(Gig && Way!=2));
        // Возврат к предшествующему выбору после сохранения результата.
        M.Walker=false;
        Key(K::I); Key(K::BackSpace);
        assert(M.Chapters.Open && !V.Open() && !B.Choice[17]);
        Reload(17);
        ++Cases;
    }
    std::printf("River: %d runs, %d starts, %d radio calls, %d double taps, %d catches, %d journal reloads OK\n",
        Cases,Helped,Called,Found,Rescued,Restores);
}

// Телеметрия для повторяемой проверки в Blender. Один и тот же ввод
// попадает на сетку 30, 60 и 120 Гц, рендер берёт каждый пятый кадр 60 Гц.
void RiverFrames(const fs::path& Root)
{
    using namespace PosadkaRiver;
    std::ofstream Csv(Root/"river-frames.csv");
    Csv<<"hz,page,frame,eye_x,eye_y,eye_z,aim_x,aim_y,aim_z,fov,door,bag_x,bag_z,visible,tilt,effect\n";
    for (int Hz:{30,60,120})
    {
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        auto& V=M.River;
        for (int Pick:{1,1,1,1,1,1,1,3,3,1,1,3,1,3,3,1}) assert(B.Record(Pick,true));
        M.Walker=true; V.Ready=true; V.EndM=6.28;
        for (int N:{16,17})
        {
            V.NearDoor=N==16; V.AtRamp=N==17;
            const auto Clock=[&](int I)
            {
                const bool Press=!I || (N==16 ? (I==3*Hz || I==3*Hz+Hz*3/10):I==Hz*19/10);
                const auto First=M.RiverAudio.size();
                M.Key(Press ? K::E:K::None,Hz);
                if (I>=Hz*(N==16 ? 19:15)/4) return;
                const auto Frame=V.Frame();
                const double Pull=V.LiftBag();
                assert(V.Now==(N==16 ? Beat::Locker:Beat::Ramp));
                assert(Frame.X>91. && Frame.X<115. && Frame.Fov>=66.);
                assert(std::abs(V.T-double(I)/Hz)<1.e-5);
                Csv<<Hz<<','<<N<<','<<I<<','<<Frame.X<<','<<Frame.Y<<','<<Frame.Z<<','
                   <<Frame.A<<','<<Frame.B<<','<<Frame.C<<','<<Frame.Fov<<','
                   <<-98.*V.Door(N)<<','<<Pull*44.<<','<<V.BagHeight()<<','<<V.HasBag(N)<<','<<V.Tilt()<<',';
                if (First!=M.RiverAudio.size())
                {
                    switch (M.RiverAudio.back())
                    {
                    case Cue::Locker: Csv<<"locker"; break;
                    case Cue::Keys: Csv<<"keys"; break;
                    case Cue::Warning: Csv<<"warning"; break;
                    case Cue::Tap: Csv<<"tap"; break;
                    case Cue::Ambush: Csv<<"ambush"; break;
                    default: assert(false);
                    }
                }
                Csv<<'\n';
            };
            for (int I=0;I<=Hz*(N==16 ? 5:4);++I) Clock(I);
            assert(V.Now==Beat::Review && V.Pick==(N==16 ? 2:1));
            assert(B.Record(V.Pick,true));
            V.Start(Beat::Street);
        }
    }
    Csv.close();
    assert(Csv);
}
