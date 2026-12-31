// №41. Реальные переключения двух декораций и света, обновление реквизита без смены кадра.
namespace DuetWorld
{
namespace X=PosadkaDuet;
using P=X::Phase;
static unsigned long long Run(int Plan,int Hz,bool Partner)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=DuetReview::Start(Plan,Partner);
    auto& V=N.Showcase;
    const bool Ticking=M.Car->Ticking=Partner;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty());
    unsigned long long Seen=Verify(M);
    int Public=0,Play=0,Hit=0,Phone=0;
    for (int Frame=0;Frame<28*Hz;++Frame)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        const bool Stage=V.Pick>=2;
        assert(Props[X::Hall]->Visible==Stage && Props[X::Lobby]->Visible!=Stage);
        assert(Props[X::Mics]->Visible==Stage && Props[X::Trace]->Visible==(Plan==5));
        assert(Props[X::RefundSlip]->Visible==(Plan==4));
        if (V.Now==P::Play && Plan==4 && V.Part()==1)
        {
            assert(X::Camera(V).Cut==188 && X::Camera(V).Eye.Z<140.);
            assert(Props[X::RefundSlip]->Location.Y==-17.);
        }
        assert(Props[X::Phone]->Visible && Props[X::Incoming]->Visible==(V.Now==P::Call || V.Now==P::Close));
        for (int I=0;I<3;++I)
        {
            auto* Bulb=Props[X::Strip1+I];
            assert(Bulb->Visible==(V.Hits>I));
            if (Bulb->Visible) assert(Bulb->Location.Y==(Partner ? 66.:-66.)+8.*(I-1));
        }
        for (int J=0;J<8;++J)
        {
            assert(Lights[J]->Visible && Lights[J]->Power>0.f && Lights[J]->Shadows==(J<2));
            if (J<2) assert(Lights[J]->Location.Z==(Stage ? 330.:264.));
        }
        Public+=Stage;Hit+=V.Window();Phone+=Props[X::Incoming]->Visible;
        if (V.Now==P::Play)
        {
            assert(V.Passed && V.Pick==std::min(Plan,3) && V.Hits==(Stage ? 3:0));
            ++Play;
        }
        DuetReview::Next(N,Plan,Frame*(120/Hz),Hz);
        assert(M.UpdateStarlet());Seen|=Verify(M);
    }
    assert(V.Ready() && V.Edit==(Plan%2==0 ? 1:2));
    assert(Play==(Plan==1 ? 64*Hz/10:8*Hz) && Hit==(Plan==1 ? 0:3*Hz/5));
    assert((Public==0)==(Plan==1) && Phone>=64*Hz/10);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%03llx\n",Hz,Plan,int(Partner),28*Hz,M.User.Cuts,
        Public,Play,Hit,Phone,Seen);
    const auto Saved=V.Progress();
    N=DuetReview::Start(Plan,Partner);
    assert(M.UpdateStarlet() && Props[X::Lobby]->Visible && !Props[X::Hall]->Visible);
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    assert(M.DuetStops==1 && !M.ProofStops && !M.AppraisalStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    N=DuetReview::Start(Plan,!Partner);
    V.Begin(DuetReview::Book(Plan),Saved,!Partner);
    assert(M.StartStarlet() && V.Now==P::Close && M.StarletEye!=Eye);
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    return Seen;
}
static void Reject()
{
    for (int Fail=0;Fail<12;++Fail)
    {
        APosadkaMode M(false);
        M.Motel=DuetReview::Start(2,true);
        if (!Fail) M.Motel.Showcase={};
        if (Fail==1) M.Stage.FailRoom=true;
        if (Fail==2) M.Stage.FailAt=X::Phone;
        if (Fail==3) M.Stage.FailEye=true;
        if (Fail<4) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==4) M.StarletParts[X::Mics]->Alive=false;
            if (Fail==5) M.StarletLights[7]->Alive=false;
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Showcase={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.DuetStops==1 && !M.ProofStops);
    }
}
}
static int DuetCases()
{
    DuetWorld::Reject();
    std::puts("hz,plan,partner,frames,cuts,public_frames,play_frames,hit_frames,phone_frames,cuts_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4,5,6}) for (bool Friend:{false,true}) Seen|=DuetWorld::Run(Plan,Hz,Friend);
        assert(Seen==0xfff);
    }
    return 0;
}
