void SmokePanels(int W,int H)
{
    using PosadkaSmoke::Step;
    using PosadkaSmoke::PullIn;
    const float Unit=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Unit,H/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Duet:{1,2}) for (int Pick:{1,2,3})
    {
        APosadkaMode M;
        auto& V=M.AshYard;
        auto& B=M.Chapters.Book;
        const auto Draw=[&]()
        {
            APosadkaHud Hud{Screen,{},{},false};
            Hud.AshDirection(M,176.f);
            ++Runs;
            if (PosadkaSmoke::Page(B.Page))
            {
                assert(Hud.find(B.Page==19 ? "СВЕТ В НАШИХ ОКНАХ":"ПЕПЕЛ НА РУКАВАХ"));
                assert(M.ChapterWarning.empty() || Hud.find(M.ChapterWarning));
            }
            else assert(Hud.labels.empty() && Hud.boxes.empty());
            return Hud;
        };
        const auto Road=[&](double X,double Y,double Angle)
        {
            const double C=std::cos(PullIn.Yaw),S=std::sin(PullIn.Yaw);
            V.Road(PullIn.X+C*X-S*Y,PullIn.Y+S*X+C*Y,std::cos(PullIn.Yaw+Angle),std::sin(PullIn.Yaw+Angle),.11);
            return Draw();
        };
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,1,3,1,1,1,1}) assert(B.Record(N,true));
        Draw();
        assert(B.Record(Duet,true));
        assert(Draw().find("Утюгу"));
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Variant=0;
        assert(Draw().find("Нужна Читырка"));
        M.Variant=PosadkaLineup::Torp;
        assert(Road(-510.,0.,0.).find("переезд"));
        assert(Road(-2.,-.9,0.).find("вперёд 2.0 м") && Draw().find("правее 0.9 м"));
        assert(Road(2.,.9,0.).find("назад 2.0 м") && Draw().find("левее 0.9 м"));
        assert(Road(0.,0.,.3).find("Нос машины левее"));
        assert(Road(0.,0.,-.3).find("Нос машины правее"));
        assert(Road(0.,0.,3.).find("Развернись"));
        assert(Road(0.,0.,0.).find("проход"));
        V.Ready=true;
        assert(Draw().find("телефон"));
        M.ChapterWarning="Журнал изменился";
        V.Start(Step::Call);
        const auto Choices=B.OptionsNow();
        const auto Phone=Draw();
        assert(Phone.find("Backspace") && bool(Phone.find("3    "))==B.HasCrewNumber());
        for (int I=1;I<=Choices.Count();++I) assert(Phone.find(Choices.Label(I)));
        if (Pick>Choices.Count()) continue;
        V.Pick=Pick;
        V.Start(Step::Reply);
        for (int I=0;I<5*Hz;++I)
        {
            V.T=double(I)/Hz;
            auto Hud=Draw();
            assert(Hud.find(V.Line()) && Hud.find("Backspace") && Hud.find("Повторить"));
        }
        V.Start(Step::Review);
        assert(Draw().find("Подтвердить") && B.Record(Pick,true));
        V.Cancel();
        assert(Draw().find("Выйди"));
        M.Walker=true;
        V.Walk(PullIn,216.234008,557.182241,.195392,true,true);
        assert(Draw().find("Забрать сумку"));
        V.Start(Step::Bag);
        assert(Draw().find("Забираешь"));
        V.Bag=Duet==2;
        V.Start(Step::Street);
        V.Walk(PullIn,216.622309,550.327190,-1.375405,true,true);
        assert(Draw().find("засов"));
        V.Start(Step::Listen);
        assert(Draw().find("Отпусти E"));
        V.T=.45;
        assert(Draw().find("заново"));
        V.Start(Step::Hold);
        int Hits=0;
        for (int I=0;I<2*Hz;++I)
        {
            V.T=double(I)/Hz;
            const auto Hud=Draw();
            const bool Release=Hud.find("Сейчас!");
            assert(Release==V.Window(Pick==2));
            assert(Hud.boxes.size()==4 && Hud.boxes[3].bounds.overlaps(Hud.boxes[1].bounds));
            if (Release) ++Hits;
        }
        assert(Hits==(Pick==2 ? Hz:6*Hz/10));
        V.Start(Step::Miss);
        assert(Draw().find("Ещё раз") && Draw().find("Позвать на помощь"));
        V.Start(Step::Swing);
        assert(Draw().find("открытия"));
        V.Start(Step::Street);
        V.Outcome=V.Bag ? 2:3;
        assert(Draw().find("Провести"));
        if (!V.Bag)
        {
            V.Walk(PullIn,216.234008,557.182241,.195392,true,true);
            assert(!Draw().find("Забрать сумку"));
        }
        V.Start(Step::Lead);
        assert(!Draw().find("Позвать, если отстала"));
        V.T=1.2;
        assert(Draw().find("Позвать, если отстала"));
        const auto Exit=PosadkaSmoke::Outside;
        V.Walk(PullIn,Exit.X,Exit.Y,Exit.Yaw,true,true);
        assert(Draw().find("Вернись поближе"));
        V.Along=V.Length-1.;
        V.Walk(PullIn,Exit.X,Exit.Y,Exit.Yaw,true,true);
        assert(Draw().find("Подожди"));
        V.Start(Step::Clear);
        assert(Draw().find("в безопасности"));
        V.Safe=true;
        V.Start(Step::Street);
        if (!V.Bag) assert(Draw().find("багажник"));
        V.Bag=true;
        V.Start(Step::Ward);
        for (int I=0;I<3*Hz;++I)
        {
            V.T=double(I)/Hz;
            assert(Draw().find(V.Line()));
        }
        V.Start(Step::Finish);
        assert(Draw().find("Принять") && B.Record(V.Outcome,true));
        Draw();
    }
    std::printf("Smoke HUD %dx%d %d checks\n",W,H,Runs);
}
