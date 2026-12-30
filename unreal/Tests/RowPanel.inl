void RowChecks(int W,int H)
{
    const float Unit=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Unit,H/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Hit:{false,true}) for (bool Call:{false,true})
    {
        APosadkaMode M;
        auto& V=M.RowScene;
        auto& B=M.Chapters.Book;
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,1}) assert(B.Record(N,true));
        if (Call) assert(B.Record(3,true));
        auto Draw=[&]()
        {
            APosadkaHud Hud{Screen,{},{},V.Live()};
            if (V.Open()) Hud.DrawRow(M,Screen.w,Screen.h);
            else Hud.RowDirection(M,145.f);
            ++Runs;
            return Hud;
        };
        assert(Draw().find("ДК"));
        V.Now=PosadkaRow::Part::Menu;
        assert(Draw().find("3     "));
        V.Start(Call,Pick,false,Hit);
        for (int I=0;I<(Call ? 10:12)*Hz;++I)
        {
            if (Call) V.Connect(1./Hz,I==6*Hz && Hit);
            else V.Scene.Advance(1./Hz,I==6*Hz && Hit);
            const auto Hud=Draw();
            if (!Call && V.Scene.Window()) assert(Hud.find("E    "));
            if (Call && Pick==3 && V.Scene.Hit) assert(Hud.find("Голос сохранён"));
        }
        V.Now=PosadkaRow::Part::Review;
        assert(Draw().find("Принять"));
    }
    std::printf("Row HUD %dx%d %d checks\n",W,H,Runs);
}
