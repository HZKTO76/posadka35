// №87. Реальные методы APosadkaMode с файлом в отдельном профиле.
void RoccoRuns(const fs::path& Root)
{
    namespace X=PosadkaRocco;
    using P=X::Phase;
    FPaths::Root=(Root/"rocco87").string();
    assert(fs::create_directories(Root/"rocco87"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"rocco-runs.csv");
    Csv<<"hz,keys,signal,choice,pause,trial,calls,matched,result,loads,bytes,both\n";
    int Runs=0,Loads=0,Calls=0,Reject=0,Longest=0,Wins=0;
    for (int Signal:{1,2,3,5,6,7})
    {
        const auto Base=RoccoReview::Book(Signal);
        const auto Disk=Base.Encode();
        for (char C:std::string("ABCDEFabcdefG@")) for (int Pick=0;Pick<=4;++Pick)
        {
            const bool Valid=(C=='A' || C=='B') ? !Pick:
                ((C>='C' && C<='F') || C=='e' || C=='f') && Pick>0 && Pick<=Base.OptionsNow().Count();
            if (Valid) continue;
            const auto S=std::string("K87/")+C+char('0'+Pick)+"/"+Disk;
            Store(S);
            APosadkaMode M;M.BeginChapters();M.SaveChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.RoccoOrder.Active() && Read()==S);
            ++Reject;
        }
        for (int Hz:{30,60,120}) for (int Pick=1;Pick<=Base.OptionsNow().Count();++Pick)
        for (int Pause:{0,1}) for (int Trial=0;Trial<12;++Trial)
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.RoccoOrder;auto& V=M.Motel.Rocco;
            const int Before=Loads;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
            };
            const auto Wait=[&](int Count){while (Count-->0) Key(K::None);};
            const auto Park=[&](double D){M.Auto.At={100.*(X::Venue.X+D),100.*X::Venue.Y,0.};};
            const auto Resume=[&](P Phase)
            {
                assert(V.Now==Phase && V.Progress()==O);
                if (!Pause) return;
                Key(K::BackSpace);assert(!V.Active() && M.RoccoCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                M.Story.Lead=Hero::Tsarev;
                O={};B={};M.BeginChapters();
                assert(O==Was && O.Active() && B.Encode()==Disk && !M.RoofOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterRole() && M.Auto.DriverSeat.Partner);
                Key(K::E);
                assert(V.Now==Phase && V.Progress()==O && V.Signal==Signal && !V.T);
                ++Loads;
            };
            M.BeginChapters();assert(B.Page==87 && !O.Active());
            Park(.1);M.Story.Lead=Hero::Tsarev;
            M.Auto.DriverSeat.Partner=false;
            Key(K::E);assert(!V.Active());
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Hero::Tsarev && !V.Active());
            }
            Key(K::Tab);assert(M.ChapterRole() && M.Auto.DriverSeat.Partner);
            Park(X::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bRoccoMissing && !O.Active() && Read()==Disk);
            Key(K::E);assert(!M.bRoccoMissing);
            if (Pause)
            {
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.RoccoCues.empty() && O.Active());
                Key(K::E);
            }
            Resume(P::Entry);Wait(12*Hz);Resume(P::Choice);
            if (Signal<4) {Key(K::Three);assert(V.Now==P::Choice);}
            Key(Digit(Pick),K::E);assert(V.Now==P::Choice);
            Key(Digit(Pick));Resume(P::Source);
            if (Trial==8)
            {
                M.VoiceTail.Arm(9.);
                const double Started=V.Clock;
                Wait(9*Hz);
                assert(V.Now==P::Source && M.VoiceTail.Held>0.);
                for (int Frame=0;Frame<Hz/5 && V.Now==P::Source;++Frame)
                {
                    const double Was=V.Clock;
                    Key(K::None);
                    assert(std::abs(V.Clock-Was-1./Hz)<1.e-6 && V.Clock==M.Motel.Clock);
                }
                assert(V.Now==P::Listen && !M.VoiceTail.End && V.Clock-Started>=9.0799);
            }
            else Wait(9*Hz);
            Resume(P::Listen);
            if (Trial==11)
            {
                Wait(3*Hz);assert(V.Failed());Key(K::Tab);assert(!V.T && V.Retried);
            }
            const int A=22*Hz/10,Z=30*Hz/10,C=33*Hz/10,D=41*Hz/10;
            const int F=Trial==0 ? A-1:Trial==1 ? A:Trial==2 ? Z-1:Trial==3 ? Z:Trial==4 ? -1:26*Hz/10;
            const int G=Trial==5 ? C-1:Trial==6 ? C:Trial==7 ? D-1:Trial==8 ? D:Trial==9 ? -1:37*Hz/10;
            const bool Valid=F>=A && F<Z && Trial!=10;
            const bool Hit=Valid && (Pick!=3 || (G>=C && G<D));
            for (int I=0;I<6*Hz;++I)
            {
                assert(V.Now==P::Listen);
                if (Trial==10 && I==F) Key(K::E,K::Three);
                else Key((I==F || (Pick==3 && I==G)) ? K::E:K::None);
            }
            assert(V.Matched==Hit && M.RoccoCalls==int(Valid)+int(Hit && Pick==3));
            Resume(P::After);Wait(12*Hz);Resume(P::Review);
            assert(V.Pick==Pick && V.Matched==Hit);
            if (Trial==10)
            {
                Key(K::Tab);assert(V.Now==P::Choice);
                Key(K::R);assert(V.Now==P::Entry);
                Wait(12*Hz);Key(Digit(Pick));Wait(27*Hz);assert(V.Ready() && !V.Matched);
            }
            Key(K::E);
            const int Result=Hit ? Pick:2;
            assert(!V.Active() && !O.Active() && B.Page==88 && B.Choice[87]==Result && Read()==B.Encode());
            assert(!M.ChapterRole() && M.Auto.DriverSeat.Partner);
            auto Cold=B;assert(Cold.Decode(Read()) && Cold.Record(2,true));
            const bool Both=Result!=2 || B.PortWitness;
            assert(Cold.OptionsNow().Count()==2+Both);
            assert(Cold.Undo() && Cold.Undo() && Cold.Encode()==Disk);
            Csv<<Hz<<','<<(Signal&3)<<','<<(Signal>4)<<','<<Pick<<','<<Pause<<','<<Trial<<','<<M.RoccoCalls
               <<','<<Hit<<','<<Result<<','<<Loads-Before<<','<<Read().size()<<','<<Both<<'\n';
            ++Runs;Wins+=Hit;Calls+=M.RoccoCalls;
        }
    }
    for (int Signal:{1,2,3,5,6,7}) for (char Family:std::string("CA")) for (bool Witness:{false,true})
    {
        const auto Base=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+
            (Witness ? 'a':'1')+'b'+char((Signal>4 ? 'a':'1')+(Signal&3)-1)+'.';
        PosadkaChapters::Reading B;
        assert(Base.size()==121 && B.Decode(Base) && B.Page==87 && B.Encode()==Base);
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
        for (bool Won:{false,true}) for (P Phase:{P::Entry,P::Choice,P::Source,P::Listen,P::After,P::Review})
        {
            Store(Base);
            const X::Order Order{Phase,Phase<P::Source ? 0:Pick,Phase>=P::After && Won};
            APosadkaMode M;M.BeginChapters();M.RoccoOrder=Order;M.SaveChapters();
            assert(Read().size()==128 && M.ChapterWarning.IsEmpty());
            APosadkaMode Check;Check.BeginChapters();
            assert(Check.ChapterWarning.IsEmpty() && Check.RoccoOrder==Order && Check.Story.Lead==Hero::Utyug);
            assert(Check.Chapters.Book.Encode()==Base);
            ++Longest;
        }
    }
    for (bool Second:{false,true})
    {
        X::Take V;V.Pick=3;V.Cut(P::Listen);
        if (Second) {V.T=2.5;V.Advance(.01,0,true);assert(V.Again());}
        V.Advance(6.,0,false);assert(V.Repeated && !V.T && V.Hit<0.);
        V.Advance(6.,0,false);assert(V.Now==P::After && !V.Matched);
    }
    Csv.close();assert(Csv.good() && Runs==1080 && Loads==3240 && Longest==720);
    std::cout<<"Rocco: "<<Runs<<" runs, "<<Wins<<" commands, "<<Calls<<" cues, "<<Loads
             <<" restores, "<<Longest<<" longest, "<<Reject<<" rejected\n";
}
