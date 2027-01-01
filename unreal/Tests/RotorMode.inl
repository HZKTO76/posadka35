// №88. Реальные методы APosadkaMode с файлом в отдельном профиле.
void RotorRuns(const fs::path& Root)
{
    namespace X=PosadkaRotor;
    using P=X::Phase;
    FPaths::Root=(Root/"rotor88").string();
    assert(fs::create_directories(Root/"rotor88"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"rotor-runs.csv");
    Csv<<"hz,signal87,pick,pause,trial,hover_offset,locked_s,smooth,loads,bytes,witness84,both\n";
    int Runs=0,Loads=0,Reject=0,Longest=0,Wins=0,Alone=0,Radio=0;
    for (int Signal:{1,2,3}) for (bool Witness:{false,true})
    {
        auto Base=RotorReview::Book(Signal);
        Base.PortWitness=Witness;
        const auto Disk=Base.Encode();
        for (char C:std::string("ABCDEFGHabcdefghIi@")) for (int Pick=0;Pick<=3;++Pick)
        {
            if (((C>='A' && C<='F') || C=='e' || C=='f') && !Pick) continue;
            if ((C=='G' || C=='H' || C=='g' || C=='h') && (Pick==1 || Pick==2)) continue;
            const auto S=std::string("H88")+C+char('0'+Pick)+"/"+Disk;
            Store(S);
            APosadkaMode M;M.BeginChapters();M.SaveChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.RotorOrder.Active() && Read()==S);
            ++Reject;
        }
        for (int Hz:{30,60,120}) for (int Pick=1;Pick<=2;++Pick)
        for (int Pause:{0,1}) for (int Trial=0;Trial<6;++Trial)
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.RotorOrder;auto& V=M.Motel.Rotor;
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
                Key(K::BackSpace);assert(!V.Active() && M.RotorCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                M.Story.Lead=Hero::Utyug;
                O={};B={};M.BeginChapters();
                assert(O==Was && O.Active() && B.Encode()==Disk && !M.RoofOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);
                Key(K::E);
                assert(V.Now==Phase && V.Progress()==O && V.Signal==Signal && !V.T);
                ++Loads;
            };
            M.BeginChapters();assert(B.Page==88 && !O.Active());
            Park(.1);M.Story.Lead=Hero::Utyug;
            M.Auto.DriverSeat.Partner=true;
            Key(K::E);assert(!V.Active());
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Hero::Utyug && !V.Active());
            }
            Key(K::Tab);assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);
            Park(X::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bRotorMissing && !O.Active() && Read()==Disk);
            Key(K::E);assert(!M.bRotorMissing);
            if (Pause)
            {
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.RotorCues.empty() && O.Active());
                Key(K::E);
            }
            Resume(P::Entry);Wait(9*Hz);Resume(P::Board);
            Wait(9*Hz);Resume(P::Cruise);Wait(12*Hz);Resume(P::Hover);
            Key(K::E);assert(!V.Locked() && V.Hint>0. && V.Offset==3.6);
            if (Trial==1) Wait(6*Hz);
            if (Trial==2 || Trial==3)
            {
                for (int J=0;J<4*Hz;++J) Key(Trial==2 ? K::Two:K::One);
                assert(V.Edge && std::abs(V.Offset)==X::Reach && V.Speed==0.);
            }
            if (Trial==4)
            {
                Key(K::One,K::Two);assert(V.Offset==3.6);
                Key(K::E,K::One);assert(V.Offset==3.6);
                M.User.Key=K::One;M.TickChapters(2.f);M.User.Key=K::None;
                assert(V.Offset>3.5 && !V.Locked());
                Key(K::R);Wait(30*Hz);
            }
            const bool Left=V.Offset>0.;
            const int HoldFrames=int(std::round(std::abs(V.Offset)/2.4*Hz));
            for (int J=0;J<HoldFrames;++J) Key(Left ? K::One:K::Two);
            Key(K::E);assert(V.Now==P::Hover && !V.Locked());
            Wait(Hz*3/2);assert(V.Locked() && std::abs(V.Offset)<.06);
            const double Gap=V.Offset,Elapsed=V.T;
            const bool Clean=Trial==0 || Trial>=4;
            Key(K::E);
            assert(V.Smooth==Clean && M.RotorCalls==1);
            Resume(P::Call);Wait(9*Hz);Resume(P::Choice);
            assert(V.Smooth==Clean);
            Key(K::Three);Key(K::E,Digit(Pick));assert(V.Now==P::Choice);
            Key(Digit(Pick));Resume(P::After);Wait(12*Hz);Resume(P::Review);
            if (Trial==5)
            {
                Key(K::Tab);assert(V.Now==P::Choice && V.Pick==0 && V.Smooth==Clean);
                Key(Digit(3-Pick));Wait(12*Hz);
            }
            const int Result=Trial==5 ? 3-Pick:Pick;
            assert(V.Ready() && V.Pick==Result);
            Key(K::E);
            assert(!V.Active() && !O.Active() && B.Page==89 && B.Choice[88]==Result && Read()==B.Encode());
            auto Cold=B;assert(Cold.Decode(Read()));
            const bool Need=Signal==2 && Result==2,Both=!Need || Witness;
            assert(Cold.PortWitness==Witness && Cold.OptionsNow().Count()==2+Both);
            assert((std::string_view(Cold.Recall()).find("Дежурный")!=std::string_view::npos)==(Need && Witness));
            if (Need && Witness) ++Radio;
            if (!Both)
            {
                assert(!Cold.Record(3,true) && Cold.Encode()==Read());
                ++Alone;
            }
            assert(Cold.Undo() && Cold.Encode()==Disk);
            Csv<<Hz<<','<<Signal<<','<<Result<<','<<Pause<<','<<Trial<<','<<Gap<<','<<Elapsed<<','
               <<Clean<<','<<Loads-Before<<','<<Read().size()<<','<<Witness<<','<<Both<<'\n';
            ++Runs;Wins+=Clean;
        }
    }
    for (int Signal:{1,2,3,5,6,7}) for (char Family:std::string("CA")) for (bool Witness:{false,true})
    {
        const auto Base=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+
            (Witness ? 'a':'1')+'b'+char((Signal>4 ? 'a':'1')+(Signal&3)-1)+'.';
        PosadkaChapters::Reading B;
        assert(Base.size()==121 && B.Decode(Base) && B.Page==87);
        for (int Dog=1;Dog<=B.OptionsNow().Count();++Dog)
        {
            auto Entry=B;assert(Entry.Record(Dog,true));
            const auto Disk=Entry.Encode();assert(Disk.size()==122);
            for (P Phase:{P::Entry,P::Board,P::Cruise,P::Hover,P::Call,P::Choice,P::After,P::Review})
            for (int Pick:{0,1,2}) for (bool Smooth:{false,true})
            {
                const X::Order Order{Phase,Pick,Smooth};
                if (!Order.Valid(Entry)) continue;
                Store(Disk);
                APosadkaMode M;M.BeginChapters();M.RotorOrder=Order;M.SaveChapters();
                assert(Read().size()==128 && M.ChapterWarning.IsEmpty());
                APosadkaMode Check;Check.BeginChapters();
                assert(Check.ChapterWarning.IsEmpty() && Check.RotorOrder==Order && Check.Story.Lead==Hero::Tsarev);
                assert(Check.Chapters.Book.Encode()==Disk);
                ++Longest;
            }
        }
    }
    Csv.close();assert(Csv.good() && Runs==432 && Loads==1728 && Longest==960 && Wins==216);
    assert(Radio==36 && Alone==36);
    std::cout<<"Rotor: "<<Runs<<" runs, "<<Wins<<" clean, "<<Loads<<" restores, "
             <<Longest<<" longest, "<<Reject<<" rejected, "<<Alone<<" alone, "<<Radio<<" radio\n";
}
