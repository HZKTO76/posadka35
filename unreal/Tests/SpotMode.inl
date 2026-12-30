// №36. Настоящие TickChapters, TickSpot и файл журнала. Сцену и ввод даёт стенд.
void SpotRuns(const fs::path& Root)
{
    namespace S=PosadkaSpot;
    using P=S::Phase;
    using E=S::Foley::Event;
    FPaths::Root=(Root/"spot36").string();
    assert(fs::create_directories(Root/"spot36"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"spot-runs.csv");
    Csv<<"hz,order35,pilot,show36,assist,frame1,frame2,frame3,slot,crew47,save56,garage59\n";
    int Runs=0,Helps=0,Crews=0,Rescues=0,Rejected=0;
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) for (int Pilot:{1,2})
    for (int Pick:{1,2}) for (int Attempt:{0,1,2})
    {
        auto Past=CheckoutReview::Book();
        assert(Past.Record(3,true) && Past.Record(1,true));
        const auto Prior=Past.Encode();
        assert(Past.Record(Plan,true) && Past.Page==36);
        const auto Original=Past.Encode();
        const auto Slot=std::string("S36/")+char('0'+Pick)+"/"+Original;
        assert(Slot.size()<=128);
        if (Pilot==1 && Attempt==0)
        {
            auto Next=Past;assert(Next.Record(Pick,true));
            for (const auto& Bad:std::vector<std::string>{"S36/","S36/1/","S36/0/"+Original,
                "S36/3/"+Original,"S36/2-"+Original,"S36/1/"+Prior,"S36/1/"+Next.Encode(),
                "S36/2/"+Slot,Slot.substr(0,Slot.size()-1),Slot+"."})
            {
                Store(Bad);
                APosadkaMode Invalid;
                Invalid.BeginChapters();
                assert(!Invalid.ChapterWarning.IsEmpty() && !Invalid.SpotOrder.Active());
                Invalid.SaveChapters();
                assert(!Invalid.Chapters.Book.Page && Read()==Bad);
                ++Rejected;
            }
        }
        Store(Original);
        APosadkaMode M;
        M.BeginChapters();
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Spot;
        auto& Order=M.SpotOrder;
        const bool Kit=Plan!=2,Guest=Pick==1,Assist=Attempt==2;
        const K Select=Guest ? K::One:K::Two;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
        const auto Park=[&](double Shift)
        {
            M.Auto.At={100.*(S::Road::DK.X+Shift),100.*S::Road::DK.Y,0.};
        };
        const auto Until=[&](P Expected)
        {
            for (int I=0;I<6*Hz && V.Now!=Expected;++I) Key(K::None);
            assert(V.Now==Expected && M.Motel.Active() && B.Page==36);
        };
        const auto Hear=[&](E Sound){assert(!M.SpotCues.empty() && M.SpotCues.back()==Sound);};
        const auto Resume=[&]()
        {
            Key(K::E);
            assert(V.Now==P::Run && V.Pick==Pick && !V.T && !V.Hits && !V.Assist);
            assert(Order.Pick==Pick && Read()==Slot && V.Kit==Kit && V.Loan==(Plan==3));
            Hear(E::Run);
        };
        assert(B.Encode()==Original && !Order.Active() && S::OwnKit(B)==Kit);
        M.Story.Lead=Pilot==1 ? Hero::Tsarev:Hero::Utyug;
        Park(0.);
        if (Pilot==2) Key(K::Tab);
        assert(M.Story.Lead==Hero::Tsarev && !M.ChapterRole());
        Key(K::E);assert(!V.Active());
        M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
        M.Steady=false;Key(K::Tab);M.Steady=true;
        assert(M.Story.Lead==Hero::Tsarev);
        Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
        Park(S::Road::Radius+.01);Key(K::E);assert(!M.Motel.Active());
        Park(S::Road::Radius-.01);
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Walker=true;Key(K::E);M.Walker=false;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        assert(!V.Active() && M.SpotCues.empty() && Read()==Original);
        M.Stage=false;Key(K::E);M.Stage=true;
        assert(M.bSpotMissing && !V.Active() && M.SpotCues.empty());
        Key(K::E);assert(!M.bSpotMissing && V.Now==P::Opening);Hear(E::Arrival);
        Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && V.Now==P::Opening);
        M.Camera=false;Key(K::None);M.Camera=true;
        assert(!V.Active() && M.SpotCues.empty() && Read()==Original);
        Key(K::E);assert(V.Now==P::Opening && V.Kit==Kit && V.Loan==(Plan==3));
        Until(P::Reply);assert(std::string_view(V.Who())=="ЦАРЁВ");
        Until(P::Choose);assert(std::string_view(V.Who())=="УТЮГ");
        Key(K::Three);assert(!V.Pick && V.Now==P::Choose && Read()==Original);
        Key(Guest ? K::Two:K::One);Hear(E::Run);
        Key(K::E);assert(V.Now==P::Miss && Order.Pick==3-Pick);Hear(E::Miss);
        Key(K::One);assert(!Order.Active() && V.Now==P::Choose && Read()==Original);
        Key(Select);assert(Read()==Slot && V.Now==P::Run);
        Wait(Hz);Key(K::E);assert(V.Hits==1);
        Key(K::M);assert(!V.Active() && M.SpotCues.empty() && Read()==Slot);

        // Загружается участник, а не предыдущий таймер или число нажатий.
        APosadkaMode Copy;
        Copy.BeginChapters();
        assert(!Copy.Motel.Active() && Copy.SpotOrder.Pick==Pick && Copy.Chapters.Book.Encode()==Original);
        Copy.Key(K::BackSpace,Hz);assert(!Copy.SpotOrder.Active() && Read()==Original);
        Store(Slot);M.BeginChapters();
        Key(K::I);assert(!M.Chapters.Open && !V.Active() && Read()==Slot);
        Resume();Wait(Hz/2);Key(K::R);
        assert(V.Now==P::Opening && !V.T && !V.Clock && !Order.Active() && Read()==Original);
        assert(M.SpotCues.size()==1);Hear(E::Arrival);
        Until(P::Choose);Key(Select);Key(K::BackSpace);
        assert(!V.Active() && Order.Pick==Pick && Read()==Slot);
        Resume();
        // Не нажимаем вплоть до правой границы. Уже промах.
        Wait(Hz*12/10);
        assert(V.Now==P::Miss && Read()==Slot);Hear(E::Miss);
        Key(K::E);assert(!V.Assist && V.Now==P::Run && !V.T);Hear(E::Run);
        Wait(Hz*8/10-1);Key(K::E);
        assert(V.Now==P::Miss && !V.Hits && Read()==Slot);
        Key(Assist ? K::Two:K::E);Hear(E::Run);
        assert(V.Now==P::Run && V.Assist==Assist && !V.T);

        int Frames[3]{};
        for (int I=0;I<3;++I)
        {
            const int Mark=(1000+1500*I)*Hz/1000;
            const int First=Mark-Hz/5,Last=Mark+Hz/5-1;
            const bool Auto=Assist && I==1;
            Frames[I]=Auto ? Mark:Attempt==1 ? Last:First;
            const int Left=Frames[I]-int(std::lround(V.T*Hz));
            assert(Left>0);
            Wait(Left);
            assert(V.Now==P::Run && std::abs(V.T*Hz-Frames[I])<.001);
            if (!Auto)
            {
                assert(V.Window() && V.Hits==I);
                Key(K::E);
            }
            assert(V.Hits==I+1 && std::abs(V.HitTime[I]*Hz-Frames[I])<.001);
        }
        assert(!V.Window() && B.Encode()==Original && Read()==Slot);
        Until(P::Applause);Hear(Guest ? E::Guest:E::Owner);
        Until(P::Last);assert(V.Guest()==Guest && std::string_view(V.Who())=="ЦАРЁВ");
        Until(P::Review);Key(K::E);assert(!V.Ready() && B.Page==36 && Read()==Slot);
        Wait(Hz);assert(V.Ready() && M.Story.Lead==Hero::Utyug);
        Key(K::E);
        assert(!Order.Active() && !M.Motel.Active() && M.SpotCues.empty());
        assert(B.Page==37 && B.Choice[36]==Pick && M.ChapterWarning.IsEmpty() && Read()==B.Encode());
        M.BeginChapters();
        assert(!Order.Active() && B.Choice[35]==Plan && B.Choice[36]==Pick);
        const auto Echo=std::string_view(B.Recall());
        assert(Echo.find(!Guest ? "афиш":Kit ? "кадр":"брата")!=Echo.npos);

        // Новичок на машине брата тоже выручит в банке, но за звукачом
        // на №47 поедет только на подготовленной машине.
        auto Future=B;
        while (Future.Page<47) assert(Future.Record(1,true));
        const bool Crew=Guest && Kit;
        assert(Future.OptionsNow().Count()==2+int(Crew));
        if (!Crew) assert(!Future.Record(3,true));
        assert(Future.Record(Crew ? 3:1,true));
        while (Future.Page<56) assert(Future.Record(1,true));
        assert(std::string_view(Future.OptionsNow().B).find(Guest ? "Бпанчик":"денег")!=Echo.npos);
        assert(Future.Record(2,true));
        assert(std::string_view(Future.Recall()).find(Guest ? "Бпанчик":"сумок")!=Echo.npos);
        while (Future.Page<60) assert(Future.Record(1,true));
        const auto Cash=Future.History().GarageDollars;
        assert(Cash==(Guest ? 2'050'000:2'000'000));
        Csv<<Hz<<','<<Plan<<','<<Pilot<<','<<Pick<<','<<Assist<<','<<Frames[0]<<','<<Frames[1]
           <<','<<Frames[2]<<','<<Slot.size()<<','<<Crew<<','<<Guest<<','<<Cash<<'\n';
        assert(B.Undo() && B.Encode()==Original);
        ++Runs;Helps+=Assist;Crews+=Crew;Rescues+=Guest;
    }
    assert(Runs==108 && Helps==36 && Crews==36 && Rescues==54 && Rejected==180 && Csv);
    std::printf("SpotMode: %d shows, %d assisted, %d crews, %d bank rescues, %d bad saves rejected\n",
                Runs,Helps,Crews,Rescues,Rejected);
}
