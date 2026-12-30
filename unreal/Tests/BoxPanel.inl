void BoxChecks(int Width,int Height)
{
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    int Runs=0;
    for (bool Tape:{false,true}) for (bool Paid:{false,true}) for (int Hz:{30,60,120})
    {
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        auto Draw=[&](bool Menu)
        {
            APosadkaHud H{Screen,{},{},false};
            if (Menu) H.DrawBoxMenu(M,Screen.w,Screen.h);
            else H.BoxDirection(M,145.f);
            ++Runs;
            return H;
        };
        for (int I:{1,Paid ? 2:1,1,1,3,3,Tape ? 3:1,3,3,1}) assert(B.Record(I,true));
        auto& C=M.BoxRun;
        for (auto Phase:{PosadkaBox::Phase::Approach,PosadkaBox::Phase::Drive,PosadkaBox::Phase::Finish,
             PosadkaBox::Phase::Miss,PosadkaBox::Phase::Scrape})
        {
            C.Now=Phase;
            for (double S:{0.,6.,13.,24.})
            {
                C.Here.S=S;
                const auto Road=Draw(false);
                assert(Road.find("ПАЛЬЦА"));
            }
        }
        assert(B.Record(2,true));
        assert(Draw(false).find(Paid ? "3 000":"таблетки"));
        assert(Draw(true).find("прокат"));
        for (int Mask:{0,5,7})
        {
            auto& Set=M.CheckSet;
            Set.Start(Tape);
            for (int I=0;I<Hz*10;++I)
            {
                auto H=Draw(true);
                assert(bool(H.find("Сейчас"))==bool(Set.Window()));
                Set.Advance(1./Hz,(Set.Window()&Mask)!=0);
            }
            assert(Draw(true).find(Mask==7 ? "Забрать":"покупкам"));
        }
    }
    std::printf("Box HUD %dx%d %d checks\n",Width,Height,Runs);
}
