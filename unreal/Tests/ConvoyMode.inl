// №47. Ввод через TickChapters. Движение Читырки задаём вдоль реального пути
// с ограничением разгона и торможения. Положение фургона меняет только игра.
void ConvoyRuns(const fs::path& Root)
{
    namespace C=PosadkaConvoy;
    using L=C::Leg;
    using E=C::Event;
    using Cue=C::Cue;
    FPaths::Root=(Root/"convoy47").string();
    assert(fs::create_directories(Root/"convoy47"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto BookAt=[](int Shop,int StagePick)
    {
        C::Reading B;
        while (B.Page<47) assert(B.Record(B.Page==35 ? Shop:B.Page==36 ? StagePick:1,true));
        return B;
    };
    const auto Book=BookAt(1,1);
    const auto Original=Book.Encode();
    auto After=Book;assert(After.Record(1,true));
    int Trials=0,Bad=0,Resumes=0,Hooks=0,Stops=0,Lost=0;
    const auto Reject=[&](const std::string& S)
    {
        Store(S);APosadkaMode Fail;Fail.BeginChapters();
        assert(!Fail.ChapterWarning.IsEmpty() && !Fail.ConvoyOrder.Active() && !Fail.Chapters.Book.Page);
        Fail.SaveChapters();assert(Read()==S);++Bad;
    };
    for (const auto* Tag:{"V47/","V47/?10/","V47/@10/","V47/K10/","V47/A00/","V47/B30/","V47/C11/",
        "V47/D23/","V47/E11/","V47/F10/","V47/F12/","V47/G11/","V47/H22/","V47/I13/","V47/J10/",
        "V47/J24/","V47/A10-","V47/A10/V47/A10/","V47/A10/J46/1/"})
        Reject(Tag+Original);
    Reject("V47/A10/"+After.Encode());
    Reject("V47/J23/"+Original+".");
    for (const auto& Locked:{BookAt(2,1),BookAt(1,2)})
    {
        assert(Locked.OptionsNow().Count()==2);
        Reject("V47/G13/"+Locked.Encode());
        Reject("V47/H23/"+Locked.Encode());
        Reject("V47/J13/"+Locked.Encode());
        Store("V47/E10/"+Locked.Encode());
        APosadkaMode Gate;Gate.BeginChapters();Gate.Story.Lead=Hero::Utyug;
        const auto Near=C::Mark(C::Road::Failure+32.);
        Gate.Auto.At={100.*Near.X,100.*Near.Y};
        Gate.Key(K::Three);
        assert(Gate.Convoy.Phase==L::Decide && !Gate.ConvoyOrder.Pick && Gate.ChapterWarning.IsEmpty());
        Gate.Key(K::Two);assert(Gate.ConvoyOrder.Pick==2);
    }

    std::ofstream Csv(Root/"convoy-runs.csv");
    Csv<<"hz,first_driver,choice,swap_frames,failure_frames,finish_frames,signal_m,blocked_m,"
          "max_van_mps,max_tow_mps,min_tow_m,max_tow_m,reloads,slot_bytes\n";
    const double Start=-C::Distance(C::Road::Ready,C::Mark(0.));
    for (int First:{1,2}) for (int Pick:{1,2,3})
    {
        std::string Accepted;
        int Baseline=0;
        for (int Hz:{30,60,120})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Convoy;
            auto& O=M.ConvoyOrder;
            auto& B=M.Chapters.Book;
            const Hero Lead=First==1 ? Hero::Tsarev:Hero::Utyug;
            M.Story.Lead=Lead;
            const double Dt=1./Hz;
            double Along=Start,Speed=0.,MaxVan=0.,MaxTow=0.,Signal=-1.,MinGap=100.,MaxGap=0.;
            int Frames=0,Loads=0;
            const auto Key=[&](K Input)
            {
                M.Key(Input,Hz);++Frames;
                assert(Frames<230*Hz && M.ChapterWarning.IsEmpty());
            };
            const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
            const auto Heard=[&](E Event){assert(!M.Radio.empty() && M.Radio.back()==Event);};
            const auto Checkpoint=[&](L Leg)
            {
                assert(O.Step==Leg && V.Phase==Leg && O.Valid(B) && O.First==First);
                const auto Disk=Read();
                assert(Disk==O.Save(B,"") && Disk.size()<=128);
                APosadkaMode Reload;Reload.BeginChapters();
                assert(Reload.ChapterWarning.IsEmpty() && Reload.ConvoyOrder==O);
                assert(Reload.Chapters.Book.Encode()==Original && !Reload.SidingOrder.Active());
                Reload.Van=false;Reload.Key(K::None,Hz);
                const auto Expected=Leg==L::Haul ? L::Hook:Leg;
                assert(Reload.Convoy.Phase==Expected && Reload.ConvoyOrder.Step==Expected);
                assert(!Reload.Convoy.Speed && Reload.Radio.empty() && Read()==Disk);
                ++Loads;
            };
            const auto Position=[&](double Offset=0.,bool Reverse=false)
            {
                const auto A=C::Place(std::max(0.,Along));
                const double X=std::cos(A.Yaw),Y=std::sin(A.Yaw);
                const double Back=std::clamp(Along/Start,0.,1.);
                M.Auto.At={100.*(A.X+Back*(C::Road::Ready.X-A.X)-Offset*Y),
                    100.*(A.Y+Back*(C::Road::Ready.Y-A.Y)+Offset*X),100.*A.Z};
                M.Auto.Forward=Reverse ? FVector2D{-X,-Y}:FVector2D{X,Y};
                M.Auto.Speed={100.*Speed*X,100.*Speed*Y};
                M.Steady=std::abs(Speed)<.25;
            };
            const auto Roll=[&](double Requested,bool Pass=false)
            {
                const double Next=Speed+std::clamp(Requested-Speed,(Speed<0. ? -1.65:-3.2)*Dt,(Speed<0. ? 3.2:1.65)*Dt);
                Along+=.5*(Speed+Next)*Dt;
                Speed=Next;
                // При объезде стоящего фургона оставляем ширину полосы сбоку.
                const double Wide=Pass ? 3.6*std::clamp((10.-std::abs(Along-C::Road::Failure))/5.,0.,1.):0.;
                Position(Wide);
                const auto Previous=V.Phase;
                const double Before=V.At,OldSpeed=V.Speed;
                Key(K::None);
                const bool Pull=Previous==L::Haul;
                const double Limit=Pull ? 5.:10.5;
                assert(V.At>=Before && V.At-Before<=Dt*Limit+.0011);
                assert(V.Speed>=0. && V.Speed<=Limit && V.Speed-OldSpeed<=(Pull ? 1.75:2.2)*Dt+1.e-6);
                if (Pull)
                {
                    assert(!V.Slack && V.Phase!=L::Hook);
                    const double Gap=C::Distance(C::Mark(V.At),C::Mark(Along));
                    MinGap=std::min(Gap,MinGap);MaxGap=std::max(Gap,MaxGap);
                    MaxTow=std::max(MaxTow,V.Speed);
                }
                else MaxVan=std::max(MaxVan,V.Speed);
                if (V.Playing==Cue::Signal && Signal<0.)
                {
                    Signal=C::Road::Swap-V.At;
                    Heard(E::Signal);assert(Signal>=44. && Signal<=45.);
                }
            };
            const auto StopAt=[&](double Goal,double Limit,bool Pass=false)
            {
                while (std::abs(Goal-Along)>.004 || std::abs(Speed)>.012)
                {
                    const double D=Goal-Along;
                    const double Wanted=std::min({Limit,std::sqrt(2.9*std::abs(D)),3.*std::abs(D)});
                    Roll(std::copysign(Wanted,D),Pass);
                }
                Speed=0.;Position();
            };
            const auto Follow=[&](L Leg)
            {
                while (V.Phase==Leg)
                    Roll(std::clamp(V.Speed+.9*(V.At-Along-10.),0.,11.));
                while (Speed>.001) Roll(0.);
                assert(std::abs(V.At-Along-10.)<1.5);
            };

            Position(3.6);Key(K::E);assert(!O.Active());Position();
            M.Van=false;Key(K::E);M.Van=true;assert(!O.Active());
            M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!O.Active());
            M.Steady=false;Key(K::E);M.Steady=true;assert(!O.Active());
            M.Walker=true;Key(K::E);M.Walker=false;assert(!O.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!O.Active());
            Key(K::E);Heard(E::Start);Checkpoint(L::First);
            Wait(Hz);Key(K::M);assert(!V.Busy() && M.Radio.empty());
            // Сохранён первый отрезок. После закрытия меню игра продолжает
            // колонну, пока игрок явно не отменит заезд на стоянке.
            M.Pursuit.Stars=2;Key(K::None);M.Pursuit.Stars=0;
            M.Steady=false;Key(K::BackSpace);M.Steady=true;
            assert(O.Step==L::First && Read()==O.Save(B,""));
            Key(K::BackSpace);assert(!O.Active() && Read()==Original);
            Key(K::E);Heard(E::Start);
            Wait(4*Hz-1);assert(!V.At && V.Busy());Key(K::None);assert(!V.Busy());
            // Игрок остановился. Ведущий уходит вперёд и ждёт, затем
            // пропускает помеху на расстоянии 75 м от начала пути.
            Wait(14*Hz);
            assert(V.At>16. && V.At<32. && V.Speed<.07);++Lost;
            const double WaitingAt=V.At;
            Position(47.);Wait(Hz);assert(!V.Speed && std::abs(V.At-WaitingAt)<.003);
            Position();
            const double Barrier=75.;
            while (!V.Blocked || V.Speed>.01)
            {
                M.Ahead=Barrier-V.At;
                Roll(std::clamp(V.Speed+.9*(V.At-Along-10.),0.,11.));
            }
            M.Ahead=0.;StopAt(Barrier-10.,4.);
            const double Block=V.At;
            assert(V.Blocked && Block<=Barrier+.01 && V.Speed<.25);
            Wait(Hz);assert(V.At==Block && V.Blocked);++Stops;
            M.Ahead=1000.;
            Follow(L::First);Checkpoint(L::Change);
            assert(Signal>0. && V.Called && V.At==C::Road::Swap);
            const int SwapFrame=Frames;
            M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
            Position(4.1);Key(K::Tab);Position();assert(O.Step==L::Change && M.Story.Lead==Lead);
            M.Steady=false;Key(K::Tab);M.Steady=true;assert(M.Story.Lead==Lead);
            Key(K::Tab);Heard(E::Swap);Checkpoint(L::Second);
            assert(O.Driver()==3-First && M.Story.Lead!=Lead);
            Wait(4*Hz);
            M.Story.Lead=Lead;
            const double Park=V.At;Key(K::E);Wait(Hz);assert(V.At==Park && !V.Speed);
            M.Steady=false;Key(K::Tab);M.Steady=true;assert(M.Story.Lead==Lead);
            Key(K::Tab);assert(M.Story.Lead!=Lead);
            Follow(L::Second);Checkpoint(L::Pass);
            Heard(E::Breakdown);assert(V.At==C::Road::Failure);
            const int FailureFrame=Frames;
            StopAt(C::Road::Failure+32.,8.,true);Checkpoint(L::Decide);
            const K Select=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            M.Steady=false;Key(Select);M.Steady=true;
            Position(7.1);Key(Select);Position();assert(!O.Pick);
            Key(Select);assert(O.Pick==Pick);
            if (Pick==1)
            {
                Checkpoint(L::Return);
                Key(K::E);assert(V.Phase==L::Return);
                StopAt(C::Road::Failure-9.,3.5,true);
                Key(K::E);Heard(E::Rescue);assert(V.Doors()==0.);
                Wait(2*Hz);assert(V.Doors()>97.9);Wait(2*Hz);assert(!V.Doors());
            }
            if (Pick==3)
            {
                Checkpoint(L::Hook);
                StopAt(C::Road::Failure+9.,3.5);
                Position(0.,true);Key(K::E);assert(V.Phase==L::Hook);
                Position(1.6);Key(K::E);assert(V.Phase==L::Hook);
                Position();Key(K::E);Heard(E::Crew);Checkpoint(L::Haul);
                // После прерывания под нагрузкой безопасность важнее
                // восстановления скорости. Нужен новый зацеп на стоянке.
                Wait(4*Hz);
                for (int I=0;I<2*Hz;++I) Roll(3.);
                assert(V.Speed>1. && V.At>C::Road::Failure+1.);
                M.Convoy={};M.ConvoyOrder={};M.BeginChapters();
                Key(K::None);assert(V.Slack && O.Step==L::Hook && !V.Speed);
                assert(V.At==C::Road::Failure && O.Driver()==3-First);
                ++Loads;
                StopAt(V.At+9.,2.5);
                Key(K::E);Heard(E::Crew);Wait(4*Hz);
                Position(5.5);Key(K::None);assert(V.Phase==L::Hook && V.Slack);
                Position();Key(K::E);Heard(E::Crew);Wait(4*Hz);
                assert(V.Phase==L::Haul && !V.Slack);++Hooks;
                StopAt(C::End(),4.2);
                assert(V.At==C::End()-8.5 && MinGap>7. && MaxGap<11. && MaxTow>4.);
            }
            else
            {
                Checkpoint(L::Finish);
                if (Pick==2) {Heard(E::Solo);Wait(4*Hz);}
                StopAt(C::End(),9.,Pick==1);
                assert(V.At==C::Road::Failure);
            }
            Checkpoint(L::Review);Heard(E::Finish);
            assert(V.Busy());Key(K::E);assert(B.Page==47);
            Wait(2*Hz);Position(3.6);Key(K::E);Position();assert(B.Page==47);
            Key(K::E);
            assert(!O.Active() && B.Page==48 && B.Choice[47]==Pick && M.Radio.empty());
            assert(Read()==B.Encode() && M.Story.Lead!=Lead && MaxVan>10.);
            if (Hz==30) {Accepted=Read();Baseline=Frames;}
            else {assert(Accepted==Read());assert(std::abs(Frames*Dt-Baseline/30.)<.4);}
            Csv<<Hz<<','<<First<<','<<Pick<<','<<SwapFrame<<','<<FailureFrame<<','<<Frames<<','
               <<Signal<<','<<Block<<','<<MaxVan<<','<<MaxTow<<','<<(Pick==3 ? MinGap:0.)<<','
               <<MaxGap<<','<<Loads<<','<<Read().size()<<'\n';
            Key(K::I);assert(M.Chapters.Open);
            Key(K::BackSpace);assert(Read()==Original && !O.Active() && B.Page==47);
            ++Trials;Resumes+=Loads;
        }
    }
    assert(Trials==18 && Resumes==144 && Hooks==6 && Bad==27 && Lost==18 && Stops==18 && Csv);
    std::printf("ConvoyMode: %d trials, %d reloads, %d rejected, %d stops, %d waits, %d rehitches\n",
        Trials,Resumes,Bad,Stops,Lost,Hooks);
}
