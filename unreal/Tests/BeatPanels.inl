void BeatPanels(int W,int H)
{
    const float Unit=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Unit,H/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Mix:{0,1,2,3})
    {
        APosadkaMode M;
        auto& V=M.BeatRide;
        auto& B=M.Chapters.Book;
        const auto Draw=[&]()
        {
            APosadkaHud Hud{Screen,{},{},false};
            Hud.BeatDirection(M,145.f);
            ++Runs;
            return Hud;
        };
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,Mix==0 ? 2:1,Mix==2 ? 3:Mix==3 ? 2:1,1,1,1,1}) assert(B.Record(N,true));
        // Проверку доступности записи с зала выполняет BeatMode с полным маршрутом.
        assert(Draw().find("Утюгу"));
        M.Steady=false;
        M.Walker=true;
        assert(Draw().find("для смены"));
        M.Steady=true;
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Walker=true;
        assert(Draw().find("Сядь"));
        M.Walker=false;
        assert(Draw().find("Карта") && !Draw().find("0 м"));
        V.From=5.;
        assert(Draw().find("Включить"));
        V.Taken=true;
        V.To=500.;
        M.ChapterWarning=TEXT("Журнал изменился");
        assert(Draw().find("Журнал"));
        for (V.Line=0;V.Line<3;++V.Line)
        for (bool Reply:{false,true})
        for (int I=0;I<52*Hz/10;++I)
        {
            V.T=double(I)/Hz;
            V.Hit=Reply && V.T>=3.;
            const auto Hud=Draw();
            assert(bool(Hud.find("Подхватить строку"))==V.Window());
            assert(bool(Hud.find("отбивает"))==V.Hit);
        }
        V.Interrupt();
        V.To=1.;
        assert(Draw().find("восток"));
        V.Parked=true;
        assert(Draw().find("дежурного"));
    }
    std::printf("Beat HUD %dx%d %d checks\n",W,H,Runs);
}
