// №34. Настоящие TickChapters и журнал. Ввод, машина, роли и камера на стенде.
void HomeRuns(const fs::path& Root)
{
    namespace H=PosadkaHome;
    using P=H::Phase;
    using E=H::Event;
    FPaths::Root=(Root/"home34").string();
    assert(fs::create_directories(Root/"home34"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"home-runs.csv");
    Csv<<"hz,call19,rescue20,pilot,fired,choice,slot,driver35,witness,proof44\n";
    int Runs=0,Proofs=0,Witnesses=0;
    for (int Hz:{30,60,120}) for (int Call:{1,2,3}) for (int Rescue:{1,2,3})
    for (int Pilot:{1,2}) for (int Fired:{1,2}) for (int Pick:{1,2,3})
    {
        const bool Voice=Call==3 && Rescue==3;
        if (Pick==3 && !Voice) continue;
        // Сначала реальный показ БПАН с Михой, затем дуэт у ЦРБ.
        H::Reading Past;
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,1,1,1,1,1,1,2}) assert(Past.Record(N,true));
        assert(Past.Page==19 && Past.HasCrewNumber());
        assert(Past.Record(Call,true) && Past.Record(Rescue,true));
        while (Past.Page<34) assert(Past.Record(1,true));
        const auto Original=Past.Encode();
        Store(Original);
        APosadkaMode M;
        M.BeginChapters();
        const Hero Before=Pilot==1 ? Hero::Tsarev:Hero::Utyug;
        const Hero After=Fired==1 ? Before:Pilot==1 ? Hero::Utyug:Hero::Tsarev;
        M.Story.Lead=Before;
        auto& D=M.ReturnRide;
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Home;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
        const auto Park=[&](H::Road::Point Goal,double Shift=0.)
        {
            M.Auto.At={100.*(Goal.X+Shift),100.*Goal.Y,0.};
        };
        const auto Until=[&](P Expected)
        {
            for (int I=0;I<4*Hz && V.Now!=Expected;++I) Key(K::None);
            assert(V.Now==Expected && M.Motel.Active() && B.Page==34);
        };
        // Первый и последний допустимые кадры выбирают разные пилоты.
        const auto InTime=[&](E Cue)
        {
            const int Ms=H::Foley::CueMs(Cue);
            const int First=((Ms-220)*Hz+999)/1000,Last=((Ms+220)*Hz+999)/1000-1;
            assert(!M.HomeCues.empty() && M.HomeCues.back()==Cue);
            Wait(Pilot==1 ? First:Last);
            if (Cue==E::Start) assert(D.Turning && H::Lit(D.T,Cue));
            else assert(V.Window());
            Key(K::E);
        };
        const auto Goal=Call==1 ? H::Road::Roma:H::Road::Ash;
        assert(B.Encode()==Original && B.FireLead()==Voice && B.OptionsNow().Count()==(Voice ? 3:2));
        assert(D.Distance(B,Goal.X,Goal.Y)==0. && !D.Active());
        Park(Call==1 ? H::Road::Ash:H::Road::Roma);Key(K::E);
        Park(Goal,H::Road::Radius+.01);Key(K::E);
        Park(Goal,H::Road::Radius-.01);
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Walker=true;Key(K::E);M.Walker=false;
        M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        assert(!D.Active() && M.HomeCues.empty() && !V.Active());
        Key(K::E);assert(D.Turning);Key(K::M);assert(!D.Active() && M.HomeCues.empty());
        Key(K::E);Park(Goal,H::Road::Radius+.01);Key(K::None);assert(!D.Active());
        Park(Goal);Key(K::E);Wait(2*Hz);
        assert(D.Stalled && M.HomeCues.back()==E::Miss && Read()==Original);
        Key(K::BackSpace);assert(!D.Active());
        Key(K::E);Key(K::E);assert(D.Stalled && !D.Fired);
        M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
        assert(D.Stalled && M.Story.Lead==Before);
        if (Fired==1) {Key(K::E);InTime(E::Start);}
        else Key(K::Tab);
        assert(D.Fired==Fired && !D.Stalled && !D.Turning && M.Story.Lead==After);
        const auto Slot=Read();
        assert(Slot==std::string("H34/")+char('0'+Fired)+"/"+Original && Slot.size()<=128);
        APosadkaMode Copy;
        Copy.BeginChapters();
        assert(Copy.ReturnRide.Fired==Fired && !Copy.Motel.Active() && Copy.Chapters.Book.Encode()==Original);
        Copy.Key(K::BackSpace,Hz);assert(!Copy.ReturnRide.Active() && Read()==Original);
        Store(Slot);M.BeginChapters();
        assert(!D.Ash(B) && D.Fired==Fired && !M.Evac.Active());
        Park(H::Road::Ash);Key(K::E);assert(!V.Active());
        Park(H::Road::Roma);
        M.Stage=false;Key(K::E);M.Stage=true;assert(!M.Motel.Active());
        Key(K::E);assert(V.Active());M.Camera=false;Key(K::None);M.Camera=true;
        assert(!V.Active() && Read()==Slot);
        Key(K::E);Key(K::BackSpace);assert(!V.Active() && D.Fired==Fired);
        Key(K::E);Wait(Hz);Key(K::R);
        assert(V.Now==P::Arrival && V.T==0. && V.Found==(Call==1) && V.Help==(Fired==2));
        assert(V.Rescue==(Rescue==3) && V.Voice==Voice && V.Speaker()==H::Role::Tsarev);
        Until(P::Reply);assert(V.Speaker()==H::Role::Utug);
        Until(P::Keys);assert(M.HomeCues.back()==E::Keys);
        Until(P::Plan);
        assert(!V.Rethink && V.Speaker()==H::Role::Utug);
        if (!Voice) {Key(K::Three);assert(V.Now==P::Plan && !V.Choice);}
        Key(K::One);Until(P::Miss);Key(K::One);assert(V.Now==P::Plan && !V.Choice);
        assert(M.HomeCues.empty() && V.Rethink && V.Speaker()==H::Role::Utug);
        const auto Select=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
        const E Sound=Pick==1 ? E::Demo:Pick==2 ? E::Neighbor:E::Tape;
        Key(Select);Key(K::E);assert(V.Now==P::Miss && !V.Wrong && M.HomeCues.back()==E::Miss);
        Key(K::E);InTime(Sound);
        if (Pick==3)
        {
            for (K Wrong:{K::One,K::Three})
            {
                assert(V.Now==P::Match);
                Key(Wrong);assert(V.Now==P::Miss && V.Wrong && Read()==Slot);
                Key(K::E);assert(!V.Wrong);InTime(Sound);
            }
            Key(K::Two); // 035
        }
        assert(V.Now==P::Report && V.Choice==Pick && !V.Wrong);
        Until(P::Welcome);assert(V.Speaker()==H::Role::Host && M.HomeCues.back()==E::Sofa);
        Until(P::Review);assert(V.Speaker()==H::Role::Roma);
        Key(K::E);assert(V.Active() && !V.Confirm() && Read()==Slot);
        Key(K::One);assert(V.Now==P::Plan && !V.Choice && V.Rethink);
        Key(Select);InTime(Sound);
        if (Pick==3) Key(K::Two);
        Until(P::Welcome);Until(P::Review);Wait(Hz);
        assert(V.Confirm() && Read()==Slot && M.Story.Lead==After);
        Key(K::E);
        assert(!D.Active() && !M.Motel.Active() && M.HomeCues.empty() && B.Page==35 && B.Choice[34]==Pick);
        assert(M.ChapterWarning.IsEmpty() && Read()==B.Encode());
        M.BeginChapters();
        assert(B.Page==35 && B.Choice[34]==Pick && !D.Active() && M.Story.Lead==After);
        auto Next=B;
        while (Next.Page<44) assert(Next.Record(1,true));
        const bool Witness=Rescue==3 && Pick==2;
        assert(Next.NeighbourWitness()==Witness && Next.Extra(34)==(Pick==3));
        assert(Next.OptionsNow().Count()==(Witness || Pick==3 ? 3:2));
        Csv<<Hz<<','<<Call<<','<<Rescue<<','<<Pilot<<','<<Fired<<','<<Pick<<','<<Slot.size()<<','
           <<(M.Story.Lead==Hero::Tsarev ? 1:2)<<','<<Witness<<','<<(Pick==3)<<'\n';
        assert(B.Undo() && B.Encode()==Original);
        ++Runs;Proofs+=Pick==3;Witnesses+=Witness;
    }
    assert(Runs==228 && Proofs==12 && Witnesses==36 && Csv);
    std::printf("HomeMode: %d trips, %d witnesses, %d tapes, ignition, retry, 035, reload and undo OK\n",
                Runs,Witnesses,Proofs);
}
