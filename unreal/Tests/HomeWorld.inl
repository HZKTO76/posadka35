// №34. Реализация сцены из PosadkaStarletWorld.cpp на заглушках UE.
namespace HomeWorld
{
namespace H=PosadkaHome;
static unsigned long long Run(int Plan,int Hz,bool Assist)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=HomeReview::Start();
    const bool Ticking=M.Car->Ticking=!Assist;
    N.Home.Help=Assist;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==3 && Lights.Num()==4);
    assert(Lights[0]->Shadows && Lights[2]->Shadows && !Lights[1]->Shadows && !Lights[3]->Shadows);
    int Frames=0,Peak=0;
    unsigned long long Seen=0;
    while (!N.Home.Confirm())
    {
        assert(Frames<28*Hz);
        Seen|=Verify(M);
        assert(M.StarletParts==Parts && M.StarletLights==Lights && M.StarletEye==Eye);
        assert(M.StarletFriend->Visible && M.StarletPatient->Visible);
        for (const auto* P:Parts) assert(P->Alive && P->Registered && P->Visible);
        assert(Parts[1]->Location.Y==-10. && Parts[2]->Location.Y==10.);
        if (Lights[2]->Power>700.f) ++Peak;
        const int Last=M.StarletCut,Cuts=M.User.Cuts;
        if (Assist && Frames==10*Hz)
        {
            N.Home.Step(1./Hz,0,true);
            assert(N.Home.Now==H::Phase::Miss);
        }
        else if (Assist && Frames==10*Hz+1) N.Home.Step(1./Hz,0,true);
        else HomeReview::Next(N,Plan,(Frames-(Assist && Frames>10*Hz ? Hz/2+1:0))*(120/Hz),Hz);
        N.Clock=N.Home.Clock;N.T=N.Home.T;
        ++Frames;
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Last!=M.StarletCut));
    }
    assert(Peak>Hz && N.Home.Choice==Plan);
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,Assist,Frames,M.User.Cuts,Peak,Seen);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.HomeStops==1);
    Restored(M,Ticking);
    return Seen;
}
}
static int HomeCases()
{
    Failures(false,false,false,false,true);
    std::puts("hz,choice,retry,frames,cuts,door_light,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) for (bool Retry:{false,true}) Seen|=HomeWorld::Run(Plan,Hz,Retry);
        assert(Seen==0x1fffu);
    }
    return 0;
}
