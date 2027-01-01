// №89. Через те же методы режима и переходы журнала, что и в клиенте.
void LandingRuns(const fs::path& Root)
{
    namespace X=PosadkaLanding;
    using P=X::Phase;
    FPaths::Root=(Root/"landing89").string();
    assert(fs::create_directories(Root/"landing89"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"landing-runs.csv");
    Csv<<"hz,plan,witness84,signal87,crew88,pick,radio,trial,stop_m,throw_s,loads,bytes\n";
    int Runs=0,Loads=0,Reject=0,Longest=0,Radio=0,Alone=0,Continuations=0;
    for (int Plan=1;Plan<=LandingReview::Plans;++Plan)
    {
        const auto D=LandingReview::Path(Plan);
        const auto Base=LandingReview::Book(Plan);
        const auto Disk=Base.Encode();
        const bool Need=!D.Crew && D.Signal==2;
        for (int Hz:{30,60,120}) for (int Trial:{0,1,2})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.LandingOrder;auto& V=M.Motel.Landing;
            auto& SeatState=M.Auto.DriverSeat;
            const int Before=Loads;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
                if (V.Active()) assert(V.WantsFriend()==SeatState.Partner && V.WantsFriend()==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int Count,K Press=K::None){while (Count-->0) Key(Press);};
            const auto Park=[&](double Offset){M.Auto.At={100.*(X::Venue.X+Offset),100.*X::Venue.Y,0.};};
            const auto Resume=[&](P Phase,bool Force=false)
            {
                assert(V.Now==Phase && V.Progress()==O);
                if (!Trial && !Force) return;
                const auto Was=O;
                const auto Saved=O.Save(B,Disk);
                Key(K::BackSpace);assert(!V.Active() && M.LandingCues.empty() && Read()==Saved);
                O={};B={};M.Story.Lead=Was.WantsFriend() ? Hero::Tsarev:Hero::Utyug;
                M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.RotorOrder.Active());
                SeatState.Partner=M.Story.Lead==Hero::Utyug;
                assert(SeatState.Partner==Was.WantsFriend());
                Key(K::E);
                assert(V.Now==Phase && V.Progress()==O && V.Signal==D.Signal && !V.T);
                assert(V.Radio()==(Need && D.Witness) && V.Both()==(!Need || D.Witness));
                ++Loads;
            };
            M.BeginChapters();assert(B.Page==89 && !O.Active());
            Park(.1);M.Story.Lead=Hero::Tsarev;SeatState.Partner=false;
            Key(K::E);assert(!V.Active());
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Hero::Tsarev && !V.Active());
            }
            Key(K::Tab);assert(SeatState.Partner && M.Story.Lead==Hero::Utyug);
            Park(X::Radius+.2);Key(K::E);assert(!V.Active());Park(0.);
            M.Steady=false;Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bLandingMissing && !O.Active() && Read()==Disk);
            Key(K::E);assert(!M.bLandingMissing);
            Resume(P::Entry);Wait(9*Hz);
            Resume(P::Trail);Key(K::E);assert(V.Hint>0. && V.Now==P::Trail);
            Key(K::One,K::Two);Key(K::Tab,K::One);assert(!V.Metres);
            if (Trial==2)
            {
                Wait(6*Hz,K::One);
                Key(K::E);assert(V.Now==P::Trail && V.Metres==X::Reach);
                Wait(int(std::round(.9*Hz)),K::Two);
            }
            else Wait(9*Hz/2,K::One);
            Key(K::E);assert(V.Now==P::Trail && !V.AtCargo());
            Wait(Hz);
            const double Stop=V.Metres;
            assert(V.AtCargo());Key(K::E);
            Resume(P::Found);Wait(12*Hz);
            Resume(P::Signal);
            Key(K::E);Key(K::Tab,K::E);Key(K::Tab,K::One);assert(V.Now==P::Signal);
            if (Trial==2)
            {
                const auto Saved=Read();
                SeatState.Ready=false;Key(K::Tab);SeatState.Ready=true;
                assert(!V.Active() && SeatState.Partner && O.Now==P::Signal && Read()==Saved);
                Key(K::E);M.Camera=false;Key(K::Tab);M.Camera=true;
                assert(!V.Active() && SeatState.Partner && O.Now==P::Signal && Read()==Saved);
                Key(K::E);
            }
            Key(K::Tab);
            assert(!SeatState.Partner && M.Story.Lead==Hero::Tsarev);
            Resume(P::Distress);Wait(9*Hz);Resume(P::Choice);
            if (Need && !D.Witness)
            {
                Key(K::Three);assert(V.Now==P::Choice && !V.Pick);++Alone;
            }
            if (V.Radio() && D.Pick==3) ++Radio;
            Key(K::One,K::Two);Key(K::E,K::One);assert(V.Now==P::Choice);
            Key(Digit(D.Pick));Resume(P::Aim);
            Key(K::E);assert(V.Now==P::Aim && V.Hint>0.);
            if (Trial==1)
            {
                Wait(2*Hz);Key(K::E);assert(V.Now==P::Aim && V.Hint>0.);
                Wait(5*Hz/2-3);
            }
            else Wait(3*Hz/2-2);
            const double ThrowAt=V.Cycle();
            assert(V.Window());Key(K::E);
            Resume(P::Pull);Wait(15*Hz);Resume(P::Review);
            if (Trial==2)
            {
                Key(K::Tab);assert(V.Now==P::Choice && !V.Pick);
                Key(Digit(D.Pick==1 ? 2:1));Key(K::Tab);assert(V.Now==P::Choice);
                Key(Digit(D.Pick));Wait(3*Hz/2);Key(K::E);Wait(15*Hz);
            }
            assert(V.Ready() && V.Pick==D.Pick && V.Progress()==O);
            if (Trial==1)
            {
                const auto Saved=Read();
                Key(K::R);assert(V.Now==P::Entry && SeatState.Partner && !V.Pick);
                Key(K::BackSpace);Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                Store(Saved);M.BeginChapters();SeatState.Partner=M.Story.Lead==Hero::Utyug;
                Key(K::E);assert(V.Ready() && !SeatState.Partner);
                ++Loads;
            }
            Key(K::E);
            assert(!V.Active() && !O.Active() && B.Page==90 && B.Choice[89]==D.Pick && Read()==B.Encode());
            auto Cold=B;assert(Cold.Decode(Read()));
            assert((std::string_view(Cold.Recall()).find("Дежурный")!=std::string_view::npos)==bool(Need && D.Witness && D.Pick==3));
            assert(Cold.Undo() && Cold.Encode()==Disk);
            Csv<<Hz<<','<<Plan<<','<<D.Witness<<','<<D.Signal<<','<<D.Crew<<','<<D.Pick<<','
               <<int(Need && D.Witness)<<','<<Trial<<','<<Stop<<','<<ThrowAt<<','<<Loads-Before<<','<<Read().size()<<'\n';
            ++Runs;
            if (Trial==0)
            {
                // Сквозная передача в оставшиеся страницы главы. Ошибочный аккорд
                // не должен выбирать, откатывать или менять героя после спасения.
                const auto Saved=Read();
                const int Trust=B.Friendship();
                const auto Block=[&]()
                {
                    const auto Lead=M.Story.Lead;
                    const auto Old=Read();
                    const auto Check=[&](K First,K Second)
                    {
                        Key(First,Second);
                        assert(Read()==Old && B.Encode()==Old && M.Story.Lead==Lead && M.Chapters.Open);
                    };
                    Check(K::One,K::Two);Check(K::One,K::BackSpace);Check(K::Two,K::E);
                    Check(K::Tab,K::One);Check(K::Tab,K::Enter);
                };
                Key(K::I);
                assert(M.Chapters.Open && M.Story.Lead==Hero::Tsarev && M.ChapterRole());
                Block();
                for (int Warn:{1,2})
                {
                    Key(Digit(Warn));
                    const int Shift=Warn==1 ? 1:-1;
                    assert(B.Page==91 && !M.ChapterRole() && B.Friendship()==Trust+Shift);
                    const auto Told=Read();
                    Key(K::One);
                    assert(B.Page==91 && Read()==Told);
                    Key(K::Tab);
                    assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && SeatState.Partner);
                    Block();
                    for (int Answer:{1,2})
                    {
                        Key(Digit(Answer));
                        assert(B.Page==92 && B.Friendship()==Trust+Shift+(Answer==1 ? 1:-1));
                        assert(Cold.Decode(Read()) && !Cold.Answered && Cold.Choice[89]==D.Pick);
                        Key(K::BackSpace);
                        assert(B.Page==91 && Read()==Told);
                        ++Continuations;
                    }
                    Key(K::BackSpace);Key(K::Tab);
                    assert(M.Story.Lead==Hero::Tsarev && B.Page==90 && Read()==Saved);
                }
                Key(K::BackSpace);
                assert(B.Page==89 && !O.Active() && Read()==Disk);
            }
        }
    }
    for (bool Live:{false,true}) for (int Dog:{1,2,3}) for (int Crew:{1,2}) for (char Family:std::string("CA"))
    {
        const auto Disk=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+
            (Live ? 'a':'1')+'b'+'c'+char('0'+Dog)+char('0'+Crew)+'.';
        PosadkaChapters::Reading B;
        assert(Disk.size()==123 && B.Decode(Disk) && B.Page==89);
        const auto Bad=[&](const std::string& S)
        {
            Store(S);APosadkaMode M;M.BeginChapters();M.SaveChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.LandingOrder.Active());
            std::ifstream File(ChapterFile().c_str(),std::ios::binary);
            const std::string Retained{std::istreambuf_iterator<char>(File),{}};
            assert(Retained==S);
            ++Reject;
        };
        for (char Code:std::string("ABCDEFGHIJKLMNOPa?"))
        {
            const auto S=std::string("S89")+Code+"/"+Disk;
            if (Code<'A' || Code>'O' || (Code>='G' && (Code-'G')%3==2 && B.OptionsNow().Count()==2))
            {
                Bad(S);continue;
            }
            Store(S);APosadkaMode M;M.BeginChapters();
            assert(M.ChapterWarning.IsEmpty() && M.LandingOrder.Active() && M.Chapters.Book.Encode()==Disk);
            assert(M.LandingOrder.Save(B,Disk)==S && (M.Story.Lead==Hero::Utyug)==(Code<='D'));
            M.SaveChapters();assert(Read()==S);
            ++Longest;
        }
        Bad("S89A!"+Disk);Bad("S89A/"+Disk+".");
        assert(B.Undo());Bad("S89A/"+B.Encode());
    }
    Csv.close();assert(Csv.good() && Runs==315 && Loads==1995 && Longest==354 && Radio==9 && Alone==18 && Continuations==420);
    std::cout<<"Landing: "<<Runs<<" runs, "<<Loads<<" restores, "<<Longest<<" longest, "<<Reject
             <<" rejected, "<<Alone<<" alone, "<<Radio<<" radio, "<<Continuations<<" to #92\n";
}
