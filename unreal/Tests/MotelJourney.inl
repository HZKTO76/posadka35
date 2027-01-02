// Продолжение ToMotel. Утюг остаётся пешком с момента разгрузки скорой.
// В CSV координаты припаркованной Читырки, без подстановки координат интерьера.
void ThroughMotel(APosadkaMode& M,int Hz,int Path,int& Reloads,std::ofstream& Stops,const auto& Step)
{
    using Night=PosadkaStarlet::Step;
    using Air=PosadkaBulletin::Phase;
    using Shift=PosadkaShift::Phase;
    using Ward=PosadkaBill::Phase;
    const auto& B=M.Chapters.Book;
    const auto& Room=M.Motel;
    const auto& News=M.Broadcast;
    const auto& Duty=M.Duty;
    const auto& Bill=M.BillRun;
    const auto Pass=B.WestPass;
    const bool Hurt=Path==1,Foundry=Path==2;
    const auto Save=[&](int Page,const char* Place)
    {
        assert(M.Walker && B.Page==Page && B.WestPass==Pass && !M.Chapters.Open);
        assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        APosadkaMode Cold;
        Cold.BeginChapters();
        assert(Cold.ChapterWarning.IsEmpty() && Cold.ChapterDisk==M.ChapterDisk);
        assert(Cold.Chapters.Book.Encode()==B.Encode() && Cold.Chapters.Book.ShiftHelp==B.ShiftHelp);
        assert(Cold.ChapterRole() && Cold.Story.Lead==Hero::Utyug && Cold.Car->Pilot->HasRole(true));
        assert(!Cold.Motel.Active() && !Cold.Broadcast.Active() && !Cold.Duty.Active() && !Cold.BillRun.Active());
        ++Reloads;
        Stops<<Path<<','<<Hz<<','<<Page<<','<<Place<<",Утюг,"
             <<M.Car->At.X*.01<<','<<M.Car->At.Y*.01<<",,0,"<<M.ChapterDisk<<'\n';
    };
    const auto Hold=[&](int Frames,K Key=K::None){while (Frames-- >0) Step(Key);};
    const auto Until=[&](const auto& Scene,auto Target,K Key=K::None)
    {
        for (int I=0;I<10*Hz && Scene.Now!=Target;++I) Step(Key);
        assert(Scene.Now==Target && M.Story.Lead==Hero::Utyug);
    };
    const auto Together=[&](K A,K Other)
    {
        M.User.Chord=Other;
        Step(A);
        M.User.Chord=K::None;
    };

    const auto RejectEntry=[&]()
    {
        const auto Saved=M.ChapterDisk;
        M.User.Key=K::E;M.User.Chord=K::R;
        assert(M.TickChapters(1.f/Hz)); // Иначе общий Tick отправит автомобиль на старт.
        M.User.Key=M.User.Chord=K::None;
        assert(!Room.Active() && !News.Active() && !Duty.Active() && !Bill.Active() && Saved==M.ChapterDisk);
        M.User.Key=K::R;
        assert(!M.TickChapters(1.f/Hz));
        M.User.Key=K::None;
    };

    // №23. Вызов, пропуск ремонта после перевязки и успешный ремонт.
    assert(B.Page==23 && M.Walker && B.First(21)==!Hurt);
    RejectEntry();
    Step(K::E);
    assert(Room.Now==Night::Desk && Room.Hurt==Hurt && Room.Duet==(Path==0));
    assert(Room.Loud==Foundry && Room.Carry==!Hurt);
    Together(K::One,K::Two);
    assert(!Room.Choice);
    Step(Path ? K::Two:K::One);
    if (Hurt) assert(Room.Now==Night::Wrap);
    if (Path)
    {
        Until(Room,Night::Wire);
        Hold(Hz);
        assert(Room.InWindow());
        Together(K::E,K::Enter);
        assert(!Room.Held && Room.T>1.);
        if (Foundry) {Step(K::E);M.User.HoldingE=true;}
    }
    Until(Room,Night::Key);
    M.User.HoldingE=false;
    assert(Room.Helped==Foundry);
    Hold(Hz);
    Step(K::E);
    assert(Room.Now==Night::Bed && !PosadkaStarlet::SpeakingUtug(Room));
    Until(Room,Night::Guard);
    assert(PosadkaStarlet::SpeakingUtug(Room));
    Until(Room,Night::Review);
    Step(K::E);
    assert(!Room.Active() && B.Choice[23]==1+int(Foundry));
    Save(24,"ключ от номера");

    // №24. Царёв сможет услышать голосовое только после тихой поездки с ремнём.
    RejectEntry();
    Step(K::E);
    assert(Room.Now==Night::Bag && Room.Voice==(Path==0) && Room.Helped==Foundry);
    Step(K::E);
    Until(Room,Night::Search);
    const int First=Foundry ? 2:1;
    for (int Item:{First,3-First})
    {
        Step(Item==1 ? K::One:K::Two);
        assert(Room.Now==Night::Study && Room.First==First && Room.Item==Item);
        Hold(6*Hz/5);
        Step(K::E);
    }
    assert(Room.Now==Night::Decide && Room.Seen==3);
    if (Foundry)
    {
        Step(K::E);
        assert(Room.Now==Night::Compare && Room.Item==2);
        Together(K::A,K::D);
        Together(K::E,K::A);
        Step(K::One);
        assert(Room.Now==Night::Compare && Room.Item==2 && !Room.Choice);
        Hold(Hz/2);
        assert(Room.Compared==2);
        Step(K::A);
        Hold(Hz/2);
        assert(Room.SameMark() && Room.Item==1 && Room.First==2);
        Step(K::E);
        assert(Room.Now==Night::Decide && !Room.Choice);
    }
    Together(K::Three,K::One);
    if (Path) Step(K::Three);
    assert(!Room.Choice);
    Step(Foundry ? K::One:Hurt ? K::Two:K::Three);
    assert(Room.Now==Night::Word && Room.Choice==3-Path);
    if (Foundry) assert(std::string(PosadkaStarlet::Line(Room)).find("пятёрк")!=std::string::npos);
    Hold(23*Hz/10);
    assert(bool(*PosadkaStarlet::Line(Room))==Foundry);
    Until(Room,Night::Review);
    Step(K::E);
    assert(!Room.Active() && B.Choice[24]==3-Path);
    Save(25,"бронза и диск");

    // №25. Номер автобуса и свидетель из кювета переживают отмену эфира.
    RejectEntry();
    Step(K::E);
    Until(News,Air::Faces);
    Step(K::BackSpace);
    assert(!News.Active());
    Save(25,"повтор эфира");
    Step(K::E);
    assert(News.Bus==!Hurt && News.Witness==!Hurt && News.Knows==!Hurt);
    Until(News,Air::Desk);
    Step(K::Three);
    assert(!News.Choice && !News.CanMix());
    if (!Hurt)
    {
        assert(News.Offset==(Foundry ? -4:3));
        Step(K::E);
        Hold(Hz-1);
        assert(News.InWindow());
        Together(K::E,K::One);
        assert(!News.Mark && News.T>1.);
        Step(K::E);
        Until(News,Air::Align);
        const int Original=News.Offset;
        Together(K::A,K::E);
        Together(K::D,K::H);
        assert(News.Now==Air::Align && News.Offset==Original && !News.Matched && !News.Misses);
        for (int I=0;I<6 && News.Offset;++I) Step(News.Offset>0 ? K::A:K::D);
        Step(K::H);
        Step(K::E);
        assert(News.Now==Air::Proof && News.CanMix());
        Until(News,Air::Desk);
    }
    Step(Foundry ? K::Three:Hurt ? K::Two:K::One);
    Until(News,Air::Review);
    Step(K::E);
    assert(!News.Active() && B.Choice[25]==Path+1);
    Save(26,"выпуск");
    RejectEntry();

    // №26. У пропущенного чая и драки нет бонуса чёрного хода.
    Step(K::E);
    assert(Duty.News==Path+1 && Duty.Trusted==Foundry && Duty.Hurt==Hurt);
    Until(Duty,Shift::Search);
    Hold(Hz/2);
    const int Ticket=Duty.Selected;
    Together(K::A,K::E);
    Together(K::D,K::One);
    assert(Duty.Now==Shift::Search && Duty.Selected==Ticket && !Duty.Wrong);
    Step(Duty.Target>Duty.Selected ? K::D:K::A);
    Hold(Hz/2);
    Step(K::E);
    Until(Duty,Shift::Slide);
    Hold(4*Hz/5);
    assert(Duty.Window());
    Together(K::E,K::R);
    assert(!Duty.Pressed && Duty.T>.8 && Duty.Now==Shift::Slide);
    if (!Hurt) Step(K::E);
    Until(Duty,Hurt ? Shift::Spill:Shift::Catch);
    Until(Duty,Shift::Decide);
    if (!Foundry) Step(K::Three);
    assert(!Duty.Choice);
    Step(Foundry ? K::Three:Hurt ? K::Two:K::One);
    Until(Duty,Shift::Review);
    assert(Duty.Clean()==!Hurt && !B.ShiftHelp);
    Save(26,"до подтверждения смены");
    Step(K::E);
    assert(!Duty.Active() && B.ShiftHelp==!Hurt && B.Choice[26]==Path+1);
    Save(27,"адрес Билла");

    // №27. Не нажал тормоз — высвобождай каталку. Из двух доступных
    // выходов на первом пути сознательно выбираем обычную приёмную.
    RejectEntry();
    Step(K::E);
    assert(Bill.Now==Ward::Entry && Bill.Trusted==!Hurt && Bill.Foundry==Foundry);
    Until(Bill,Ward::Push);
    Until(Bill,Ward::Shots,K::W);
    Hold(4*Hz/5);
    assert(Bill.Window());
    Together(K::E,K::Three);
    assert(Bill.PressedAt<0. && Bill.T>.8);
    if (!Hurt) Step(K::E);
    Until(Bill,Hurt ? Ward::Jam:Ward::Brake);
    M.User.HoldingE=Hurt;
    Until(Bill,Ward::Fork);
    M.User.HoldingE=false;
    Together(K::One,K::Two);
    if (Hurt) Step(K::Two);
    assert(!Bill.Choice && Bill.Now==Ward::Fork);
    Step(Foundry ? K::Two:K::One);
    Until(Bill,Ward::Run);
    Hold(3*Hz/2,Foundry ? K::A:K::D);
    Hold(Hz/2,K::S);
    assert(Bill.Aligned());
    Until(Bill,Ward::Shelter,K::W);
    Hold(2*Hz);
    Step(K::E);
    Until(Bill,Ward::Review);
    Step(K::E);
    assert(!Bill.Active() && B.BackDoor()==Foundry && B.Choice[27]==1+int(Foundry));
    Save(28,"за лекарствами");

    assert(B.FoundryRide()==Foundry && B.PharmacyRide()==(Path==0));
    assert(B.OptionsNow().Count()==2+int(!Hurt));
    assert(PosadkaDawn::Take::Crew(B)==(Foundry ? 3:Hurt ? 0:4));
    auto Later=B;
    assert(Later.Record(Hurt ? 1:3,true) && Later.Record(1,true) && Later.Record(2,true));
    assert(Later.Page==31 && Later.Record(3,true)==Foundry);
}
