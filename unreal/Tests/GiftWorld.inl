namespace GiftWorld
{
namespace X=PosadkaGift;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<22;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=GiftReview::Start(1);
        if (Fail==1) M.Motel.Gift={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Phone;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==7) M.Parked.Overturned=true;
        if (Fail==8) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<=8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Gift={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::Phone]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[7]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::Shadow]->Alive=false;
            if (Fail==21) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.GiftStops==1 && !M.HaltStops && !M.StudioStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Utyug;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    auto& N=M.Motel;
    N=GiftReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Listen=0,Door=0,Respond=0,Accepted=0,Recorded=0;
    const bool Got=GiftReview::Hit(Plan);
    const int Pick=GiftReview::Choice(Plan);
    const auto Initial=Parts[X::Phone]->Location;
    const int Frames=GiftReview::Ticks/(120/Hz);
    for (int I=0;I<Frames;++I)
    {
        const auto& V=N.Gift;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.GiftStops);
        assert(Writer->Visible && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(V.Tape==GiftReview::Tape(Plan) && V.Sample==GiftReview::Sample(Plan) && V.Road==GiftReview::Road(Plan));
        assert(M.Story.Lead==PosadkaStory::Hero::Utyug);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        for (int J=0;J<X::Total;++J) assert(Parts[J]->Visible);
        Seen|=Verify(M);
        if (V.Now==P::Listen)
        {
            ++Listen;
            assert(M.StarletCut==(V.T<2.4 ? 759:760));
            assert(Parts[X::Phone]->Location.Z>Initial.Z+32.);
            if (V.Hit>=0.)
            {
                assert(Got && V.Matched && std::abs(V.Hit-3.8)<1.e-6);
                ++Recorded;
            }
            if (V.Window()) ++Accepted;
            if (X::Movement::Click(V)>.99f) ++Respond;
        }
        if (V.Now==P::After)
        {
            assert(V.Heard && V.Matched==Got && V.Pick==Pick);
            if (Writer->Location.Y>64.9) ++Door;
        }
        assert(Friend->Location.Y== -52. && Writer->Location.Y>=52. && Writer->Location.Y<=65.);
        GiftReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Gift.Ready() && N.Gift.Pick==Pick && N.Gift.Matched==Got && N.Gift.Heard);
    assert(Listen==27*Hz/5 && Door>Hz*4/5 && Door<Hz);
    assert((Recorded>0)==Got && (Respond>0)==Got && Accepted>0);
    assert(Seen==(1ull<<15)-1);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,Pick,Got,Frames,M.User.Cuts,
        Listen,Accepted,Respond,Door,Seen);
    // Повтор возвращает к выбору. Сбрасываются и захват, и подсветка.
    N.Gift.Advance(1./Hz,0,false,true);
    N.T=N.Gift.T;N.Clock=N.Gift.Clock;
    assert(M.UpdateStarlet() && N.Gift.Now==P::Choice && !N.Gift.Matched && !N.Gift.Heard && !N.Gift.Pick);
    Verify(M);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(Near(Parts[X::Phone]->Location,Initial));
    M.StopStarlet();Restored(M,Ticking);
    assert(M.GiftStops==1 && !M.ReelStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int GiftCases()
{
    GiftWorld::Reject();
    std::puts("hz,plan,pick,matched,frames,cuts,listen_frames,window_frames,press_frames,step_frames,shots_hex");
    for (int Hz:{30,60,120})
        for (int Plan=1;Plan<=GiftReview::Plans;++Plan) GiftWorld::Run(Plan,Hz);
    return 0;
}
