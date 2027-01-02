// Общая проверка №55–57 для EightRuns, BraceRuns и CourtesyRuns.
// TickChapters должен забрать обе клавиши до TickDuo и общего сброса по R.
void BankChord(APosadkaMode& M,int Hz,const auto& V,const auto& Order,K A,K B)
{
    const auto Disk=M.ChapterDisk;
    const auto Saved=Order;
    const auto Lead=M.Story.Lead;
    const auto Pilot=M.Auto.DriverSeat.Partner;
    const auto Page=M.Chapters.Book.Page;
    const auto Phase=V.Now;
    const double Clock=V.Clock;
    M.User.Key=A;M.User.Chord=B;
    assert(M.TickChapters(1.f/Hz));
    M.User.Key=M.User.Chord=K::None;
    assert(M.Story.Lead==Lead && Pilot==M.Auto.DriverSeat.Partner && !M.Chapters.Open);
    assert(M.Chapters.Book.Page==Page && V.Now==Phase && Order==Saved && Disk==M.ChapterDisk);
    if (V.Active()) assert(std::abs(V.Clock-Clock-1./Hz)<1.e-6);
}

void BankChords(APosadkaMode& M,int Hz,const auto& V,const auto& Order)
{
    constexpr K Keys[]={K::E,K::Tab,K::R,K::BackSpace,K::Enter,K::One,K::Two,K::Three};
    for (K A:Keys) for (K B:Keys) if (A<B) BankChord(M,Hz,V,Order,A,B);
}

// №57. Игровой ввод, потеря камеры, файл на диске, предыдущие решения и доля после банка.
void EightRuns(const fs::path& Root)
{
    namespace X=PosadkaEight;
    using P=X::Phase;
    FPaths::Root=(Root/"bank57").string();
    assert(fs::create_directories(Root/"bank57"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"eight-runs.csv");
    Csv<<"hz,friend36,guard55,door56,first,input,restores,hear,taps,pick57,cash59,bytes\n";
    int Runs=0,Bad=0,Resumed=0,Heard=0;
    for (int History=0;History<8;++History)
    {
        const int Friend=1+(History&1),Guard=1+((History>>1)&1),Door=1+History/4;
        auto Start=AdvanceReview::Book(1);
        Start.Choice[36]=static_cast<unsigned char>(Friend);
        for (int I=52;I<=54;++I) assert(Start.Record(1,true));
        assert(Start.Record(Guard,true));
        const auto Before=Start.Encode();
        assert(Start.Record(Door,true));
        Start.ExitedFirst=static_cast<unsigned char>(History%3);
        const auto Original=Start.Encode();
        auto Ahead=Start;assert(Ahead.Record(2,true));
        const auto Protect=[&](const std::string& State)
        {
            Store(State);APosadkaMode Fail;Fail.BeginChapters();Fail.SaveChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.EightOrder.Active() && Read()==State);++Bad;
        };
        for (const auto* Prefix:{"P57/","P57/A000/","P57/B000/","P57/C020/","P57/C003/","P57/C100/",
            "P57/D000/","P57/E010/","P57/F010/","P57/G000/","P57/H110/","P57/I210/","P57/J110/",
            "P57/K010/","P57/L110/","P57/C000-","P57/C000/P56/C00/"}) Protect(Prefix+Original);
        Protect("P57/C000/"+Before);Protect("P57/C000/"+Ahead.Encode());
        for (int Pick:{1,2}) for (int Input:{0,1,2,3})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& Book=M.Chapters.Book;
                auto& V=M.Motel.Eight;
                auto& Order=M.EightOrder;
                const auto Key=[&](K Press){M.Key(Press,Hz);};
                const auto Wait=[&](int Count){assert(Count>=0);for (int I=0;I<Count;++I) Key(K::None);};
                int Restarts=0,References=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==57 && M.EightCues.empty());
                    Order={};Book={};M.Story.Lead=Hero::Utyug;M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.BraceOrder.Active());
                    assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
                    Key(K::I);assert(!M.Chapters.Open);
                    if (Phase==P::Review) BankChords(M,Hz,V,Order);
                    Key(K::E);assert(V.Now==Phase && V.T==0. && V.Progress()==Order && Read()==Disk);
                    ++Restarts;
                };
                assert(Book.Page==57 && M.Story.Lead==Hero::Tsarev);
                M.Auto.At={X::Venue.X*100.,X::Venue.Y*100.,0.};
                BankChords(M,Hz,V,Order);
                assert(M.PassKey());Key(K::E);assert(!V.Active() && !M.ChapterRole());assert(M.PassKey());
                M.Steady=false;Key(K::E);M.Steady=true;assert(!V.Active());
                M.Auto.At.X+=401.;Key(K::E);assert(!V.Active());M.Auto.At.X-=401.;
                M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bEightMissing);
                Key(K::E);assert(V.Now==P::Entry && V.First==Start.ExitedFirst && V.Witness==(Guard==1));
                assert(V.BagLost==(Friend==2 && Door==2));
                Wait(6*Hz);Resume(K::G,P::Ready);
                BankChords(M,Hz,V,Order);
                Key(K::E);Wait(Hz);Resume(K::M,P::Ready);Key(K::E);Wait(2*Hz);
                const int Miss=Input==3 ? 2:Input==0 ? 0:1;
                int Errors=0;
                while (V.Now==P::Count)
                {
                    const int Bar=V.Bar;
                    const int First=Bar*4;
                    const bool Fail=Errors<Miss && Bar==(Input==2 ? 1:0);
                    assert(!V.Hits && V.Misses==Errors);
                    const auto Count=M.Taps.size();
                    if (Fail)
                    {
                        if (Input==1) {M.User.HoldingE=true;Wait(Hz);M.User.HoldingE=false;}
                        else {Key(K::E);Wait(Hz-1);}
                        assert(V.Broken && M.Taps.size()==Count+1 && M.Taps.back()==-1-First);
                        assert(Order.Resume==P::Slip && Order.Bar==Bar);
                        if (Input==2) Resume(K::BackSpace,P::Slip);
                        else Wait(2*Hz);
                        ++Errors;
                        assert(V.Now==P::Slip && V.Misses==Errors);
                        const bool Hear=std::string_view(V.Key())=="m57_hear";
                        assert(Hear==(Errors==1));References+=Hear;
                        Wait(2*Hz);assert(std::string_view(V.Key())=="m57_here");
                        Wait(2*Hz);assert(V.Now==P::Ready && V.Bar==Bar);
                        Key(K::E);Wait(2*Hz);
                        continue;
                    }
                    int Frames=0;
                    for (int J=0;J<4;++J)
                    {
                        const int Target=int(std::lround(V.Centre()*Hz));
                        Wait(Errors==2 ? 5*Hz:Target-Frames-1);
                        assert(V.Focus() && V.Total()==First+J);
                        BankChord(M,Hz,V,Order,K::E,K::Enter);
                        assert(V.Focus() && V.Total()==First+J);
                        Key(K::E);Frames=Target+1;
                        assert(M.Taps.back()==First+J && M.Taps.size()==Count+J+1);
                    }
                    if (Errors!=2) Wait(3*Hz-Frames);
                    assert(V.Now==(Bar ? P::Reply:P::Count) && V.Total()==First+4);
                }
                assert(Errors==Miss && References==(Miss>0) && M.Taps.size()==std::size_t(8+Errors));
                Resume(K::F,P::Reply);Wait(6*Hz);Resume(K::G,P::Choose);
                BankChords(M,Hz,V,Order);
                Key(K::E);assert(!V.Pick);Key(Pick==1 ? K::One:K::Two);
                Wait(Hz);Resume(K::I,Pick==1 ? P::Wait:P::Leave);
                Wait(6*Hz-1);Key(K::E);assert(V.Ready() && Book.Page==57);
                Resume(K::G,P::Review);
                BankChords(M,Hz,V,Order);
                const auto Locked=Read();
                M.Camera=false;Key(K::E);M.Camera=true;assert(!V.Active() && Read()==Locked && Book.Page==57);
                Key(K::E);assert(V.Ready());
                if (Input==3)
                {
                    Key(K::R);assert(V.Now==P::Entry && Read()==Original);
                    Wait(6*Hz);Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Store(Locked);M.BeginChapters();Key(K::E);assert(V.Ready());
                }
                Key(K::E);assert(Book.Page==58 && !Order.Active() && !V.Active() && Read()==Book.Encode());
                assert(Book.Choice[57]==Pick && Book.ExitedFirst==Start.ExitedFirst && M.EightCues.empty());
                APosadkaMode Cold;Cold.BeginChapters();auto Bank=Cold.Chapters.Book;
                assert(Bank.Encode()==Read() && Bank.ExitedFirst==Start.ExitedFirst);
                assert((std::string_view(Bank.Recall()).find("Антон остался")!=std::string_view::npos)==(Pick==2));
                while (Bank.Page<60) assert(Bank.Record(1,true));
                const auto Cash=Bank.History().GarageDollars;
                assert(Cash==2050000-50000*(Friend==2 && Door==2)-100000*(Pick==2));
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Friend<<','<<Guard<<','<<Door<<','<<int(Book.ExitedFirst)<<','<<Input<<','
                   <<Restarts<<','<<References<<','<<M.Taps.size()<<','<<Pick<<','<<Cash<<','<<Expected.size()<<'\n';
                ++Runs;Resumed+=Restarts;Heard+=References;
                Key(K::I);Key(K::BackSpace);assert(Book.Page==57 && Read()==Original);
            }
        }
    }
    assert(Runs==192 && Bad==152 && Heard==144 && Csv);
    std::printf("Eight: %d runs, %d restores, %d first misses, %d protected files\n",Runs,Resumed,Heard,Bad);
}
