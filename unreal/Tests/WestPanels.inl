void WestPanels(int W,int H)
{
    using PosadkaWest::Stage;
    const float Scale=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Scale,H/Scale};
    int Runs=0;
    for (int Hz:{30,60,120}) for (bool Song:{false,true}) for (int Pick:{1,2,3})
    {
        if (!Song && Pick==3) continue;
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        auto& V=M.WestRun;
        auto& Park=M.WardRun;
        const auto Draw=[&]()
        {
            APosadkaHud Hud{Screen,{},{},false};
            Hud.WestDirection(M,V.Active() ? 22.f:145.f);
            if (B.Page==22)
            {
                assert(Hud.find("НА ЗАПАД") && bool(Hud.find("Backspace"))==V.Active());
                assert(M.ChapterWarning.empty() || Hud.find(M.ChapterWarning));
            }
            else assert(Hud.labels.empty() && Hud.boxes.empty());
            ++Runs;
            return Hud;
        };
        while (B.Page<18) assert(B.Record(1,true));
        assert(B.Record(Song ? 2:1,true) && B.Record(1,true) && B.Record(1,true));
        Draw();
        assert(B.Record(Pick==2 ? 2:1,true));
        assert(Draw().find("Передай руль"));
        M.Story.Lead=Hero::Utyug;
        M.Variant=1;assert(Draw().find("Нужна Читырка"));M.Variant=PosadkaLineup::Torp;
        Park.Distance=88.;
        assert(Draw().find("88 м"));
        M.Walker=true;assert(Draw().find("Вернись"));M.Walker=false;
        Park.Distance=2.;Park.Ahead=-1.2;Park.Right=.7;Park.Heading=.2;
        assert(Draw().find("Вперёд 1.2 м") && Draw().find("левее 0.7 м"));
        Park.Parked=true;assert(Draw().find("Выйди"));
        M.Walker=true;
        assert(Draw().find("К дверям"));
        V.Near=true;V.Handle=1.7;
        assert(Draw().find("Освободи") && Draw().find("1.7 м"));
        V.Ready=true;assert(Draw().find("лицом к Царёву"));
        V.InPlace=true;assert(Draw().find("Погрузить"));
        if (Song) M.ChapterWarning="Журнал изменился. Дальше без записи.";
        M.WestNote.Pick=Pick;
        assert(Draw().find("Продолжить с остановки") && Draw().find("Сбросить ответ"));
        M.WestNote={};
        V.Begin(!B.First(21),Song,3000.);
        for (int I=0;I<=7*Hz;++I)
        {
            V.Time=double(I)/Hz;
            const auto Hud=Draw();
            assert(Hud.boxes.size()==4);
            assert(bool(Hud.find("Закрепить"))==(V.CanSecure() && !V.Strapped));
            assert(bool(Hud.find("вылетел"))==(!V.Strapped && 10*I>=42*Hz));
            if (I==3*Hz && Pick!=2) V.PressBelt();
        }
        V.Now=Stage::Roadway;V.At=1000.;V.Speed=15.;
        assert(Draw().find("54 км/ч") && Draw().find("380 м до остановки") && Draw().find("2000 м до мотеля"));
        V.Next=60.;V.Signal=-1;
        assert(Draw().find("Влево") && Draw().find("25 км/ч"));
        V.Signal=1;assert(Draw().find("Вправо"));
        V.Next=30.;V.Lane=.31;assert(Draw().find("Держи D"));
        V.Signal=-1;V.Lane=-.31;assert(Draw().find("Держи A"));
        V.Shake=.5;assert(Draw().find("тряхнуло"));V.Shake=0.;
        V.Signal=0;V.Next=100.1;assert(Draw().find("со 100 м"));
        V.Next=100.;assert(Draw().find("Сирена или"));
        V.Next=0.;assert(Draw().find("Сирена или"));
        if (Song)
        {
            V.Honk();assert(Draw().find("Держи сирену"));
            V.Honk();assert(Draw().find("уже слышали"));
        }
        V.Halt();
        for (int I=0;I<=3*Hz;++I)
        {
            V.Time=double(I)/Hz;
            const auto Hud=Draw();
            assert(bool(Hud.find(PosadkaWest::Line(0,false)))==!V.NeedHelp());
            assert(bool(Hud.find(B.OptionsNow().A))==V.NeedHelp());
            assert(bool(Hud.find(B.OptionsNow().B))==V.NeedHelp());
            assert(bool(Hud.find("Начать припев"))==(V.NeedHelp() && Song));
        }
        assert(V.Answer(Pick));
        for (int I=0;I<4*Hz;++I)
        {
            V.Time=double(I)/Hz;
            const auto Hud=Draw();
            assert(bool(Hud.find(PosadkaWest::Line(Pick,false)))==(V.Time<1.95));
            assert(bool(Hud.find(PosadkaWest::Line(Pick,true)))==(V.Time>=2.12));
        }
        V.Jolts=Pick;
        V.Halt();
        const auto End=Draw();
        assert(End.find("Принять исход") && End.find(V.Loud ? "слышали":"Тихо"));
        assert(End.find(V.Strapped ? "цел":"разбит") && End.find("Ударов в пути    "+std::to_string(Pick)));
        assert(B.Record(Pick,true));Draw();
    }
    std::printf("West HUD %dx%d %d checks\n",W,H,Runs);
}
