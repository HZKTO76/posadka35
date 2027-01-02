// №35. Диспетчер, ключи и файл главы настоящие. Положение автомобиля,
// скорость и нажатия кнопок задаёт стенд. Два плеча требуют двух расписок.
void DeliveryRuns(const fs::path& Root)
{
    namespace Road=PosadkaDelivery::Road;
    using P=PosadkaDelivery::Phase;
    using E=PosadkaDelivery::Foley::Event;
    FPaths::Root=(Root/"delivery35").string();
    assert(fs::create_directories(Root/"delivery35"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"delivery-runs.csv");
    Csv<<"hz,relay,rescue,pilot,plan,rough,stops,repairs,slot,driver36\n";
    int Runs=0,Stops=0,Repairs=0;
    for (int Hz:{30,60,120}) for (bool Relay:{false,true}) for (bool Rescue:{false,true})
    for (int Pilot:{1,2}) for (bool Rough:{false,true}) for (int Plan:{1,2,3})
    {
        const bool Loan=Relay && Rescue;
        if (Plan==3 && !Loan) continue;
        // Автобус доступен даже без дуэта. Самого спасения гостей для
        // поручительства Данка мало, как и одного звонка вдвоём.
        auto Past=CheckoutReview::Book();
        Past.Relay32=Relay;
        assert(Past.Record(Rescue ? 3:1,true) && Past.Record(1,true));
        const auto Original=Past.Encode();
        Store(Original);
        APosadkaMode M;
        M.BeginChapters();
        M.Story.Lead=Hero::Utyug;
        auto& D=M.Delivery;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
        const auto Park=[&](Road::Point Goal,double Shift=0.)
        {
            assert(M.Steady && M.Auto.Speed.X==0.);
            M.Auto.At={100.*(Goal.X+Shift),100.*Goal.Y,0.};
        };
        const auto Slot=[&](bool Second,bool Loose)
        {
            return std::string("D35/")+char('0'+Plan)+char('0'+Second)+char('0'+Loose)+"/"+Original;
        };
        const auto Reload=[&](bool Second,bool Loose)
        {
            assert(Read()==Slot(Second,Loose) && M.ChapterWarning.IsEmpty());
            M.BeginChapters();
            assert(B.Page==35 && B.Encode()==Original && D.Now==P::Drive);
            assert(D.Plan==Plan && D.Second==Second && D.Loose==Loose && D.Active());
        };
        const auto Beep=[&](E Sound)
        {
            assert(!M.DeliveryCues.empty() && M.DeliveryCues.back()==Sound);
        };
        // Общий счётчик двух защёлок продолжает ход после первой.
        // Проверяем первый и последний доступные кадры независимо от
        // того, расходует ввод один кадр таймера или нет.
        const auto Click=[&](P Expected,int Ms)
        {
            const int First=((Ms-180)*Hz+999)/1000;
            const int Last=((Ms+180)*Hz+999)/1000-1;
            const int Frame=Pilot==1 ? First:Last;
            for (int I=0;I<2*Hz && D.Now==Expected && D.T*Hz+1.e-4<Frame;++I) Key(K::None);
            assert(D.Now==Expected && std::abs(D.T*Hz-Frame)<1.e-4);
            Key(K::E);
        };
        assert(B.Page==35 && B.OptionsNow().Count()==(Loan ? 3:2) && !D.Active());
        Park(Road::Start);Key(K::E);assert(!D.Active());
        M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
        assert(M.Story.Lead==Hero::Utyug);
        M.Steady=false;Key(K::Tab);M.Steady=true;
        assert(M.Story.Lead==Hero::Utyug);
        Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
        Park(Road::Start,Road::Radius+.01);Key(K::E);assert(!D.Active());
        Park(Road::Start,Road::Radius-.01);
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        assert(!D.Active() && Read()==Original);
        Key(K::E);assert(D.Now==P::Offer);
        if (!Loan) {Key(K::Three);assert(D.Now==P::Offer);}
        Key(Plan==1 ? K::One:Plan==2 ? K::Two:K::Three);
        assert(D.Now==P::Strap && D.Plan==Plan);Beep(E::Load);
        Key(K::E);assert(D.Now==P::Miss && Read()==Original);
        Key(K::E);Click(P::Strap,800);
        assert(D.Now==P::Strap && D.T>.59);
        Wait(2*Hz);assert(D.Now==P::Miss && Read()==Original);
        Key(K::E);Click(P::Strap,800);Click(P::Strap,1600);
        assert(D.Now==P::Drive && D.Talk());
        Wait(Hz);const double BeforeMap=D.T;
        Key(K::M);assert(D.Now==P::Drive && D.T==BeforeMap && D.Talk());
        Reload(false,false);assert(!D.Talk());
        const auto Start=Read();
        assert(Start.size()<=128);
        APosadkaMode Other;
        Other.BeginChapters();
        assert(Other.Delivery.Now==P::Drive && Other.Delivery.Plan==Plan);
        Other.Key(K::BackSpace,Hz);
        assert(!Other.Delivery.Active() && Read()==Original);
        Store(Start);Reload(false,false);

        const int Legs=Plan==3 ? 2:1;
        for (int Leg=0;Leg<Legs;++Leg)
        {
            const bool Second=Leg!=0;
            const bool Shop=Plan!=1 && !Second;
            const auto Goal=Shop ? Road::Shop:Road::Garage;
            assert(D.Target().X==Goal.X && D.Target().Y==Goal.Y && M.Story.Lead==Hero::Tsarev);
            Park(Shop ? Road::Garage:Road::Shop);Key(K::E);
            assert(D.Now==P::Drive && Read()==Slot(Second,false));
            if (Pilot==2) Key(K::Tab);
            const auto Driver=Pilot==2 ? Hero::Utyug:Hero::Tsarev;
            assert(M.Story.Lead==Driver);
            // Без мгновенной смены скорости. В обоих заездах разгоняемся
            // до 3 м/с и одинаково тормозим. Меняется лишь разгон.
            M.Steady=false;
            Key(K::None);Key(K::Tab);assert(M.Story.Lead==Driver);
            const int Rise=Rough ? (Hz+3)/4:2*Hz;
            for (int I=1;I<=Rise;++I)
            {
                M.Auto.Speed.X=Rough ? std::min(300.,1200.*I/Hz):150.*I/Hz;
                Key(K::None);
            }
            assert(D.Now==P::Drive && D.Loose==Rough);
            for (int I=1;I<=2*Hz;++I)
            {
                M.Auto.Speed.X=300.-150.*I/Hz;
                Key(K::None);
            }
            M.Steady=true;
            assert(D.Loose==Rough && Read()==Slot(Second,Rough));
            if (Pilot==2)
            {
                Park(Goal);
                if (!Rough) {Key(K::E);assert(D.Now==P::Drive && B.Page==35);}
                Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
            }
            if (Rough)
            {
                Beep(E::Loose);
                Reload(Second,true);
                Park(Pilot==1 ? Goal:Road::Start);Key(K::E);
                assert(D.Now==P::Repair && Read()==Slot(Second,true));
                Beep(E::Repair);
                Key(K::M);assert(D.Now==P::Drive && D.Loose && Read()==Slot(Second,true));
                Key(K::E);assert(D.Now==P::Repair);
                Key(K::E);assert(D.Now==P::Miss && Read()==Slot(Second,true));
                Key(K::E);Click(P::Repair,1000);
                assert(!D.Talk());
                Reload(Second,false);
                ++Repairs;
            }
            Park(Goal,Road::Radius+.01);Key(K::E);assert(D.Now==P::Drive);
            Park(Goal,Road::Radius-.01);
            M.Steady=false;Key(K::E);M.Steady=true;
            assert(D.Now==P::Drive);
            Key(K::E);assert(D.Now==P::Receipt);
            Beep(Shop ? Plan==3 ? E::Pickup:E::Shop:E::Garage);
            Key(K::E);assert(D.Now==P::Receipt && Read()==Slot(Second,false));
            Key(K::BackSpace);assert(D.Now==P::Drive && !D.Talk() && Read()==Slot(Second,false));
            Key(K::E);assert(D.Now==P::Receipt);Wait(Hz);
            assert(B.Page==35 && Read()==Slot(Second,false));
            Key(K::E);
            if (Plan==3 && !Second)
            {
                assert(D.Talk() && D.Second);
                Reload(true,false);
            }
            ++Stops;
        }
        assert(!D.Active() && B.Page==36 && B.Choice[35]==Plan && Read()==B.Encode());
        assert(M.ChapterWarning.IsEmpty() && M.Story.Lead==Hero::Tsarev);
        M.BeginChapters();
        assert(B.Page==36 && !D.Active() && B.Choice[35]==Plan);
        Csv<<Hz<<','<<Relay<<','<<Rescue<<','<<Pilot<<','<<Plan<<','<<Rough<<','<<Legs<<','
           <<(Rough ? Legs:0)<<','<<Start.size()<<','<<(M.Story.Lead==Hero::Tsarev ? 1:2)<<'\n';
        assert(B.Undo() && B.Encode()==Original);
        ++Runs;
    }
    // Руль и карта не принимают решение о физике груза. Один и тот же
    // поворот при 36 км/ч должен давать тот же результат в погоне.
    int Hazards=0,Changed=0;
    for (int Hz:{30,60,120})
    {
        auto Book=CheckoutReview::Book();
        assert(Book.Record(3,true) && Book.Record(1,true));
        const auto Good="D35/100/"+Book.Encode(),Bad="D35/101/"+Book.Encode();
        for (int Case=0;Case<5;++Case)
        {
            Store(Good);
            APosadkaMode M;
            M.BeginChapters();
            const auto& D=M.Delivery;
            const bool Roll=Case==3,Slip=Case!=0;
            M.Steady=false;
            for (int I=0;I<=Hz;++I)
            {
                const double T=double(I)/Hz,Angle=Case==2 ? -std::min(.3,T):Case==0 ? .5*T:T;
                if (!Roll) M.Auto.Speed={1000.*std::cos(Angle),1000.*std::sin(Angle)};
                M.Auto.Overturned=Roll;
                M.Pursuit.Stars=Roll || (Case==2 && I<Hz/5) ? 0:3;
                M.Key(K::None,Hz);
            }
            assert(D.Now==P::Drive && D.Loose==Slip && M.DeliveryCues.empty());
            assert(Read()==(Slip ? Bad:Good));
            M.Key(K::E,Hz);
            assert(D.Now==P::Drive);
            M.Pursuit.Stars=0;
            M.Auto.Overturned=false;
            if (Case==4)
            {
                M.Steady=true;M.Auto.Speed={};
                M.Key(K::E,Hz);
                assert(D.Now==P::Repair && M.DeliveryCues.size()==1 && M.DeliveryCues.back()==E::Repair);
            }
            else
            {
                M.Key(K::None,Hz);
                M.Key(K::None,Hz);
                assert(M.DeliveryCues.size()==unsigned(Slip) && (!Slip || M.DeliveryCues.back()==E::Loose));
            }
            APosadkaMode Cold;
            Cold.BeginChapters();Cold.Key(K::None,Hz);
            assert(Cold.Delivery.Now==P::Drive && Cold.Delivery.Loose==Slip && Cold.DeliveryCues.empty());
            ++Hazards;
        }
        // После выхода из машины, смены кузова или возврата на старт
        // первый замер скорости начинает новую серию, даже в розыске.
        for (int Case=0;Case<6;++Case)
        {
            Store(Good);
            APosadkaMode M;
            M.BeginChapters();
            M.Auto.Speed={1000.,0.};M.Key(K::None,Hz);
            assert(M.Delivery.StrapLoad.Primed);
            M.Pursuit.Stars=1;
            M.Walker=Case==0;
            if (Case==1) M.Variant=PosadkaLineup::Troyka;
            if (Case==2) M.Car=nullptr;
            M.User.Key=Case==3 ? K::R:Case==4 ? K::M:Case==5 ? K::G:K::None;
            M.Auto.Speed={};
            assert(!M.TickDelivery(1.f/Hz) && !M.Delivery.StrapLoad.Primed);
            M.Variant=PosadkaLineup::Torp;M.Car=&M.Auto;M.Walker=false;
            M.Key(K::None,Hz);
            assert(M.Delivery.StrapLoad.Primed && !M.Delivery.Loose && Read()==Good);
            ++Changed;
        }
    }
    std::printf("DeliveryMode: %d pursuit and rollover checks, %d interrupted samples OK\n",Hazards,Changed);
    assert(Runs==108 && Stops==120 && Repairs==60 && Csv);
    std::printf("DeliveryMode: %d trips, %d receipts, %d repairs, both drivers, reload and undo OK\n",
                Runs,Stops,Repairs);
}
