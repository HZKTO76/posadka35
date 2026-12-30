// Сценарий целиком проходит через TickChapters, включая перезапуск на диске.
void CheckGate(const fs::path& Root)
{
    using PosadkaGate::Desk;
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Road:{1,2}) for (bool Lie:{false,true})
    for (int Pay:{1,2,3}) for (int Ticket:{1,2,3}) for (bool Answer:{false,true})
    {
        if (Lie && Pay==3) continue; // нет демки и больничной копии чека
        FPaths::Root=(Root/("gate-"+std::to_string(++Runs))).string();
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        auto& G=M.Gate;
        for (int N:{3,1,1,Road,Lie ? 2:3,Lie ? 1:3}) assert(B.Record(N,true));
        M.SaveChapters();
        auto Reload=[&]()
        {
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(Copy.ChapterWarning.IsEmpty() && Copy.Chapters.Book.Encode()==B.Encode());
            assert(!Copy.Gate.Scene.Open && Copy.Gate.Menu==Desk::Closed);
            assert(Copy.Gate.Handoff==G.Handoff && Copy.Gate.Missed==G.Missed);
            assert(Copy.Story.Lead==(B.Page==9 ? Hero::Utyug:Hero::Tsarev));
        };
        auto Key=[&](K Input){M.Key(Input,Hz);};
        assert(std::string_view(M.ChapterPoint())=="леспром");
        M.Story.Lead=Hero::Utyug;
        Key(K::E); assert(G.Menu==Desk::Closed);
        M.Story.Lead=Hero::Tsarev;
        M.Car->At.X=4500.1;
        Key(K::E); assert(G.Menu==Desk::Closed);
        M.Car->At.X=4500.;
        Key(K::E); assert(G.Menu==Desk::Pay);
        Key(K::BackSpace); assert(G.Menu==Desk::Closed);
        Key(K::E); Key(K::Three);
        if (Lie) assert(G.Menu==Desk::Pay);
        else
        {
            assert(G.Menu==Desk::Check);
            Key(Road==1 ? K::One:K::Two);
            assert(G.Menu==Desk::Disputed && B.Page==6);
        }
        if (Pay==3) { Key(K::Three); Key(Road==1 ? K::Two:K::One); }
        else Key(Pay==1 ? K::One:K::Two);
        assert(B.Page==7 && B.LotPaid()==(Pay!=2) && int(B.Choice[6])==Pay);
        Reload();
        assert(std::string_view(M.ChapterPoint())=="привокзал");
        M.StoryPoints.Here={40000.,38900.};
        M.Car->At={9999.,38900.};
        Key(K::None); assert(G.Travel<0.);
        M.Car->At.X=10000.;
        Key(K::None); assert(G.Travel==0.);
        M.Car->At.X=40000.;
        Key(K::E); Key(K::Three);
        assert(!G.Boarding() && G.Menu==Desk::Ticket && B.Page==7);
        Key(K::BackSpace);
        M.Car->At={38555.+601.,38717.};
        Key(K::None); assert(!G.Boarding());
        M.Car->At.X=38555.;
        M.Steady=false;
        Key(K::E); assert(G.Menu==Desk::Closed);
        for (int I=5;I<55*Hz-1;++I) Key(K::None);
        assert(G.Boarding() && !G.Missed);
        M.Steady=true;
        if (Ticket!=3)
        {
            Key(K::None);
            assert(G.Missed && !G.Boarding());
            Reload();
            Key(K::I); Key(K::Three);
            assert(B.Page==7 && M.Chapters.Open);
            Key(K::I);
        }
        else G.Travel=54.; // одна секунда на посадку, выбор дольше секунды
        Key(K::E);
        assert(G.Menu==Desk::Ticket);
        for (int I=0;I<2*Hz;++I) Key(K::None);
        assert(G.Missed==(Ticket!=3));
        Key(K::Three);
        if (Ticket!=3) {assert(B.Page==7); Key(Ticket==1 ? K::One:K::Two);}
        assert(B.Page==8 && int(B.Choice[7])==Ticket);
        Reload();
        assert(std::string_view(M.ChapterPoint())=="полиция");
        M.Stage=false;
        Key(K::E);
        assert(!G.Scene.Open && B.Page==8 && G.NoStage);
        M.Stage=true;
        Key(K::E);
        assert(G.Scene.Open && !G.NoStage && G.Scene.Lie==Lie && G.Scene.Late==(Ticket==2));
        Key(K::BackSpace);
        assert(!G.Scene.Open);
        Key(K::E); M.Pursuit.Stars=1; Key(K::E); M.Pursuit.Stars=0;
        assert(!G.Scene.Open);
        Key(K::E); G.Scene.T=10.-1./Hz; M.Camera=false; Key(K::None);
        assert(!G.Scene.Open && !G.Handoff && B.Page==8);
        M.Camera=true; Key(K::E);
        for (int I=0;I<3*Hz;++I) Key(K::None);
        assert(G.Scene.Window());
        Key(K::E); assert(G.Scene.Hit && M.Replies==1);
        Reload();
        Key(K::R);
        assert(G.Scene.Open && !G.Scene.Hit && M.GatePlays==1);
        for (int I=2;I<=10*Hz;++I)
        {
            Key(I==Hz || (Answer && I==3*Hz) || I==5*Hz ? K::E:K::None);
            assert(G.Scene.Open==(I<10*Hz));
        }
        assert(G.Handoff==(Answer ? 3:2) && M.Replies==(Answer ? 2:1));
        Reload();
        M.ActorReady=false;
        Key(K::Tab);
        assert(B.Page==8 && M.Story.Lead==Hero::Tsarev && G.Handoff);
        M.ActorReady=true;
        Key(K::Tab);
        assert(B.Page==9 && B.Extra(8)==Answer && !G.Handoff && M.Story.Lead==Hero::Utyug);
        Reload();
        assert(std::string_view(M.ChapterPoint())=="продукты");
        Key(K::E);
        assert(M.Cafe.Return && M.Cafe.Open && M.Cafe.Paid==B.LotPaid());
        Key(K::BackSpace);
        assert(B.Record(1,true) && B.Record(1,true));
        const bool Show=Answer && (Ticket==3 || Pay==3);
        assert(bool(B.OptionsNow().C)==Show);
        if (Show)
        {
            assert(B.Record(3,true));
            assert(std::string_view(B.Recall()).find("микрофона")!=std::string_view::npos);
        }
    }
    PosadkaGate::Visit G;
    PosadkaDitch::Search D;
    PosadkaFreight::Trip F;
    PosadkaCafe::Trip C;
    PosadkaChapters::Reading R;
    for (auto Bad:{"G1/","G1/0/P35C1/11111111.","G1/4/P35C1/11111111.","G1/3/P35C1/1111111.",
                   "G1/1/P35C1/11111111.","G1/2/P35C1/111111111.","G1/2/G1/2/P35C1/11111111."})
        assert(!G.Load(Bad,R,D,F,C) && R.Page==0 && !G.Handoff && !G.Missed);
    std::printf("GateMode OK: %d runs, settlement, bus, double tap, actor failure, role, reload, 7 invalid saves\n",Runs);
}
