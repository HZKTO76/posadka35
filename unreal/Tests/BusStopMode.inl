// №54. Полная цепочка от решений у ларька, в договоре и во дворе до первой выплаты.
void BusStopRuns(const fs::path& Root)
{
    namespace X=PosadkaBusStop;
    using P=X::Phase;
    FPaths::Root=(Root/"stop54").string();
    assert(fs::create_directories(Root/"stop54"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"busstop-runs.csv");
    Csv<<"hz,crew37,seal49,way53,call,pick54,misses,restores,loss,cash59,bytes\n";
    int Runs=0,Bad=0,Resumed=0,Full=0;
    for (bool Team:{false,true}) for (bool Seal:{false,true}) for (int Way:{1,2})
    {
        auto Start=AdvanceReview::Book(1);
        Start.Choice[37]=Team ? 3:1;Start.Waiver=Seal;
        assert(Start.Record(1,true));
        const auto Before=Start.Encode();
        assert(Start.Record(Way,true));
        const auto Original=Start.Encode();
        const bool Call=Team && Way==2;
        auto After=Start;assert(After.Record(1,true));
        const auto Protect=[&](const std::string& State)
        {
            Store(State);APosadkaMode Fail;Fail.BeginChapters();Fail.SaveChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.BusStopOrder.Active() && Read()==State);++Bad;
        };
        for (const auto* Prefix:{"B54/","B54/000/","B54/541/","B54/501/","B54/610/","B54/623/","B54/521/",
            "B54/720/","B54/801/","B54/900/","B54/200-","B54/400/Y53/1/"}) Protect(Prefix+Original);
        Protect("B54/400/"+Before);Protect("B54/400/"+After.Encode());
        if (!Seal && !Call) Protect("B54/630/"+Original);
        for (int Pick=1;Pick<=2+int(Call || Seal);++Pick) for (int Mistakes=0;Mistakes<=(Pick==1 ? 0:2);++Mistakes)
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& Book=M.Chapters.Book;
                auto& V=M.Motel.BusStop;
                auto& Order=M.BusStopOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
                int Restarts=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==54 && M.BusStopCues.empty());
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.YardOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order && Read()==Disk);++Restarts;
                };
                assert(Book.Page==54 && Book.Waiver==Seal && Book.BusCall()==Call);
                M.Auto.At={X::Venue.X*100.,X::Venue.Y*100.,0.};
                assert(M.ChapterRole());Key(K::Tab);Key(K::E);assert(!V.Active() && !M.ChapterRole());Key(K::Tab);
                M.Steady=false;Key(K::E);M.Steady=true;assert(!V.Active());
                M.Auto.At.X+=401.;Key(K::E);assert(!V.Active());M.Auto.At.X-=401.;
                M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bBusStopMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Call==Call && V.Seal==Seal && V.Detour==(Way==2));
                Key(K::Tab);Wait(6*Hz-1);assert(V.Now==P::Observe && Order.Active());
                Key(K::Three);assert(V.Now==P::Observe);Key(K::E);Wait(Hz);assert(V.Now==P::Check);
                Resume(K::M,P::Observe);
                Key(K::E);Wait(4*Hz);assert(V.Now==P::Choose);
                Key(K::Tab);assert(V.Now==P::Check);Wait(4*Hz);Resume(K::I,P::Choose);
                if (!V.Third()){Key(K::Three);assert(!V.Pick && V.Now==P::Choose);}
                Key(K::Two);Wait(6*Hz);Key(K::Tab);assert(V.Now==P::Choose && !V.Pick);
                Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
                Wait(Hz);Resume(K::BackSpace,P::Answer);Wait(6*Hz);
                if (Pick!=1)
                {
                    assert(V.Now==P::Signal && !V.Focus());
                    if (Mistakes)
                    {
                        Key(K::E);assert(V.Now==P::Miss && V.Misses==1);
                        Wait(2*Hz);assert(V.Now==P::Signal);Resume(K::BackSpace,P::Signal);
                    }
                    if (Mistakes==2)
                    {
                        Wait(int(std::ceil(V.Close()*Hz))+1);assert(V.Now==P::Miss && V.Misses==2);
                        Resume(K::F,P::Signal);Wait(6*Hz);assert(V.Focus() && V.Misses==2);
                    }
                    else Wait(Hz);
                    assert(V.Focus());Key(K::E);
                }
                const bool Paid=Pick==3 || (Pick==2 && Way==2);
                assert(V.Now==P::Depart && V.Paid()==Paid && V.Departure()==0.);
                Wait(3*Hz);Resume(K::G,P::Depart);Wait(8*Hz-1);
                assert(!V.Ready());Key(K::E);assert(V.Ready() && V.Departure()==8. && Book.Page==54);
                Resume(K::BackSpace,P::Review);assert(M.BusStopCues.empty());
                if (!Mistakes && Pick==1)
                {
                    Key(K::R);assert(V.Now==P::Entry && Read()==Original);
                    Wait(6*Hz);Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Key(K::E);Wait(6*Hz);Key(K::E);Wait(4*Hz);Key(K::One);Wait(14*Hz);assert(V.Ready());
                }
                Key(K::E);assert(Book.Page==55 && Book.Choice[54]==Pick && !Order.Active() && !V.Active());
                assert(M.BusStopCues.empty() && M.Story.Lead==Hero::Tsarev && Read()==Book.Encode());
                auto Bank=Book;
                while (Bank.Page<60) assert(Bank.Record(1,true));
                const auto Cash=Bank.History().GarageDollars;
                assert(Cash==(Paid ? 2100000:2050000));
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Team<<','<<Seal<<','<<Way<<','<<Call<<','<<Pick<<','<<Mistakes<<','
                   <<Restarts<<','<<(!Paid*50000)<<','<<Cash<<','<<Expected.size()<<'\n';
                ++Runs;Resumed+=Restarts;Full+=Paid;
                Key(K::I);Key(K::BackSpace);assert(Book.Page==54 && Read()==Original);
            }
        }
    }
    assert(Runs==141 && Bad==115 && Full==81 && Csv);
    std::printf("BusStop: %d runs, %d restores, %d paid, %d protected files\n",Runs,Resumed,Full,Bad);
}
