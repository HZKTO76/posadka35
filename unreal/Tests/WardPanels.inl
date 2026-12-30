void WardPanels(int W,int H)
{
    using PosadkaWard::PullOver;
    const float Unit=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Unit,H/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (bool Echo:{false,true}) for (int Grip:{0,1,2,3})
    {
        APosadkaMode M;
        auto& V=M.WardRun;
        auto& B=M.Chapters.Book;
        const auto Draw=[&]()
        {
            APosadkaHud Hud{Screen,{},{},false};
            Hud.WardDirection(M,176.f);
            ++Runs;
            if (B.Page==21)
            {
                assert(Hud.find("ПАЛАТА С ВИДОМ"));
                assert(M.ChapterWarning.empty() || Hud.find(M.ChapterWarning));
            }
            else assert(Hud.labels.empty() && Hud.boxes.empty());
            return Hud;
        };
        const auto Road=[&](double X,double Y,double Angle)
        {
            const double C=std::cos(PullOver.Yaw),S=std::sin(PullOver.Yaw);
            V.Road(PullOver.X+C*X-S*Y,PullOver.Y+S*X+C*Y,std::cos(PullOver.Yaw+Angle),
                std::sin(PullOver.Yaw+Angle),-.253);
            return Draw();
        };
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,1,3,1,1,1,1,1,1}) assert(B.Record(N,true));
        Draw();
        assert(B.Record(Grip%3+1,true));
        assert(Draw().find("Утюгу"));
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Variant=0;
        assert(Draw().find("Нужна Читырка"));
        M.Variant=PosadkaLineup::Torp;
        assert(Road(-350.,0.,0.).find(B.Recall()));
        M.Walker=true;
        assert(Draw().find("Вернись"));
        M.Walker=false;
        assert(Road(-1.2,-.5,0.).find("Вперёд 1.2 м") && Draw().find("правее 0.5 м"));
        assert(Road(1.2,.5,0.).find("Назад 1.2 м") && Draw().find("левее 0.5 м"));
        assert(Road(0.,0.,.15).find("Нос машины левее") && Road(0.,0.,-.15).find("Нос машины правее"));
        assert(Road(0.,0.,3.).find("Развернись"));
        assert(Road(0.,0.,0.).find("Выйди"));
        M.Walker=true;
        assert(Draw().find("Освободи"));
        V.Ready=true;
        assert(Draw().find("землю"));
        for (int Sign:{-1,1})
        {
            V.Foot(-262.224118,-769.970922+Sign*.5,PullOver.Yaw,true,true);
            assert(Draw().find(Sign>0 ? "Левее":"Правее"));
        }
        V.Foot(-262.224118,-769.970922,PullOver.Yaw,true,true);
        assert(Draw().find("Помочь"));
        M.ChapterWarning="Журнал изменился";
        V.Begin();
        const double Grab=Grip==3 ? 4.38:3.62;
        bool Sent=false,Held=false;
        for (int I=0;I<7*Hz;++I)
        {
            const auto Hud=Draw();
            assert(Hud.find("Backspace") && Hud.find("Повтор"));
            assert(bool(Hud.find("Ответить на двойной стук"))==(!V.Knock && V.CanKnock()));
            assert(bool(Hud.find("Лови раму"))==(!V.Braced && V.CanGrab()));
            assert(bool(Hud.find("Держи E"))==(V.Braced && V.T<4.8-1.e-6));
            assert(bool(Hud.find("Ты вторую строчку забыл."))==V.Between(V.T,1.9,3.2));
            if (V.T<4.8-1.e-6)
            {
                assert(Hud.boxes.size()==6);
                assert(std::abs(Hud.boxes[3].bounds.w-(V.LastGrip()-3.45)*88.)<1.e-4);
            }
            else assert(Hud.boxes.size()==1);
            if (V.Between(V.T,5.8,6.96))
                assert(Hud.find(V.Caught ? "Ты сам её допоёшь.":"Нормально. Вези его!"));
            // Пропуск, ранний отпуск, полный захват, поздний захват только после ответа.
            const bool Knock=Echo && !Sent && V.T>=1.6;
            const bool Hold=Grip && V.T>=Grab && (Grip!=1 || V.T<4.);
            V.Advance(1./Hz,Knock || (Hold && !Held),Hold);
            Sent|=Knock;
            Held=Hold;
        }
        assert(V.Review() && V.Knock==Echo && V.Caught==(Grip==2 || (Grip==3 && Echo)));
        assert(Draw().find("Сохранить") && Draw().find(V.Caught ? "удержал раму":"повредил кисть"));
        assert(B.Record(V.Caught ? 1:2,true));
        Draw();
    }
    std::printf("Ward HUD %dx%d %d checks\n",W,H,Runs);
}
