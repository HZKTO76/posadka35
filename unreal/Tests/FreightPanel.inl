void FreightChecks(int Width,int Height)
{
    using State=PosadkaVerse::Recording::State;
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    APosadkaMode M;
    auto& F=M.Freight;
    auto& B=M.Chapters.Book;
    auto& V=M.Verse;
    int Count=0;
    auto Draw=[&]()
    {
        APosadkaHud H{Screen,{},{},true};
        if (F.Offer || V.Now!=State::Idle) H.DrawFreight(M,Screen.w,Screen.h);
        else H.FreightDirection(M,145.f,Screen.w,Screen.h);
        ++Count;
        return H;
    };
    for (int I=0;I<3;++I) assert(B.Record(1,true));
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    M.Range=45.;
    F.Offer=true;
    assert(Draw().find("стадион"));
    for (int Pick:{1,2})
    {
        F.Begin(Pick);
        for (bool Loose:{true,false})
        {
            F.Crate.Loose=Loose;
            for (double At:{0.,5.,10.,17.})
            {
                F.Talk=At;
                const auto H=Draw();
                assert(H.find("Сдвиг груза") && bool(H.find("Затянуть"))==Loose);
            }
        }
    }
    F={};
    assert(B.Record(2,true));
    V.Now=State::Choose;
    assert(Draw().find("про завод"));
    for (int Hz:{30,60,120}) for (int Mask=0;Mask<=3;++Mask) for (bool Honest:{false,true})
    {
        V.Start(Honest,true,true);
        for (int I=0;I<Hz*8;++I)
        {
            const auto H=Draw();
            assert(H.find("Повтор") && H.find("Выход"));
            assert(bool(H.find("Вступить"))==(V.Window()==1));
            assert(bool(H.find("Закончить"))==(V.Window()==2));
            if (*V.Line()) assert(H.find(V.Line()));
            V.Advance(1./Hz,(Mask&V.Window())!=0);
        }
        V.Now=State::Review;
        assert(bool(Draw().find("Отправить запись"))==(Mask==3));
    }
    std::printf("Freight HUD %dx%d %d checks\n",Width,Height,Count);
}
