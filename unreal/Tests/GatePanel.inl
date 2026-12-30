void GateChecks(int Width,int Height)
{
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (bool Lie:{true,false}) for (bool Late:{true,false})
    for (bool Hit:{true,false})
    {
        APosadkaMode M;
        auto& G=M.Gate;
        auto& B=M.Chapters.Book;
        auto Draw=[&](bool Pop)
        {
            APosadkaHud H{Screen,{},{},true};
            if (Pop) H.DrawGate(M,Screen.w,Screen.h);
            else H.GateDirection(M,145.f);
            ++Runs;
            return H;
        };
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Range=12.;
        for (int N:{1,1,1,1,Lie ? 2:3,Lie ? 2:3}) assert(B.Record(N,true));
        assert(Draw(false).find("ведомость"));
        for (auto Desk:{PosadkaGate::Desk::Pay,PosadkaGate::Desk::Disputed,PosadkaGate::Desk::Check})
        {
            G.Menu=Desk;
            assert(Draw(true).find(Desk==PosadkaGate::Desk::Check ? "Стадион":"наличные"));
        }
        assert(B.Record(1,true));
        G.Menu=PosadkaGate::Desk::Ticket;
        G.Missed=Late;
        G.Travel=Late ? 55.:35.;
        G.Bay=5.;
        assert(Draw(false).find("АВТОСТАНЦИЯ"));
        assert(bool(Draw(true).find("Сесть"))==!Late);
        assert(B.Record(Late ? 2:3,true));
        G={};
        G.Scene={true,Late,Lie,false,0.};
        for (int I=0;I<Hz*10;++I)
        {
            const auto H=Draw(true);
            assert(bool(H.find("Ответить"))==G.Scene.Window());
            G.Scene.Advance(1./Hz,Hit && I==Hz*3);
        }
        G={};G.Handoff=Hit ? 3:2;
        assert(Draw(false).find("Утюгу"));
    }
    std::printf("Gate HUD %dx%d %d checks\n",Width,Height,Runs);
}
