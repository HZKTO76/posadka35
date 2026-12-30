// №33. Те же камера, роли, сетки и локальный свет, что в PosadkaStarletWorld.cpp.
namespace CheckoutWorld
{
namespace X=PosadkaCheckout;
static unsigned long long Run(int Hz,bool Retry)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    const auto B=CheckoutReview::Book();
    N=CheckoutReview::Start();
    M.Car->Ticking=true;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==4+X::Masks::Count && Lights.Num()==6);
    assert(Lights[1]->Shadows && Lights[4]->Shadows);
    int Frames=0,Miss=0,Impact=0,Flash=0;
    unsigned long long Seen=0;
    const auto& V=N.Escape;
    while (V.Local())
    {
        assert(Frames<25*Hz);
        Seen|=Verify(M);
        assert(M.StarletParts==Parts && M.StarletLights==Lights && M.StarletEye==Eye);
        assert(M.StarletFriend->Visible && M.StarletPatient->Visible);
        for (const auto* P:Parts) assert(P->Alive && P->Registered);
        assert(Parts[3]->Visible==(V.Now<X::Phase::Clear));
        assert(Parts[2]->Location.Z==X::Set::Lift*(1.-V.Closed()));
        for (int I=4;I<Parts.Num();++I) assert(Parts[I]->Visible==(V.Closed()<1.));
        if (V.Closed()==1.) assert(Lights[4]->Power==0.);
        if (Lights[4]->Power>3000.) ++Flash;
        const int Last=M.StarletCut,Cuts=M.User.Cuts;
        if (!Retry) CheckoutReview::Next(N,B,Frames*(120/Hz),Hz);
        else
        {
            bool Act=false;
            if (V.Now==X::Phase::Shutter) Act=Impact ? V.Lit():V.T>.75;
            if (V.Now==X::Phase::Impact && V.T>1.37) {++Impact;Act=true;}
            if (V.Now==X::Phase::Signal) Act=Miss && V.Lit();
            if (V.Now==X::Phase::Miss && V.T>.5) {++Miss;Act=true;}
            N.Escape.Advance(1./Hz,B,V.CanChoose() && V.T>1. ? 2:0,Act);
            N.T=V.T;N.Clock=V.Clock;
        }
        ++Frames;
        if (!V.Local()) break;
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Last!=M.StarletCut));
    }
    assert(Flash>Hz && V.Now==X::Phase::Drive && V.Choice==(Retry ? 2:3));
    assert(Miss==int(Retry) && Impact==int(Retry));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%03llx\n",Hz,V.Choice,Frames,M.User.Cuts,Flash,Impact,Miss,Seen);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.CheckoutStops==1);
    Restored(M,true);
    return Seen;
}
}
static int CheckoutCases()
{
    Failures(false,false,false,true);
    std::puts("hz,choice,frames,cuts,lit_courtyard,impact,miss,shots_hex");
    for (int Hz:{30,60,120})
        for (bool Retry:{false,true})
            assert(CheckoutWorld::Run(Hz,Retry)==(Retry ? 0x1ffu:0x1bbu));
    return 0;
}
