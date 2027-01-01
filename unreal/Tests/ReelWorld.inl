// №80. Объекты UE подменены. При перемотке и смене места в зале
// остаются те же актёры, источники света и компоненты реквизита.
namespace ReelWorld
{
namespace X=PosadkaReel;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<22;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Motel=ReelReview::Start(1);
        if (Fail==1) M.Motel.Reel={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Phone;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==7) M.Parked.Overturned=true;
        if (Fail==8) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<=8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Reel={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::Tray]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[7]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::OrderCard]->Alive=false;
            if (Fail==21) M.Story.Lead=PosadkaStory::Hero::Utyug;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.ReelStops==1 && !M.HaltStops && !M.StudioStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    const bool Hit=ReelReview::Hit(Plan),Photo=ReelReview::Photo(Plan),Stub=ReelReview::Stub(Plan);
    const int Pick=ReelReview::Choice(Plan);
    N=ReelReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Seat=0,Flash=0,Card=0,Loft=0,Phone=0,Slides=0;
    int Previous=-1;
    const auto Initial=Parts[X::Tray]->Location;
    for (int I=0;I<ReelReview::Length*Hz;++I)
    {
        const auto& V=N.Reel;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.ReelStops);
        assert(Writer->Visible && Friend->Visible);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        for (int J=0;J<X::Total;++J) assert(Parts[J]->Visible==X::Visible(V,J));
        const bool Booth=Pick==3 && ((V.Now==P::Source && V.Part()>=1) || V.Now>=P::Flash);
        assert(Parts[X::Booth]->Visible==Booth && Parts[X::Hall]->Visible!=Booth);
        assert(Parts[X::Ticket]->Visible!=Booth && Parts[X::StubEnd]->Visible==(Stub && !Booth));
        assert(Parts[X::Tray]->Visible!=Booth && Parts[X::Envelope]->Visible!=Booth);
        if (!Booth) assert(Near(Parts[X::Envelope]->Location,Parts[X::Tray]->Location));
        if (V.Now>=P::Choice) assert(Parts[X::Slip]->Visible==(Hit && !Booth));
        Loft+=Booth;
        // В каждый момент на экране один кадр. Съёмка приказа не
        // должна преждевременно заменить его сводкой розыска.
        const int Slide=Parts[X::Title]->Visible ? 0:Parts[X::Wanted]->Visible ? 1:2;
        assert(int(Parts[X::Title]->Visible)+Parts[X::Wanted]->Visible+Parts[X::OrderCard]->Visible==1);
        if (Slide!=Previous)
        {
            constexpr int Sequence[]={0,1,2,1};
            assert(Slides<4 && Slide==Sequence[Slides]);
            Previous=Slide;++Slides;
        }
        if (V.Now==P::Search)
        {
            Seat+=V.Window();
            if (V.Window()) assert(Parts[X::Tray]->Location.X>Initial.X+22.);
            assert(Parts[X::Drive]->Visible && !Parts[X::Phone]->Visible);
        }
        if (V.Now==P::Flash)
        {
            const int Cut=V.T+1.e-6<.8 ? 739:V.T+1.e-6<1.2 ? 740:V.T+1.e-6<2. ? 741:742;
            assert(M.StarletCut==Cut);
            assert(Parts[X::Phone]->Visible && !Parts[X::Drive]->Visible);
            assert(Parts[X::OrderCard]->Visible==(V.T+1.e-6>=1.2 && V.T+1.e-6<2.));
            assert(Parts[X::Phone]->Location.Z>(Booth ? 143.:105.));
            Flash+=V.Window();
        }
        Phone+=Parts[X::Phone]->Visible;
        Card+=Parts[X::OrderCard]->Visible;
        Seen|=Verify(M);
        ReelReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Reel.Ready() && N.Reel.Pick==Pick && N.Reel.Caught==Hit && N.Reel.Shot==Photo);
    assert(Seat==(Hit ? Hz/5+1:4*Hz/5) && Flash==(Photo ? Hz/5+1:4*Hz/5));
    assert(Slides==4 && Card==4*Hz/5 && Phone==63*Hz/5 && Loft==(Pick==3 ? 25*Hz:0));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,ReelReview::Length*Hz,M.User.Cuts,
        Seat,Flash,Card,Phone,Loft,Seen);
    N.Reel.Advance(1./Hz,0,false,true);
    N.T=N.Reel.T;N.Clock=N.Reel.Clock;
    assert(M.UpdateStarlet() && N.Reel.Now==P::Choice && !N.Reel.Shot);
    Verify(M);
    assert(Parts[X::Hall]->Visible && !Parts[X::Booth]->Visible && Parts[X::Slip]->Visible==Hit);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(Parts[X::Slip]->Visible && Near(Parts[X::Tray]->Location,Initial));
    M.StopStarlet();Restored(M,Ticking);
    assert(M.ReelStops==1 && !M.HaltStops && !M.StudioStops && M.User.View==M.User.Pawn);
    assert(!Writer->Alive && !Friend->Alive);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int ReelCases()
{
    ReelWorld::Reject();
    std::puts("hz,plan,frames,cuts,seat_window,flash_window,order_frames,phone_frames,booth_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan=1;Plan<=ReelReview::Plans;++Plan) Seen|=ReelWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<17)-1);
    }
    return 0;
}
