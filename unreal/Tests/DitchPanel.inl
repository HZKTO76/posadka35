void DitchChecks(int Width,int Height)
{
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (bool Called:{false,true})
    {
        APosadkaMode M;
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        for (int I:{1,1,1,2,3}) assert(M.Chapters.Book.Record(I,true));
        auto& S=M.Ditch;
        auto Draw=[&]()
        {
            APosadkaHud H{Screen,{},{},true};
            H.DitchDirection(M,145.f);
            ++Runs;
            return H;
        };
        assert(Draw().find("ДК"));
        S.Ear.MoveCar=true;
        assert(Draw().find("Отгони"));
        M.Walker=true;
        S.Ear.StepBack=true;
        assert(Draw().find("за руль"));
        S.Ear.MoveCar=false;
        assert(Draw().find("Отойди"));
        M.Walker=false;
        S.Ear={10.,-.8,8.,false,true};
        assert(Draw().find("Слева") && Draw().find("Вызвать"));
        M.ChapterWarning="Журнал изменился";
        S.Called=Called;
        S.Ear={1.43,.35,.15,true,true};
        M.Walker=true;
        assert(Draw().find("Зажми"));
        S.Pull=true;
        for (int I=0;I<4*Hz;++I)
        {
            auto H=Draw();
            assert(bool(H.find("Сейчас"))==(!S.Released && S.Window()));
            S.Step(1./Hz,I<2*Hz);
        }
        assert(S.Freed && Draw().find(Called ? "врачей":"свидетеля"));
    }
    std::printf("Ditch HUD %dx%d %d checks\n",Width,Height,Runs);
}
