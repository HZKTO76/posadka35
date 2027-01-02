// Один профиль с пролога. Стенд задаёт точки стоянки, скорость и фронты кнопок.
// Решения, смена актёра, окна сигналов и файлы журнала проходят через режим игры.
void ThroughCheckout(APosadkaMode& M,int Hz,int Path,int& Reloads,std::ofstream& Stops,const auto& Step)
{
    using Fair=PosadkaFair::Phase;
    using Call=PosadkaFamiliar::Phase;
    using Gate=PosadkaCheckout::Phase;
    using Exit=PosadkaFamiliar::Exit;
    namespace Road=PosadkaDawn::Road;
    const auto& B=M.Chapters.Book;
    const auto& F=M.Fair;
    const auto& C=M.Familiar;
    const auto& G=M.Motel.Escape;
    const auto& Ride=M.Evac;
    const auto Stop=[&](int Page,const char* Label)
    {
        APosadkaMode Cold;
        Cold.BeginChapters();
        const auto& Saved=Cold.Chapters.Book;
        assert(B.Page==Page && B.Encode()==Saved.Encode() && M.ChapterDisk==Cold.ChapterDisk);
        assert(!Cold.Motel.Active() && !Cold.Familiar.Active() && Cold.ChapterWarning.IsEmpty());
        assert(Cold.Fair.Active()==F.Active() && Cold.Fair.Pilot==F.Pilot && Cold.Fair.Route==F.Route);
        if (F.Active())
            assert(Cold.Fair.Now==(F.Away() ? Fair::Run:Fair::Out) && Cold.Fair.Careful==F.Careful);
        assert(Saved.FairKey==B.FairKey && Saved.Relay32==B.Relay32 && Saved.DelightsPass==B.DelightsPass);
        assert(Cold.Evac.Choice==Ride.Choice && Cold.Evac.Met==Ride.Met && Cold.Evac.Turn()==-1);
        const bool Partner=M.Story.Lead==Hero::Utyug;
        assert(M.Car->Pilot->HasRole(Partner));
        ++Reloads;
        Stops<<Path<<','<<Hz<<','<<Page<<','<<Label<<','<<(Partner ? "Утюг":"Царёв")<<','
             <<M.Car->At.X*.01<<','<<M.Car->At.Y*.01<<",,0,"<<M.ChapterDisk<<'\n';
    };
    const auto Park=[&](Road::Point P,double D=0.)
    {
        M.Car->At={100.*(P.X+D),100.*P.Y,0.};
        M.Auto.Speed={};
        M.Steady=true;
    };
    const auto Together=[&](K L,K R)
    {
        const auto Disk=M.ChapterDisk;
        const auto Lead=M.Story.Lead;
        M.User.Chord=R;
        Step(L);
        M.User.Chord=K::None;
        assert(Lead==M.Story.Lead && Disk==M.ChapterDisk);
    };
    const auto Wait=[&](const auto& Take,auto Phase)
    {
        for (int I=0;I<6*Hz && Take.Now!=Phase;++I) Step(K::None);
        assert(Take.Now==Phase);
    };
    const auto Hit=[&](const auto& Take)
    {
        for (int I=0;I<6*Hz && !Take.Lit();++I) Step(K::None);
        assert(Take.Lit());
        const double T=Take.T;
        Together(K::E,K::R);
        assert(Take.T>T && Take.Lit());
        Step(K::E);
    };
    const bool Rough=Path==1,Pair=Path==2;
    assert(B.Page==31 && !M.Walker && !F.Active());
    Together(K::E,K::R);
    assert(!F.Active());
    Step(K::E);
    Together(K::One,K::Two);
    assert(F.Now==Fair::Driver && !F.Pilot);
    Step(Rough ? K::Two:K::One);
    assert(F.Now==Fair::Out && F.Pilot==(Rough ? 2:1));
    Stop(31,"за рулём");
    Park(F.Target(),Road::Radius+.01);
    Step(K::E);
    assert(F.Now==Fair::Out);
    Park(F.Target());
    Together(K::Tab,K::E);
    Step(K::E);
    assert(F.Now==Fair::Arrival);
    Step(K::BackSpace);
    assert(F.Now==Fair::Out);
    Step(K::E);
    Wait(F,Fair::Decide);
    Together(K::One,K::Two);
    assert(F.Now==Fair::Decide);
    if (Pair)
    {
        Step(K::Three);
        Together(K::Two,K::One);
        assert(F.Now==Fair::Split);
    }
    Step(K::One);
    assert(F.Now==Fair::Call && F.Route==(Pair ? 3:1));
    Step(K::E);
    assert(F.Now==Fair::Miss);
    Step(K::E);
    Hit(F);
    assert(F.Now==Fair::Loaded);
    Stop(31,Pair ? "кассир и Вики":"носилки");
    Wait(F,Fair::Run);
    M.Steady=false;
    Step(K::None);
    // Разгон и торможение с одинаковой конечной скоростью, без скачка в момент парковки.
    for (int I=1;I<=2*Hz;++I)
    {
        M.Auto.Speed.X=(Rough ? 800.:300.)*std::min(I,2*Hz-I)/Hz;
        Step(K::None);
    }
    assert(F.Careful==!Rough);
    Stop(31,Rough ? "тряска":"бережно");
    Park(F.Target());
    Step(K::E);
    assert(F.Now==Fair::Review);
    Step(K::E);
    assert(B.Page==32 && B.FairKey==!Rough && !F.Active());
    Stop(32,B.FairKey ? "ключ кассира":"без ключа");

    Together(K::R,K::E);
    assert(!C.Active());
    Step(K::E);
    Wait(C,Call::Listen);
    Step(K::E);
    assert(C.Now==Call::Miss);
    Step(K::E);
    Hit(C);
    assert(C.Now==Call::Pass);
    Together(K::Tab,K::One);
    assert(C.Now==Call::Pass);
    if (Rough) Step(K::One);
    else
    {
        const auto Lead=M.Story.Lead;
        Step(K::Tab);
        assert(C.Now==Call::Answer && Lead!=M.Story.Lead);
        Hit(C);
    }
    assert(C.Now==Call::Decide && C.Relay==!Rough);
    Together(K::One,K::Two);
    assert(C.Now==Call::Decide);
    Step(K::One);
    assert(C.Now==Call::Reply);
    Step(K::One);
    assert(C.Now==Call::Decide && M.FamiliarCues.empty());
    const int Answer=Pair ? B.OptionsNow().Count():1;
    Step(Answer==3 ? K::Three:Answer==2 ? K::Two:K::One);
    for (int I=0;I<2*Hz && !C.Ready();++I) Step(K::None);
    assert(C.Ready() && C.Pick==Answer);
    Together(K::E,K::One);
    assert(C.Ready());
    Step(K::E);
    assert(B.Page==33 && B.Relay32==!Rough && !C.Active());
    const auto Route=PosadkaFamiliar::Way(B);
    if (Pair) assert(Route==Exit::Laundry);
    else if (!Rough) assert(Route==Exit::Wheels);
    else assert(Route!=Exit::Wheels && Route!=Exit::Laundry);
    Stop(33,Pair ? "Лера":Rough ? "один голос":"стук колёс");

    Park(Ride.Target());
    Together(K::R,K::E);
    assert(!G.Local());
    Step(K::E);
    assert(G.Now==Gate::Alarm && G.Route==Route);
    Wait(G,Gate::Shutter);
    if (Rough)
    {
        Step(K::E);
        assert(G.Now==Gate::Impact);
        for (int I=0;I<2*Hz;++I) Step(K::None);
        Step(K::E);
        assert(G.Now==Gate::Shutter && G.Jam);
    }
    Hit(G);
    assert(G.Now==Gate::Decide);
    for (int I=0;I<2*Hz && !G.CanChoose();++I) Step(K::None);
    assert(G.CanChoose());
    Together(K::Two,K::One);
    assert(G.Now==Gate::Decide && !G.Choice);
    const int Choice=Rough ? 2:3;
    Step(Rough ? K::Two:K::Three);
    assert(G.Now==Gate::Signal && G.Choice==Choice);
    Step(K::E);
    assert(G.Now==Gate::Miss);
    Step(K::E);
    Hit(G);
    assert(G.Now==Gate::Clear);
    for (int I=0;I<3*Hz && G.Local();++I) Step(K::None);
    assert(!G.Local() && Ride.Choice==Choice && Ride.Meeting());
    Stop(33,"из мотеля");
    Park(Ride.Target());
    Together(K::E,K::Tab);
    assert(Ride.Meeting());
    Step(K::E);
    assert(Ride.Met && !Ride.Meeting());
    Stop(33,Rough ? "Рома":"колонна");
    const auto Driver=M.Story.Lead;
    Step(K::Tab);
    assert(M.Story.Lead!=Driver);
    Park(Ride.Target(),Road::Radius+.01);
    Step(K::E);
    assert(B.Page==33);
    Park(Ride.Target());
    Step(K::E);
    assert(B.Page==34 && B.Choice[33]==Choice && !Ride.Active());
    Stop(34,"у ЦРБ");
}
