void RiverPanels(int W,int H)
{
    using PosadkaRiver::Beat;
    const float Unit=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Unit,H/Unit};
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Phone:{1,2,3}) for (int Way:{1,2,3}) for (int Signal:{1,2})
    {
        APosadkaMode M;
        auto& V=M.River;
        auto& B=M.Chapters.Book;
        const auto Draw=[&]()
        {
            APosadkaHud Hud{Screen,{},{},false};
            if (V.Open()) Hud.DrawRiver(M,Screen.w,Screen.h);
            else Hud.RiverDirection(M,145.f);
            ++Runs;
            assert(Hud.labels.size()>=3);
            return Hud;
        };
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,1,3,Phone}) assert(B.Record(N,true));
        assert(!Draw().find("-1 м"));
        const auto Stop=[&](double Ahead,double Side,int Sign=1)
        {
            const auto& Site=PosadkaRiver::Bus;
            const double C=std::cos(Site.Yaw),S=std::sin(Site.Yaw);
            V.Road(Site.X+Ahead*C-Side*S,Site.Y+Ahead*S+Side*C,Sign*C,Sign*S);
            return Draw();
        };
        V.Ready=true;
        assert(Stop(-10.,0.,-1).find("Развернись") && !V.Stopped);
        assert(Stop(-10.,3.2).find("левее") && !V.Stopped);
        assert(Stop(-10.,-3.2).find("правее") && !V.Stopped);
        assert(Stop(-17.,0.).find("Подъедь") && !V.Stopped);
        assert(Stop(-6.,0.).find("за автобусом") && !V.Stopped);
        M.Steady=false;
        assert(Stop(-10.,0.).find("Останови") && V.Stopped && !Draw().find("БПАН"));
        M.Steady=true;
        assert(Draw().find("БПАН"));
        V.Start(Way==1 ? Beat::Battery:Way==2 ? Beat::Bypass:Beat::Call);
        for (int I=0;I<=2*Hz;++I)
        {
            V.T=double(I)/Hz;
            Draw();
            if (Way==1)
            {
                V.WasDown=true;
                if (V.T>=1.1 && V.T<1.85) assert(Draw().find("Отпусти"));
                else Draw();
                V.WasDown=false;
            }
        }
        V.Finish(Way);
        assert(Draw().find("Принять") && B.Record(Way,true));
        V.Start(Beat::Street); V.EndM=0.;
        M.Story.Lead=Hero::Utyug;
        assert(Draw().find("Царёву"));
        M.Story.Lead=Hero::Tsarev;
        assert(Draw().find("Выйди"));
        M.Walker=true;V.NearDoor=true;
        assert(Draw().find("Открыть"));
        V.Start(Beat::Locker);
        for (int I=0;I<5*Hz;++I)
        {
            V.T=double(I)/Hz;
            if (Signal==2 && (I==3*Hz || I==3*Hz+Hz/4)) V.Knock(V.T);
            const auto Hud=Draw();
            if (I==3*Hz) assert(bool(Hud.find("Витя"))==(Phone!=2));
        }
        V.Finish(Signal);
        assert(Draw().find("сумку") && B.Record(Signal,true));
        V.Start(Beat::Street);V.AtRamp=true;
        assert(Draw().find("Помочь") && Draw().find("Слева"));
        V.Start(Beat::Ramp);
        for (int I=0;I<4*Hz;++I)
        {
            V.T=double(I)/Hz;
            const auto Hud=Draw();
            assert(bool(Hud.find("Подхватить"))==V.Inside(V.T,1.,1.+V.Span(B)));
        }
        for (int Answer:{1,2})
        {
            V.Finish(Answer);
            assert(Draw().find("Утюга"));
        }
    }
    std::printf("River HUD %dx%d %d checks\n",W,H,Runs);
}
